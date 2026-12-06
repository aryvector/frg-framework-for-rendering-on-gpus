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
const vec3 kGreen = vec3(0.0, 1.0, 0.0);

// Light to the sRGB encoding, which a page assumes for a PNG without colour chunks:
// a straight line near black, a power curve above it.
vec3 Encode(vec3 l) { return mix(12.92 * l, 1.055 * pow(l, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), l)); }

void main()
{
    float x = v_uv.x;                                               // 0 to 1 across
    int band = int(v_uv.y * 4.0);                                   // four bands, top to bottom
    vec3 ramp = Encode(vec3(x));                                    // 0: light from 0 to 1, encoded
    vec3 c = band == 0 ? ramp : vec3(0.0);
    out_color = vec4(c, 1.0);
}
