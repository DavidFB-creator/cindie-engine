#version 450
#extension GL_GOOGLE_include_directive : require
// Scenes in 3D, for Vulkan: of what colour each pixel is. The same for Direct3D 12 is in space.hlsl.
#define PIXELS
#include "../../../shaders/both.h"
layout(set = 3, binding = 0) uniform Scene {
#include "scene.h"
};
layout(set = 3, binding = 1) uniform Thing {
#include "thing.h"
};
layout(set = 2, binding = 0) uniform sampler2D image0;
layout(set = 2, binding = 1) uniform sampler2D image1;
layout(location = 0) in vec3 at;
layout(location = 1) in vec3 facing;
layout(location = 2) in vec2 in_image;
layout(location = 3) in vec4 colour;
#ifndef SHADE
layout(location = 0) out vec4 seen;
#endif
vec4 picture(vec2 p) { return texture(image0, p); }
float depth(vec2 p) { return textureLod(image1, p, 0.0).r; }
#include "space.h"

void main() {
    if (hole(in_image)) {
        discard;
    }
#ifndef SHADE
    seen = surface(at, facing, in_image, colour);
#endif
}
