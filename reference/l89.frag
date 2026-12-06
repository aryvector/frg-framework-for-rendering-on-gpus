#version 460
layout(location = 0) flat in uint vMeshlet;
layout(location = 0) out vec4 o;
const vec3 kPalette[6] = vec3[6](vec3(1,0,0), vec3(0,1,0), vec3(0,0,1), vec3(1,1,0), vec3(1,0,1), vec3(0,1,1));
void main() { o = vec4(kPalette[vMeshlet % 6u], 1.0); }
