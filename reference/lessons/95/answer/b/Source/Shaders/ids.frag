//@@ step 18
#version 460

// The first pass writes one number a pixel: the toy in the upper 16 bits, the triangle of its own mesh in the lower
// 16, plus 1, so that 0 stays "nothing here".
layout(location = 0) flat in uint toy;
layout(location = 0) out uint id;

void main()
{
    id = ((toy << 16) | uint(gl_PrimitiveID)) + 1u;
}
//@@ end
