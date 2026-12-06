#version 450

layout(location = 0) in vec2 v_uv;       // unused here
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
    vec3 N = normalize(v_normal);                    // the blended normal is short between vertices
    vec3 L = normalize(v_world - pc.u_light.xyz);    // towards the light: there minus here
    vec3 V = normalize(pc.u_camera.xyz - v_world);   // towards the camera
    vec3 H = normalize(L + V);                       // halfway, and unit length again

    vec3 material = vec3(0.8, 0.3, 0.3);
    float ambient = 0.1;
    float diffuse = max(0.0, dot(N, L));                 // Lambert, nothing facing away
    float specular = pow(max(0.0, dot(N, H)), 32.0);     // the max inside: pow of a negative is undefined

    out_color = vec4((ambient + diffuse) * material + vec3(specular), 1.0);   // the highlight added, white
}
