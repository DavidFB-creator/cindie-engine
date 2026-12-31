// The effects of the whole screen, for Direct3D 12. The same for Vulkan is in screen.frag.
#define HLSL
#include "both.h"
cbuffer ScreenLook : register(b0, space3) {
#include "screen_look.h"
};
struct Out { float4 position : SV_Position; float2 in_texture : TEXCOORD0; float2 at : TEXCOORD1; float4 colour : TEXCOORD2; };
Texture2D<float4> image0 : register(t0, space2);
Texture2D<float4> image1 : register(t1, space2);
SamplerState reader0 : register(s0, space2);
SamplerState reader1 : register(s1, space2);
float4 first(float2 p) { return image0.SampleLevel(reader0, p, 0); }
float4 second(float2 p) { return image1.SampleLevel(reader1, p, 0); }
#include "screen.h"

float4 ps_main(Out p) : SV_Target0 { return screen(p.at); }
