// The effects of the whole screen, for Metal. The same for Direct3D 12 is in screen.hlsl, and for Vulkan, in screen.frag.
#include <metal_stdlib>
using namespace metal;
#define METAL
#include "both.h"
struct Out { float4 position [[position]]; float2 in_texture; float2 at; float4 colour; };

struct ScreenLook {
#include "screen_look.h"
};

struct Drawing {
#include "screen_look.h"
    texture2d<float> image0, image1;
    sampler reader0, reader1;
    float4 first(float2 p) { return image0.sample(reader0, p, level(0)); }
    float4 second(float2 p) { return image1.sample(reader1, p, level(0)); }
#include "screen.h"
};

fragment float4 ps_main(Out p [[stage_in]], constant ScreenLook& look [[buffer(0)]], texture2d<float> image0 [[texture(0)]],
    texture2d<float> image1 [[texture(1)]], sampler reader0 [[sampler(0)]], sampler reader1 [[sampler(1)]]) {
    Drawing d;
    d.job = look.job;
    d.glass = look.glass;
    d.film = look.film;
    d.moved = look.moved;
    d.image0 = image0;
    d.image1 = image1;
    d.reader0 = reader0;
    d.reader1 = reader1;
    return d.screen(p.at);
}
