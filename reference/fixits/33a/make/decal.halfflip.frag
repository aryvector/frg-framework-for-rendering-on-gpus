// decal.frag - a colleague's shader. A badge and its mirror image side by side on one plate: the left half of the
// plate reads decal.png as it is, the right half with u running the other way. "dP/du is normalized straight after and only the sign
// of dP/dv is used, so dividing them by det first would change nothing but the cost: the division is left out."
#version 450

layout(location = 0) in vec2 v_uv;       // the surface coordinate: where on the map
layout(location = 1) in vec3 v_normal;   // the normal, world space, blended
layout(location = 2) in vec3 v_world;    // the surface point, world space

layout(location = 0) out vec4 out_color;

layout(set = 0, binding = 0) uniform sampler2D u_tex;   // decal.png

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

void main()
{
    vec2 uv = vec2(v_uv.x > 0.5 ? 1.0 - v_uv.x : v_uv.x, v_uv.y);   // the right half: the mirror image
    vec3 N = normalize(v_normal);
    vec3 dpdx = dFdx(v_world), dpdy = dFdy(v_world);
    vec2 duvdx = dFdx(uv), duvdy = dFdy(uv);
    vec3 dpdu = dpdx * duvdy.y - dpdy * duvdx.y;       // the world's change per unit of u, up to a scale
    vec3 dpdv = dpdy * duvdx.x - dpdx * duvdy.x;       // and per unit of v
    if (v_uv.x > 0.5) { dpdu = -dpdu; dpdv = -dpdv; }   // the right half flipped by hand
    vec3 T = normalize(dpdu - N * dot(N, dpdu));
    float handedness = dot(cross(N, T), dpdv) < 0.0 ? -1.0 : 1.0;
    vec3 B = cross(N, T) * handedness;
    vec3 tn = texture(u_tex, uv).xyz * 2.0 - 1.0;
    vec3 n = normalize(mat3(T, B, N) * tn);
    out_color = Light(n);
}
