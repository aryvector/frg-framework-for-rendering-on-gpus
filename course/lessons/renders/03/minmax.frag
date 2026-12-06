#version 450

layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;

void main()
{
    vec2 uv = min(max(v_uv, 0.0), 1.0);
    out_color = vec4(uv, 0.0, 1.0);
}
