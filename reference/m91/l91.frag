#version 460
layout(location = 0) flat in uint vMeshlet;
layout(location = 0) out vec4 o;
void main() {
    o = gl_FrontFacing ? vec4(float(vMeshlet % 4u) / 3.0, float(vMeshlet / 4u) / 3.0, 1.0, 1.0)
                       : vec4(1.0, 0.5, 0.0, 1.0);    // orange: reached the screen facing away
}
