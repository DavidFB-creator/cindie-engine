// How everything is drawn, for Direct3D 12. The same for Vulkan is in draw.vert and draw.frag.
#define HLSL
#include "both.h"
cbuffer Picture : register(b0, space1) { float4 size; };
cbuffer Look : register(b0, space3) {
#include "look.h"
};
struct In { float3 position : TEXCOORD0; float2 in_texture : TEXCOORD1; float2 at : TEXCOORD2; float4 colour : TEXCOORD3; };
struct Out { float4 position : SV_Position; float2 in_texture : TEXCOORD0; float2 at : TEXCOORD1; float4 colour : TEXCOORD2; };

Out vs_main(In v) {
    Out o;
    float far = v.position.z;
    o.position = float4((v.position.x / size.x * 2 - 1) * far, (1 - v.position.y / size.y * 2) * far, 0, far);
    o.in_texture = v.in_texture;
    o.at = v.at;
    o.colour = float4(v.colour.rgb * v.colour.a, v.colour.a);
    return o;
}

Texture2D<float4> image : register(t0, space2);
SamplerState reader : register(s0, space2);
float4 image_at(float2 p) { return image.Sample(reader, p); }
float4 image_near(float2 p) { return image.SampleLevel(reader, p, 0); }
#include "draw.h"

float4 ps_main(Out p) : SV_Target0 {
    float2 pixel = fwidth(p.at);
    if (rest.x < 0.5) {
        return p.colour * image_near(p.in_texture);
    }
    return p.colour * with_effect(p.in_texture, p.at, pixel);
}
