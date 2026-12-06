//@@ step 14
#version 450
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require
//@@ step 15
#extension GL_EXT_debug_printf : enable
//@@ step 14
// Fireflies: every firefly's light at this pixel, read through the fireflies' address.
//@@ step 15
// Where the light added is no number, the shader says which pixel, which firefly and what it divided by.
//@@ step 14

struct Firefly { vec2 position; float power; float phase; vec3 colour; };
layout(buffer_reference, std430, buffer_reference_align = 16) readonly buffer Fireflies { Firefly firefly[]; };

layout(push_constant) uniform Push
{
    uint64_t fireflies;   // the fireflies' address
    uint     count;
    float    time;        // the frame
//@@ step 16
    uint     guard;       // 1: the squared distance kept away from 0
//@@ step 14
} push;

layout(location = 0) out vec4 colour;

void main()
{
    Fireflies list = Fireflies(push.fireflies);
    vec3 light = mix(vec3(0.010, 0.020, 0.045), vec3(0.020, 0.050, 0.040), gl_FragCoord.y / 512.0);   // the night
    for (uint k = 0u; k < push.count; ++k)
    {
        const Firefly f = list.firefly[k];
        const vec2 d = gl_FragCoord.xy - f.position;
//@@ step 14 until 16
        const float r2 = dot(d, d);
//@@ step 16
        const float r2 = push.guard != 0u ? max(dot(d, d), 0.25) : dot(d, d);
//@@ step 14
        const float pulse = 0.7 + 0.3 * sin(f.phase + 0.35 * push.time);
        const vec3 add = f.colour * (f.power * pulse / r2);
//@@ step 15
        if (any(isinf(add)) || any(isnan(add)))
            debugPrintfEXT("hot pixel (%d, %d): firefly %u, r2 = %f", int(gl_FragCoord.x), int(gl_FragCoord.y), k, r2);
//@@ step 14
        light += add;
    }
    colour = vec4(light / (1.0 + light), 1.0);
}
//@@ end
