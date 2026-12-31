#version 450
#extension GL_GOOGLE_include_directive : require
// The colour of each pixel, for Vulkan. The same for Direct3D 12 is in draw.hlsl.
#include "both.h"
layout(set = 3, binding = 0) uniform Look {
#include "look.h"
};
layout(set = 2, binding = 0) uniform sampler2D image;
layout(location = 0) in vec2 in_texture;
layout(location = 1) in vec2 at;
layout(location = 2) in vec4 colour;
layout(location = 0) out vec4 seen;
vec4 image_at(vec2 p) { return texture(image, p); }
vec4 image_near(vec2 p) { return textureLod(image, p, 0.0); }
#include "draw.h"

void main() {
    vec2 pixel = fwidth(at);
    if (rest.x < 0.5) {
        seen = colour * image_near(in_texture);
    } else {
        seen = colour * with_effect(in_texture, at, pixel);
    }
}
