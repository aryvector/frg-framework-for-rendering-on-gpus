#version 450

layout(location = 0) in int material;
layout(location = 0) out vec4 out_color;

void main()
{
    out_color = vec4(float(material) / 8.0, 0.0, 0.0, 1.0);
}
