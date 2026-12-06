#version 450

layout(location = 0) in vec2 v_uv;       // where on the quad: 0 to 1 across, 0 to 1 down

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

const vec3 kRed   = vec3(1.0, 0.0, 0.0);
const vec3 kGreen = vec3(0.0, 1.0, 0.2);
