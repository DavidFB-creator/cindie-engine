#version 450
#extension GL_GOOGLE_include_directive : require
// Scenes in 3D, for Vulkan: where each corner is seen. The same for Direct3D 12 is in space.hlsl.
#include "../../../shaders/both.h"
layout(set = 1, binding = 0) uniform Scene {
#include "scene.h"
};
layout(set = 1, binding = 1) uniform Thing {
#include "thing.h"
};
#include "space.h"
layout(location = 0) in vec3 at;
layout(location = 1) in vec3 facing;
layout(location = 2) in vec2 in_image;
layout(location = 3) in vec4 colour;
layout(location = 0) out vec3 to_at;
layout(location = 1) out vec3 to_facing;
layout(location = 2) out vec2 to_in_image;
layout(location = 3) out vec4 to_colour;
void main() {
    to_at = placed(at);
    to_facing = turned(facing);
    to_in_image = in_image;
    to_colour = colour;
#ifdef SHADE
    gl_Position = from_sun(to_at);
#else
    gl_Position = on_screen(to_at);
#endif
}
