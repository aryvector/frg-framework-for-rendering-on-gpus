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

layout(set = 0, binding = 0) uniform samplerCube u_env;   // the surroundings: six faces, looked up by a direction

const vec3  kAlbedo    = vec3(0.5, 0.28, 0.22);   // the diffuse reflectance: how much of the light the colour sends back
const float kF0        = 0.04;                    // the Fresnel reflectance square on: 4 per cent, for most non-metals
const float kEnvironment = 2.0;                   // how bright the surroundings are: the cube map's values times this
const int   kRings     = 16;                      // the directions the diffuse gathers: kRings by kRings
const float kPi        = 3.14159265;

void main()
{
    vec3 N = normalize((v_normal + dFdxFine(v_normal) * -0.0625 + dFdyFine(v_normal) * -0.0625));                               // the blended normal, unit length again
    vec3 V = normalize(pc.u_camera.xyz - (v_world + dFdxFine(v_world) * -0.0625 + dFdyFine(v_world) * -0.0625));              // towards the eye
    vec3 R = reflect(-V, N);                                    // where the eye's ray goes after the mirror
    float F = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(N, V), 0.0), 5.0);   // Schlick, of dot(N, V): H is N for a mirror
    vec3 T = normalize(cross(abs(N.y) < 0.999 ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0), N));   // at right angles to N
    vec3 B = cross(N, T);                                       // at right angles to both
    vec3 sum = vec3(0.0);                                       // nothing gathered yet
    for (int i = 0; i < kRings; ++i)
    {
        for (int j = 0; j < kRings; ++j)
        {
            float u   = (float(i) + 0.5) / float(kRings);       // the middle of ring i, from 0 to 1
            float phi = 2.0 * kPi * (float(j) + 0.5) / float(kRings);   // the middle of slice j, round the circle
            float r   = sqrt(u);                                // uniform on a disc: as many points per unit of area
            vec3 d = T * (r * cos(phi)) + B * (r * sin(phi)) + N * sqrt(1.0 - u);   // lifted onto the hemisphere
            sum += textureLod(u_env, d, 0.0).rgb;               // what arrives from d, level 0
        }
    }
    vec3 arriving = sum / float(kRings * kRings);               // what arrives round N, divided by pi
    vec3 f = (1.0 - F) * kAlbedo * arriving + F * texture(u_env, R).rgb;  // the diffuse, and the surroundings in the mirror
    out_color = vec4(f * kEnvironment, 1.0);                    // as bright as the surroundings are
}
