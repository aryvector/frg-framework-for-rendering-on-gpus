#version 450
// Lesson 19, Step 10: each pixel's value replaced by the mean across its subgroup.
#extension GL_KHR_shader_subgroup_arithmetic : require   // for subgroupAdd; basic comes with it
#extension GL_KHR_shader_subgroup_clustered : require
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
    float x = gl_FragCoord.x / pc.u_resolution.x;   // about 0 at the left, about 1 at the right
    float sum   = subgroupAdd(x);      // every active lane's x, added: every lane gets the total
    float lanes = subgroupAdd(1.0);    // 1 from every active lane: how many took part
    float mean  = subgroupClusteredAdd(x, 4u) / 4.0;
    out_color = vec4(mean, mean * 0.5, 1.0 - mean, 1.0);
}
