//@@ step 9
#version 450
// The first pass: where each vertex lands on the screen, and nothing else.
layout(location = 0) in vec3 inPos;
vec4 Project(vec3 p) {                 // the camera 0.6 above the floor, looking along +z
    vec3 v = p - vec3(0.0, 0.6, 0.0);
    return vec4(v.x, -v.y, 0.5 * v.z, v.z);
}
void main() { gl_Position = Project(inPos); }
//@@ end
