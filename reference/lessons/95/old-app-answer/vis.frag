//@@ step 9
#version 450
// The first pass: which triangle covers the pixel, plus 1, so that 0 can mean "nothing here".
layout(location = 0) out uint id;
void main() { id = uint(gl_PrimitiveID) + 1u; }
//@@ end
