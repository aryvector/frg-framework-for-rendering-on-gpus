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

const vec3 kSunset = vec3(1.0, 0.55, 0.2);   // the two colours as the designer picked them, stored numbers
const vec3 kSky    = vec3(0.2, 0.45, 0.85);

// Lesson 46's curve, both ways.
vec3 Encode(vec3 l) { return mix(12.92 * l, 1.055 * pow(l, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), l)); }
vec3 Decode(vec3 e) { return mix(e * (1.0 / 12.92), pow((e + 0.055) * (1.0 / 1.055), vec3(2.4)), step(vec3(0.04045), e)); }

void main()
{
    // "A fade mixes light, not numbers": the two colours decoded, then mixed across the picture.
    vec3 light = mix(Decode(kSunset), Decode(kSky), v_uv.x);
    out_color = vec4(Encode(light), 1.0);                       // the image is _UNORM: the number for that light
}
