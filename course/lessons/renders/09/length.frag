#version 450

layout(location = 0) in vec2 v_uv;       // unused here; the vertex shader writes it
layout(location = 1) in vec3 v_normal;   // the normal, world space, blended
layout(location = 2) in vec3 v_world;    // the surface point, world space

layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC
{
    mat4  u_mvp;
    vec4  u_camera;   // the camera position, world space, in .xyz
    vec4  u_light;    // the light position, world space, in .xyz
    vec2  u_resolution;
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;

void main()
{
    // how long the blended normal is, stretched so it shows: 0.9 is black, 1.0 white
    out_color = vec4(vec3((length(v_normal) - 0.9) * 10.0), 1.0);
}
