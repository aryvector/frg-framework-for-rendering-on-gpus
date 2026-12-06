#version 450

layout(location = 0) in vec2 v_uv;       // the surface coordinate: where on the map
layout(location = 1) in vec3 v_normal;   // the normal, world space, blended
layout(location = 2) in vec3 v_world;    // the surface point, world space

layout(location = 0) out vec4 out_color;

layout(set = 0, binding = 0) uniform sampler2D u_tex;   // normalmap.png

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

// The lesson's light: Lambert from the light's position (Lesson 09), in the plane's orange, with a little ambient.
vec4 Light(vec3 n)
{
    vec3 L = normalize(pc.u_light.xyz - v_world);
    float diffuse = max(dot(n, L), 0.0);
    return vec4(vec3(0.9, 0.5, 0.3) * (0.08 + diffuse), 1.0);
}

void main() { out_color = vec4(v_uv, 0.0, 1.0); }
