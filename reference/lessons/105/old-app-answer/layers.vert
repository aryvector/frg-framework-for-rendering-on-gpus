//@@ step 8
#version 450
// Lesson 105: the corners of layers.bin's triangles are already where they land, x and y from -1 to 1, z their depth.
layout(location = 0) in vec3 inPos;
void main() { gl_Position = vec4(inPos, 1.0); }
//@@ end
