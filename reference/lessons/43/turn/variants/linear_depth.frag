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

const float kNear = 0.1;      // the near plane's distance
const float kFar  = 1000.0;   // the far plane's distance

void main()
{
    bool reversed = v_uv.x >= 0.5;                          // the right half
    float u = fract(v_uv.x * 2.0);                          // across the half: 0 at its left edge, 1 at its right
    float d = kNear * pow(kFar / kNear, u);                 // the distance, on a log axis
    float eps = pow(10.0, -8.0 + 7.0 * (1.0 - v_uv.y));     // the separation: 1e-8 at the bottom, 0.1 at the top
    precise float d2 = d * (1.0 + eps);                     // the second surface, a little further away
    float a = reversed ? -kNear / (kFar - kNear) : kFar / (kFar - kNear);              // reversed: 1 at the near plane,
    float b = reversed ? kFar * kNear / (kFar - kNear) : -kFar * kNear / (kFar - kNear);   // 0 at the far one
    precise float z1 = (d - kNear) / (kFar - kNear);
    precise float z2 = (d2 - kNear) / (kFar - kNear);
    z1 = reversed ? 1.0 - z1 : z1;
    z2 = reversed ? 1.0 - z2 : z2;
    out_color = vec4(vec3(z1 != z2 ? 1.0 : 0.0), 1.0);      // white: told apart; black: the same depth
}
