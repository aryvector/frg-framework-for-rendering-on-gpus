#version 450
// warning.frag - a colleague's shader for the "low fuel" warning light. It should fill the light with the
// orange from the design document, rgb(255, 128, 0), with the byte values written as the document gives them.

layout(location = 0) out vec4 out_color;

void main()
{
    out_color = vec4(255.0 / 255.0, 128.0 / 255.0, 0.0 / 255.0, 1.0);
}
