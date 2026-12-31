// Scenes in 3D, for Direct3D 12. The same for Vulkan is in space.vert and space.frag, and for Metal, in space.metal.
#define HLSL
#include "../../../shaders/both.h"
#ifdef PIXELS
cbuffer Scene : register(b0, space3) {
#include "scene.h"
};
cbuffer Thing : register(b1, space3) {
#include "thing.h"
};
Texture2D<float4> image0 : register(t0, space2);
Texture2D<float4> image1 : register(t1, space2);
SamplerState reader0 : register(s0, space2);
SamplerState reader1 : register(s1, space2);
float4 picture(float2 p) { return image0.Sample(reader0, p); }
float depth(float2 p) { return image1.SampleLevel(reader1, p, 0).r; }
#else
cbuffer Scene : register(b0, space1) {
#include "scene.h"
};
cbuffer Thing : register(b1, space1) {
#include "thing.h"
};
#endif
#include "space.h"
struct In { float3 at : TEXCOORD0; float3 facing : TEXCOORD1; float2 in_image : TEXCOORD2; float4 colour : TEXCOORD3; };
struct Out { float4 position : SV_Position; float3 at : TEXCOORD0; float3 facing : TEXCOORD1; float2 in_image : TEXCOORD2; float4 colour : TEXCOORD3; };

#ifdef PIXELS
#ifdef SHADE
void ps_main(Out p) {
    if (hole(p.in_image)) {
        discard;
    }
}
#else
float4 ps_main(Out p) : SV_Target0 {
    if (hole(p.in_image)) {
        discard;
    }
    return surface(p.at, p.facing, p.in_image, p.colour);
}
#endif
#else
Out vs_main(In v) {
    Out o;
    o.at = placed(v.at);
    o.facing = turned(v.facing);
    o.in_image = v.in_image;
    o.colour = v.colour;
#ifdef SHADE
    o.position = from_sun(o.at);
#else
    o.position = on_screen(o.at);
#endif
    return o;
}
#endif
