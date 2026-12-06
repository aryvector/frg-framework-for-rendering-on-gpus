#version 450

layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;

void main()
{
    // how much v_uv.y changes from one pixel to the one below
    float down = abs(dFdy(v_uv.y));
    out_color = vec4(vec3(down * 20.0), 1.0);
}
