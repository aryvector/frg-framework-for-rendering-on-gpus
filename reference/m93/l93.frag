#version 450
layout(location = 0) flat in uint vMesh;
layout(location = 0) out vec4 o;
const vec3 kColour[3] = vec3[3](vec3(1, 0.25, 0.25), vec3(0.25, 1, 0.25), vec3(0.3, 0.5, 1));
void main() { o = vec4(kColour[vMesh], 1.0); }
