#version 450
// Where everything is drawn, for Vulkan. The same for Direct3D 12 is in draw.hlsl.
layout(set = 1, binding = 0) uniform Picture { vec4 size; };
layout(location = 0) in vec3 position;
layout(location = 1) in vec2 in_texture;
layout(location = 2) in vec2 at;
layout(location = 3) in vec4 colour;
layout(location = 0) out vec2 to_in_texture;
layout(location = 1) out vec2 to_at;
layout(location = 2) out vec4 to_colour;
void main() {
    float far = position.z;
    gl_Position = vec4((position.x / size.x * 2 - 1) * far, (1 - position.y / size.y * 2) * far, 0, far);
    to_in_texture = in_texture;
    to_at = at;
    to_colour = vec4(colour.rgb * colour.a, colour.a);
}
