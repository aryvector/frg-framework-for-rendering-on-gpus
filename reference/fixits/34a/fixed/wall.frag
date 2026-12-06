// wall.frag - a colleague's shader. Brick walls with relief from height.png: Lesson 34's march, in 32 steps.
// V goes into tangent space with three dot products: the transpose of mat3(T, B, N), which turns the other way.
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
    vec3 N = normalize(v_normal);
    vec3 dpdx = dFdx(v_world), dpdy = dFdy(v_world);   // how the point moves to the next pixel across, and down
    vec2 duvdx = dFdx(v_uv), duvdy = dFdy(v_uv);       // and how the coordinate moves
    float det = duvdx.x * duvdy.y - duvdx.y * duvdy.x; // how uv turns against the screen
    vec3 dpdu = (dpdx * duvdy.y - dpdy * duvdx.y) / det;   // the world's change per unit of u
    vec3 dpdv = (dpdy * duvdx.x - dpdx * duvdy.x) / det;   // and per unit of v
    vec3 T = normalize(dpdu - N * dot(N, dpdu));       // along the surface, square to N
    float handedness = dot(cross(N, T), dpdv) < 0.0 ? -1.0 : 1.0;   // does cross(N, T) point the way v grows?
    vec3 B = cross(N, T) * handedness;                 // it does now
    vec3 V = normalize(pc.u_camera.xyz - v_world);      // from the surface towards the camera
    vec3 Vt = vec3(dot(V, T), dot(V, B), dot(V, N));    // the same direction in tangent space
    vec2 along = Vt.xy / max(Vt.z, 0.05) * kScale;      // from here to where the ray is at height 1, in uv
    vec2 gx = dFdx(v_uv), gy = dFdy(v_uv);              // taken before the loop, for its samples
    float seen = 0.0;
    for (int i = 0; i <= kSteps; ++i)
    {
        float height = 1.0 - float(i) / float(kSteps); // the ray's height at this step
        seen = textureGrad(u_tex, v_uv + along * height, gx, gy).r;
        if (seen >= height)                            // the first texel at or above the ray
            break;
    }
    out_color = Shade(seen);
}
