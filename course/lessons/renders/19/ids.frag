#version 450
// Each pixel's lane number in its subgroup, in the red channel (lane * 16).
#extension GL_KHR_shader_subgroup_basic : require
layout(location = 0) out vec4 out_color;
void main() { out_color = vec4(float(gl_SubgroupInvocationID) * 16.0 / 255.0, 0.0, 0.0, 1.0); }
