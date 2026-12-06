// ball.frag - a colleague's shader. Lesson 35's BRDF: Lambert's plus the normalised Blinn-Phong lobe, times the light.
// The lobe's factor, (s + 8) / (8 pi), is on the lobe only: the diffuse part is right as it is.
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
const float kSpecular  = 0.3;                     // the specular reflectance, for white light
const float kShininess = 32.0;
const float kLight     = 2.0;                     // the light's irradiance, square on: how much arrives per unit of area
const float kPi        = 3.14159265;

void main()
{
    vec3 N = normalize(v_normal);
    vec3 L = normalize(pc.u_light.xyz - v_world);
    vec3 V = normalize(pc.u_camera.xyz - v_world);
    vec3 H = normalize(L + V);
    float cosL = max(dot(N, L), 0.0);              // how square the light falls: Lambert's cosine
    float lobe = pow(max(dot(N, H), 0.0), kShininess);   // Blinn-Phong's highlight, peak 1
    float norm = (kShininess + 8.0) / (8.0 * kPi);       // what makes the lobe reflect about 1, whatever its width
    vec3 f = kAlbedo / kPi + vec3(kSpecular * norm * lobe);   // the specular part of the BRDF beside the diffuse
    out_color = vec4(f * kLight * cosL, 1.0);      // the BRDF times the light arriving
}
