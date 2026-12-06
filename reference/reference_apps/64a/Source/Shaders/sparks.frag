#version 450
// A spark is a disc: the corners of its square are left out. The strip's pixels are whole.
layout(location = 0) in vec3 colour;
layout(location = 1) flat in uint disc;
layout(location = 0) out vec4 result;

void main()
{
    if (disc != 0u && length(gl_PointCoord - 0.5) > 0.5)
        discard;
    result = vec4(colour, 1.0);
}
