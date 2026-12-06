#version 450
// Each subgroup in a colour of its own, from where its first active lane is; lanes counted in alpha.
#extension GL_KHR_shader_subgroup_basic : require
#extension GL_KHR_shader_subgroup_ballot : require
#extension GL_KHR_shader_subgroup_arithmetic : require
layout(location = 0) out vec4 out_color;
void main()
{
    vec2 first = subgroupBroadcastFirst(gl_FragCoord.xy);            // the same for every lane of the subgroup
    vec3 colour = fract(sin(vec3(dot(first, vec2(12.9898, 78.233)), dot(first, vec2(39.3468, 11.135)),
                                 dot(first, vec2(73.156, 52.235)))) * 43758.5453);
    float lanes = subgroupAdd(1.0);                                  // how many lanes took part
    out_color = vec4(0.25 + 0.75 * colour, lanes / 255.0);
}
