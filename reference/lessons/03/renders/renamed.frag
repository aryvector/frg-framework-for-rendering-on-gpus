// triangle.frag, its input renamed
#version 450

layout(location = 0) in vec3 colour_in;    // a blend of the corners' colours, for this pixel
layout(location = 0) out vec4 out_color;

void main()
{
    out_color = vec4(colour_in, 1.0);
}
