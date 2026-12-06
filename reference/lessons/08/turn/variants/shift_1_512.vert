#version 450
// Built-in mesh vertex shader (sphere / cube / plane modes).
layout(location = 0) in vec3 in_pos;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_uv;

layout(location = 0) out vec2 v_uv;
layout(location = 1) out vec3 v_normal;
layout(location = 2) out vec3 v_world;

layout(push_constant) uniform PC {
    mat4  u_mvp;
    vec4  u_camera;
    vec4  u_light;
    vec2  u_resolution;
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;

void main() {
    v_uv = in_uv;
    v_normal = in_normal;          // model == world for the built-in meshes
    v_world = in_pos;
    gl_Position = pc.u_mvp * vec4(in_pos, 1.0);
    gl_Position.x += 0.000015259 * gl_Position.w;   // 1/512 of a pixel right
}
