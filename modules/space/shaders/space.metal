// Scenes in 3D, for Metal. The same for Direct3D 12 is in space.hlsl, and for Vulkan, in space.vert and space.frag.
#include <metal_stdlib>
using namespace metal;
#define METAL
#define PIXELS
#include "../../../shaders/both.h"
struct In { float3 at [[attribute(0)]]; float3 facing [[attribute(1)]]; float2 in_image [[attribute(2)]]; float4 colour [[attribute(3)]]; };
struct Out { float4 position [[position]]; float3 at; float3 facing; float2 in_image; float4 colour; };
struct Scene {
#include "scene.h"
};
struct Thing {
#include "thing.h"
};
// In Metal a function cannot see what is outside of it: all of it goes in a struct, whose first part is copied from what comes
struct Drawing {
#include "scene.h"
#include "thing.h"
    texture2d<float> image0;
    depth2d<float> image1;
    float shade_only;
    sampler reader0, reader1;
    float4 picture(float2 p) { return image0.sample(reader0, p); }
    float depth(float2 p) { return image1.sample(reader1, p, level(0)); }
#include "space.h"
    void take(constant Scene& s, constant Thing& t) {
        seen_x = s.seen_x; seen_y = s.seen_y; seen_z = s.seen_z; seen_w = s.seen_w;
        shade_x = s.shade_x; shade_y = s.shade_y; shade_z = s.shade_z;
        eye = s.eye; sun = s.sun; sunlight = s.sunlight; skylight = s.skylight; groundlight = s.groundlight; fog = s.fog; rest = s.rest;
        for (int i = 0; i < 8; i++) {
            lamps[i] = s.lamps[i];
            lights[i] = s.lights[i];
        }
        place_x = t.place_x; place_y = t.place_y; place_z = t.place_z;
        facing_x = t.facing_x; facing_y = t.facing_y; facing_z = t.facing_z;
        tint = t.tint; finish = t.finish;
    }
};

Out placed_as(In v, constant Scene& scene, constant Thing& thing, bool shade) {
    Drawing d;
    d.take(scene, thing);
    Out o;
    o.at = d.placed(v.at);
    o.facing = d.turned(v.facing);
    o.in_image = v.in_image;
    o.colour = v.colour;
    o.position = shade ? d.from_sun(o.at) : d.on_screen(o.at);
    return o;
}

vertex Out vs_main(In v [[stage_in]], constant Scene& scene [[buffer(0)]], constant Thing& thing [[buffer(1)]]) {
    return placed_as(v, scene, thing, false);
}

vertex Out shade_main(In v [[stage_in]], constant Scene& scene [[buffer(0)]], constant Thing& thing [[buffer(1)]]) {
    return placed_as(v, scene, thing, true);
}

fragment float4 ps_main(Out p [[stage_in]], constant Scene& scene [[buffer(0)]], constant Thing& thing [[buffer(1)]], texture2d<float> image0 [[texture(0)]],
    depth2d<float> image1 [[texture(1)]], sampler reader0 [[sampler(0)]], sampler reader1 [[sampler(1)]]) {
    Drawing d;
    d.take(scene, thing);
    d.shade_only = 0;
    d.image0 = image0;
    d.image1 = image1;
    d.reader0 = reader0;
    d.reader1 = reader1;
    if (d.hole(p.in_image)) {
        discard_fragment();
    }
    return d.surface(p.at, p.facing, p.in_image, p.colour);
}

fragment void shade_pixels_main(Out p [[stage_in]], constant Scene& scene [[buffer(0)]], constant Thing& thing [[buffer(1)]], texture2d<float> image0 [[texture(0)]],
    sampler reader0 [[sampler(0)]]) {
    Drawing d;
    d.take(scene, thing);
    d.shade_only = 1;
    d.image0 = image0;
    d.reader0 = reader0;
    if (d.hole(p.in_image)) {
        discard_fragment();
    }
}
