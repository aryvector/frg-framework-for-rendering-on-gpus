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
