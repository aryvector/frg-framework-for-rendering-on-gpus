#version 450
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
void main()
{
    float u = v_uv.x;
    float c;
    if (u >= 0.5) c = 1.0; else c = 0.0;
    out_color = vec4(c, 0.0, 0.0, 1.0);
}
