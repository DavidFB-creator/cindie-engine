// How everything is drawn, for Metal, on a Mac or an iPhone. The same for Direct3D 12 is in draw.hlsl, and for Vulkan, in draw.vert and draw.frag.
// tools/metal_shaders.py puts in a single text all that it includes, and the system compiles it when the game is opened.
#include <metal_stdlib>
using namespace metal;
#define METAL
#include "both.h"
struct In { float3 position [[attribute(0)]]; float2 in_texture [[attribute(1)]]; float2 at [[attribute(2)]]; float4 colour [[attribute(3)]]; };
struct Out { float4 position [[position]]; float2 in_texture; float2 at; float4 colour; };

vertex Out vs_main(In v [[stage_in]], constant float4& size [[buffer(0)]]) {
    Out o;
    float far = v.position.z;
    o.position = float4((v.position.x / size.x * 2 - 1) * far, (1 - v.position.y / size.y * 2) * far, 0, far);
    o.in_texture = v.in_texture;
    o.at = v.at;
    o.colour = float4(v.colour.rgb * v.colour.a, v.colour.a);
    return o;
}

struct Look {
#include "look.h"
};

// In Metal a function cannot see what is outside of it, and in the other two it can: all of it goes in a struct, where it does.
struct Drawing {
#include "look.h"
    texture2d<float> image;
    sampler reader;
    float4 image_at(float2 p) { return image.sample(reader, p); }
    float4 image_near(float2 p) { return image.sample(reader, p, level(0)); }
#include "draw.h"
};

fragment float4 ps_main(Out p [[stage_in]], constant Look& look [[buffer(0)]], texture2d<float> image [[texture(0)]], sampler reader [[sampler(0)]]) {
    Drawing d;
    d.part = look.part;
    d.tone = look.tone;
    d.how = look.how;
    d.shape = look.shape;
    d.rest = look.rest;
    d.image = image;
    d.reader = reader;
    float2 pixel = fwidth(p.at);
    if (d.rest.x < 0.5) {
        return p.colour * d.image_near(p.in_texture);
    }
    return p.colour * d.with_effect(p.in_texture, p.at, pixel);
}
