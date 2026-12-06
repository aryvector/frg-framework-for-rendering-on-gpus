#version 450
// Lesson 87's capture: each vertex written to capture binding 0 as (its index, its instance, 0, 1), 16 bytes; it sits
// on a circle, so strips and fans make real triangles. A point list must write its points' size.
layout(xfb_buffer = 0, xfb_stride = 16) out;
layout(location = 0, xfb_buffer = 0, xfb_offset = 0) out vec4 captured;
void main()
{
    const float a = float(gl_VertexIndex) * 0.7;
    gl_Position = vec4(0.8 * cos(a), 0.8 * sin(a), 0.5, 1.0);
    gl_PointSize = 1.0;
    captured = vec4(float(gl_VertexIndex), float(gl_InstanceIndex), 0.0, 1.0);
}
