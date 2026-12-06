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

const vec4  kFar    = vec4(1.0, 0.0, 0.0, 0.5);   // red, half covering: drawn first
const vec4  kMid    = vec4(0.0, 1.0, 0.0, 0.5);   // green
const vec4  kNear   = vec4(0.0, 0.0, 1.0, 0.5);   // blue: drawn last, nearest the eye
const float kRadius = 0.45;                       // each disc's radius, in a panel's coordinates
