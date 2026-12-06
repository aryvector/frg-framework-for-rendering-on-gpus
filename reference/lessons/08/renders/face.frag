// face.frag
#version 450
layout(location = 0) out vec4 out_color;
void main()
{
    // green where the triangle's front faces you, red where its back does
    out_color = gl_FrontFacing ? vec4(0.2, 0.8, 0.3, 1.0) : vec4(0.9, 0.2, 0.2, 1.0);
}
