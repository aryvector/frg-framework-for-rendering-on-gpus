#version 450
// Lesson 87's relay: reads a captured vertex as a vertex attribute and captures it again with 100 added to its index,
// so what comes out says which vertices a draw read. Drawn as points.
layout(location = 0) in vec4 value;
layout(xfb_buffer = 0, xfb_stride = 16) out;
layout(location = 0, xfb_buffer = 0, xfb_offset = 0) out vec4 captured;
void main()
{
    gl_Position = vec4(0.0, 0.0, 0.5, 1.0);
    gl_PointSize = 1.0;
    captured = value + vec4(100.0, 0.0, 0.0, 0.0);
}
