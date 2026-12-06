//@@ step 9
#version 460
// Lesson 90: a meshlet's colour from its place in the grid, and its blue from the size of the launch.
layout(location = 0) flat in uint vMeshlet;
layout(location = 1) flat in uint vLaunch;
layout(location = 0) out vec4 o;

void main() { o = vec4(float(vMeshlet % 4u) / 3.0, float(vMeshlet / 4u) / 3.0, float(vLaunch) / 16.0, 1.0); }
