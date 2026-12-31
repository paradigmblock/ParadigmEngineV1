#version 450

layout(location = 0) in vec3 in_pos;

layout(set = 1, binding = 0) uniform UBO {
    mat4 mvp;
    vec4 color;
} ubo;

layout(location = 0) out vec4 frag_color;

void main() {
    gl_Position = ubo.mvp * vec4(in_pos, 1.0);
    frag_color = ubo.color;
}
