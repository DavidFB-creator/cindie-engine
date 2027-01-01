// What makes the same code valid in the three languages of shaders: HLSL, for Direct3D 12 on Windows; GLSL, for Vulkan on Linux; and the one of
// Metal, on a Mac.
// The files .h of this folder are written only once, in GLSL, with these rules:
//   - a vector is made with all its numbers: vec3(1.0, 1.0, 1.0), and not vec3(1.0)
//   - no matrices, and no mod(): fract() is enough; nor atan(y, x), which only some of them have: acos() is in all
//   - textures are only read with the functions that each main file gives
#ifdef HLSL
#define vec2 float2
#define vec3 float3
#define vec4 float4
#define mix lerp
#define fract frac
#define dFdx ddx
#define dFdy ddy
#endif
#ifdef METAL
#define dFdx dfdx
#define dFdy dfdy
#define vec2 float2
#define vec3 float3
#define vec4 float4
#endif
