//@@ step 8
#version 450
// The first pass: where each vertex lands on the screen, and nothing else.
layout(location = 0) in vec3 inPos;
vec4 Project(vec3 p) {                 // the camera 1.2 above the floor, looking down at it
    vec3 v = p - vec3(0.0, 1.2, 0.0);
    const float s = 0.4327, c = 0.9015;  // sin and cos of the pitch, about 25.6 degrees
    float y = c * v.y + s * v.z, z = -s * v.y + c * v.z;
    return vec4(v.x, -y, 0.5 * z, z);
}
void main() { gl_Position = Project(inPos); }
//@@ end
