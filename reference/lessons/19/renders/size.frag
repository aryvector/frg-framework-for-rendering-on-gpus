#version 450
// gl_SubgroupSize in red (size * 8), and the active lanes, subgroupAdd(1.0), in green (lanes * 8).
#extension GL_KHR_shader_subgroup_arithmetic : require
layout(location = 0) out vec4 out_color;
void main() { out_color = vec4(float(gl_SubgroupSize) * 8.0 / 255.0, subgroupAdd(1.0) * 8.0 / 255.0, 0.0, 1.0); }
