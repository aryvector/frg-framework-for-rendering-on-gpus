// triangle.frag
#version 450

layout(location = 0) in vec3 v_color;    // a blend of the corners' colours, for this pixel
layout(location = 0) out vec4 out_color;

void main()
{
    out_color = vec4(v_color, 1.0);
}
