#version 450
#extension GL_GOOGLE_include_directive : require
// The effects of the whole screen, for Vulkan. The same for Direct3D 12 is in screen.hlsl.
#include "both.h"
layout(set = 3, binding = 0) uniform ScreenLook {
#include "screen_look.h"
};
layout(set = 2, binding = 0) uniform sampler2D image0;
layout(set = 2, binding = 1) uniform sampler2D image1;
layout(location = 0) in vec2 in_texture;
layout(location = 1) in vec2 at;
layout(location = 2) in vec4 colour;
layout(location = 0) out vec4 seen;
vec4 first(vec2 p) { return textureLod(image0, p, 0.0); }
vec4 second(vec2 p) { return textureLod(image1, p, 0.0); }
#include "screen.h"

void main() { seen = screen(at); }
