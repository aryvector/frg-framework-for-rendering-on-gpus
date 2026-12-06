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
    vec3 N = normalize(v_normal);
    vec3 L = normalize(pc.u_light.xyz - v_world);
    // the raw cosine, with nothing added: black where the surface faces away
    out_color = vec4(vec3(max(0.0, dot(N, L))), 1.0);
}
