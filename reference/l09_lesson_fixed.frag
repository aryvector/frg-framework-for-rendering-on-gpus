#version 450

// What the tool gives every fragment on its sphere. The NAMES are yours to
// choose; the LOCATIONS and the push-constant LAYOUT are the tool's, and must
// match exactly (docs/USING-SPECS.md lists them).
layout(location = 0) in vec2 v_uv;       // texture coordinates (unused here)
layout(location = 1) in vec3 v_normal;   // world-space normal, interpolated
layout(location = 2) in vec3 v_world;    // world-space position, interpolated

layout(push_constant) uniform PC {
    mat4  m;          // the camera's view-projection matrix
    vec4  cam;        // camera position, world space, in .xyz
    vec4  li;         // light position, world space, in .xyz
    vec2  res;        // image size in pixels
    vec2  mo;         // mouse position
    float t;          // time in seconds
    int   f;          // frame number
} pc;

layout(location = 0) out vec4 out_color;

void main() {
    vec3 N = normalize(v_normal);                  // re-normalise after interpolation!
    vec3 L = normalize(pc.li.xyz  - v_world);      // towards the light
    vec3 V = normalize(pc.cam.xyz - v_world);      // towards the camera
    vec3 H = normalize(L + V);                     // halfway between them

    vec3 material = vec3(0.8, 0.3, 0.3);           // red-ish
    vec3 light    = vec3(1.0, 1.0, 1.0);           // white

    float ambient  = 0.1;
    float diffuse  = max(0.0, dot(N, L));
    float specular = pow(max(0.0, dot(N, H)), 32.0);

    vec3 color = (ambient + diffuse) * material * light + specular * light;
    out_color  = vec4(color, 1.0);
}