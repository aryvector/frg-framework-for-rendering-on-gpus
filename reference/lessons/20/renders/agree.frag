#version 450
// Lesson 20: red where a subgroup's lanes disagree on uv.x < 0.5, grey where they all agree.
#extension GL_KHR_shader_subgroup_vote : require
layout(location = 0) out vec4 out_color;

layout(push_constant) uniform PC {
    mat4  u_mvp;
    vec4  u_camera;
    vec4  u_light;
    vec2  u_resolution;
    vec2  u_mouse;
    float u_time;
    int   u_frame;
} pc;

void main()
{
    vec2 uv = gl_FragCoord.xy / pc.u_resolution;
    bool left = uv.x < 0.5;
    bool agree = subgroupAll(left) || !subgroupAny(left);
    out_color = agree ? vec4(0.5, 0.5, 0.5, 1.0) : vec4(1.0, 0.0, 0.0, 1.0);
}
