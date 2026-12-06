#version 450

layout(location = 0) flat in vec3 v_color;    // the same location as the vertex shader's output: the wire
layout(location = 0) out vec4 out_color;

void main()
{
    out_color = vec4(v_color, 1.0);      // the blend the rasteriser made for this pixel
}
