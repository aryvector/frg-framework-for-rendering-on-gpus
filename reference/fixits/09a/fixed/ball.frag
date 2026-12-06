#version 450
// ball.frag - a colleague's Blinn-Phong shader for a red ball, lit by one white light.

layout(location = 0) in vec2 v_uv;
layout(location = 1) in vec3 v_normal;   // world space
layout(location = 2) in vec3 v_world;    // world space

layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC
{
    mat4  u_mvp;
    vec4  u_camera;   // .xyz: the camera, world space
    vec4  u_light;    // .xyz: the light, world space
    vec2  u_resolution;
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;

void main()
{
    vec3 n = normalize(v_normal);
    vec3 toLight = normalize(pc.u_light.xyz - v_world);   // from the point, towards the light
    vec3 toEye = normalize(pc.u_camera.xyz - v_world);
    vec3 halfway = normalize(toLight + toEye);

    vec3 red = vec3(0.8, 0.3, 0.3);
    float lambert = max(0.0, dot(n, toLight));
    float shine = pow(max(0.0, dot(n, halfway)), 32.0);
    out_color = vec4((0.1 + lambert) * red + vec3(shine), 1.0);
}
