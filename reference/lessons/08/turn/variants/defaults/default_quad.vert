#version 450
// Built-in fullscreen-triangle vertex shader (quad mode).
// Three vertices, no vertex buffer: positions come from gl_VertexIndex.
layout(location = 0) out vec2 v_uv;

void main() {
    // (0,0) (2,0) (0,2) in UV space -> a triangle that covers the whole screen.
    v_uv = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(v_uv * 2.0 - 1.0, 0.0, 1.0);
}
