//@@ step 9
#version 450
// Both first passes: each rectangle's corners are already where they land, x and y from -1 to 1, z its depth.
layout(location = 0) in vec3 inPos;
void main() { gl_Position = vec4(inPos.xy, inPos.z, 1.0); }
//@@ end
