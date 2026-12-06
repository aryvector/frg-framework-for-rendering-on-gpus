#version 450

layout(location = 0) in vec2 v_uv;       // the surface coordinate: where on the map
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

const vec3  kAlbedo    = vec3(0.5, 0.28, 0.22);   // the diffuse reflectance: how much of the light the colour sends back
const float kF0        = 0.04;                    // the Fresnel reflectance facing the light square on: 4 per cent, for most non-metals
const float kRoughness = 0.4;                     // the facets' spread: 0 a mirror, 1 very rough
const float kLight     = 2.0;                     // the light's irradiance, square on: how much arrives per unit of area
const float kPi        = 3.14159265;

void main()
{
    vec3 N = normalize((v_normal + dFdxFine(v_normal) * -0.0625 + dFdyFine(v_normal) * -0.0625));                  // the blended normal, unit length again
    vec3 L = normalize(pc.u_light.xyz - (v_world + dFdxFine(v_world) * -0.0625 + dFdyFine(v_world) * -0.0625));  // towards the light: there minus here
    vec3 V = normalize(pc.u_camera.xyz - (v_world + dFdxFine(v_world) * -0.0625 + dFdyFine(v_world) * -0.0625)); // towards the eye
    vec3 H = normalize(L + V);                     // the facets that send L to V face H
    float cosL = max(dot(N, L), 0.0);              // the cosines the facet model is built from
    float cosV = max(dot(N, V), 0.0);              // each kept from going below 0: no facet faces below
    float cosH = max(dot(N, H), 0.0);              // the surface
    float F = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(H, V), 0.0), 5.0);   // Schlick, as in Lesson 38
    float a = kRoughness * kRoughness;             // GGX's alpha: the roughness, squared
    float d = cosH * cosH * (a * a - 1.0) + 1.0;   // smallest where the facets face N
    float D = a * a / (kPi * d * d);               // how many facets face H, per unit of solid angle
    float k = (kRoughness + 1.0) * (kRoughness + 1.0) / 8.0;   // Karis's k, for a light
    float G = cosV / (cosV * (1.0 - k) + k) * (cosL / (cosL * (1.0 - k) + k));   // the share of them neither in shadow nor hidden
    vec3 f = (1.0 - F) * kAlbedo / kPi + vec3(D * G * F / max(4.0 * cosL * cosV, 0.001));   // Cook-Torrance's specular
    out_color = vec4(f * kLight * cosL, 1.0);      // the BRDF times the light arriving
}
