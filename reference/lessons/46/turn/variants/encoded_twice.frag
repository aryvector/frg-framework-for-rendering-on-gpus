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

// Light to the sRGB encoding, which a page assumes for a PNG without colour chunks:
// a straight line near black, a power curve above it.
vec3 Encode(vec3 l) { return mix(12.92 * l, 1.055 * pow(l, vec3(1.0 / 2.4)) - 0.055, step(vec3(0.0031308), l)); }
// And back, from a stored number to light.
vec3 Decode(vec3 e) { return mix(e * (1.0 / 12.92), pow((e + 0.055) * (1.0 / 1.055), vec3(2.4)), step(vec3(0.04045), e)); }

void main()
{
    float x = v_uv.x;                                               // 0 to 1 across
    int band = int(v_uv.y * 4.0);                                   // four bands, top to bottom
    vec3 ramp = Encode(vec3(x));                                    // 0: light from 0 to 1, encoded
    float third = floor(x * 3.0);                                   // 1: stripes, Encode(0.5), 0.5
    vec3 stripes = vec3(mod(floor(gl_FragCoord.x), 2.0));
    vec3 halves = third < 1.0 ? stripes : third < 2.0 ? Encode(vec3(0.5)) : vec3(0.5);
    vec3 linearMix = Encode(mix(Decode(kRed), Decode(kGreen), x));  // 2: red to green, mixed as light
    vec3 encodedMix = mix(kRed, kGreen, x);                         // 3: the same, mixed as numbers
    vec3 c = band == 0 ? ramp : band == 1 ? halves : band == 2 ? linearMix : encodedMix;
    c = band < 3 && !(band == 1 && third < 1.0) ? Encode(c) : c;
    out_color = vec4(c, 1.0);
}
