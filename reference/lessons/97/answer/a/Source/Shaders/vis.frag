//@@ step 11
#version 450

// The visibility buffer's first pass: which triangle, plus 1, so that 0 stays "nothing here". 4 bytes.
layout(location = 0) out uint outId;

void main()
{
    outId = uint(gl_PrimitiveID) + 1u;
}
//@@ end
