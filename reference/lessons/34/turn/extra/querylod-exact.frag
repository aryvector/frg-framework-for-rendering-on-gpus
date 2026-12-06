#version 450

layout(location = 0) in vec2 v_uv;       // the surface coordinate: where on the map
layout(location = 1) in vec3 v_normal;   // the normal, world space, blended
layout(location = 2) in vec3 v_world;    // the surface point, world space

layout(location = 0) out vec4 out_color;

layout(set = 0, binding = 0) uniform sampler2D u_tex;   // height.png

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

// The lesson's colour: the height seen, from dark (mortar, 0) to the brick's colour (1).
vec4 Shade(float h)
{
    return vec4(vec3(0.7, 0.45, 0.35) * (0.25 + 0.75 * h), 1.0);
}

const float kScale = 0.04;   // the height of a texel of height 1, in units of the coordinate
const int kSteps = 32;       // how many heights the ray is tested at, from 1 down to 0

void main()
{
    float len = max(length(dFdx(v_uv)), length(dFdy(v_uv))) * 64.0;
    out_color = vec4(vec3((textureQueryLod(u_tex, v_uv).y - log2(len)) * 2.0 + 0.5), 1.0);
}
