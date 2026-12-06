#version 450
// highlight.frag - a colleague's debug view: the cube in grey, with its top face picked out in orange.

layout(location = 0) out vec4 out_color;

void main()
{
    const int kTopFace = 4;                     // shadertool's cube: face 4 is the top, +y
    vec3 grey = vec3(0.5);
    vec3 orange = vec3(1.0, 0.6, 0.1);
    bool top = gl_PrimitiveID / 2 == kTopFace;   // two triangles to a face
    out_color = vec4(top ? orange : grey, 1.0);
}
