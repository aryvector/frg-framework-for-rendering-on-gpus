//@@ step 13
#version 450
//@@ step 13 until 14
// Each point's colour, as the vertex shader gave it.
//@@ step 14
// A spark is a disc: the corners of its square are left out. The strip's pixels are whole.
//@@ step 13
layout(location = 0) in vec3 colour;
//@@ step 14
layout(location = 1) flat in uint disc;
//@@ step 13
layout(location = 0) out vec4 result;

void main()
{
//@@ step 14
    if (disc != 0u && length(gl_PointCoord - 0.5) > 0.5)
        discard;
//@@ step 13
    result = vec4(colour, 1.0);
}
//@@ end
