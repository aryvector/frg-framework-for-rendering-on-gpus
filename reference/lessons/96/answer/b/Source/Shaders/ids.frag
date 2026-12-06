//@@ step 14
#version 460

// The first pass writes one number a pixel: which triangle, plus 1, so that 0 stays "nothing here", the grout.
layout(location = 0) out uint id;

void main()
{
    id = uint(gl_PrimitiveID) + 1u;
}
//@@ end
