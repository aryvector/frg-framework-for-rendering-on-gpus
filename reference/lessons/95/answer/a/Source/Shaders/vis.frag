//@@ step 11
#version 460

// The first pass writes one number a pixel: which triangle of which object, plus 1, so that 0 stays "nothing here".
layout(location = 0) out uint id;

void main()
{
    id = uint(gl_PrimitiveID) + 1u;
}
//@@ end
