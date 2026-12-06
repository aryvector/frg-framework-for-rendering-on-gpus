#version 450
// Lesson 19, Step 10: each pixel's value replaced by the mean across its subgroup.
#extension GL_KHR_shader_subgroup_arithmetic : require   // for subgroupAdd; basic comes with it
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
    float sum   = subgroupInclusiveAdd(x);      // every active lane's x, added: every lane gets the total
    float lanes = subgroupInclusiveAdd(1.0);    // 1 from every active lane: how many took part
    float mean  = sum / lanes;
    out_color = vec4(mean, mean * 0.5, 1.0 - mean, 1.0);
}
