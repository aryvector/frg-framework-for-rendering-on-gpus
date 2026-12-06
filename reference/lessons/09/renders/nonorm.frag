#version 450

layout(location = 0) in vec2 v_uv;       // unused here; the vertex shader writes it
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

void main()
{
    // the blended normal is shorter than 1 between vertices: make it unit length again
    vec3 N = v_normal;   // not normalised
    // the direction from this point towards the light
    vec3 L = normalize(pc.u_light.xyz - v_world);
    // the direction from this point towards the camera
    vec3 V = normalize(pc.u_camera.xyz - v_world);
    // halfway between the two
    vec3 H = normalize(L + V);

    vec3 material = vec3(0.8, 0.3, 0.3);
    float ambient = 0.1;
    // Lambert: the cosine of the angle to the light, and nothing for a surface facing away
    float diffuse = max(0.0, dot(N, L));
    // Blinn-Phong: how closely the normal lines up with H, sharpened by the exponent
    float specular = pow(max(0.0, dot(N, H)), 32.0);

    // the light is white, so the highlight is white: it is added, not tinted by the material
    out_color = vec4((ambient + diffuse) * material + vec3(specular), 1.0);
}
