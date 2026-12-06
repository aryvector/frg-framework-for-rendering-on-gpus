#version 450
#extension GL_KHR_shader_subgroup_basic : require
#extension GL_KHR_shader_subgroup_arithmetic : require
layout(location = 0) out vec4 out_color;
layout(push_constant) uniform PC { mat4 u_mvp; vec4 u_camera; vec4 u_light; vec2 u_resolution; vec2 u_mouse; float u_time; int u_frame; } pc;
void main(){ float x = gl_FragCoord.x / pc.u_resolution.x; float m = subgroupAdd(x) / float(gl_SubgroupSize); out_color = vec4(m, m * 0.5, 1.0 - m, 1.0); }
