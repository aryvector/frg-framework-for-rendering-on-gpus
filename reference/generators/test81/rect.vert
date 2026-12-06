#version 450
// Lesson 81's test rectangle: x0, y0, x1, y1 in pixels of a 64 x 64 target and a depth, from push constants; two
// triangles from six vertices, no vertex buffer.
layout(push_constant) uniform Rect { vec4 box; float z; } rect;
void main()
{
    const vec2 corner[6] = vec2[6](vec2(0, 0), vec2(1, 0), vec2(0, 1), vec2(1, 0), vec2(1, 1), vec2(0, 1));
    const vec2 c = corner[gl_VertexIndex];
    const vec2 p = mix(rect.box.xy, rect.box.zw, c) / 32.0 - 1.0;
    gl_Position = vec4(p, rect.z, 1.0);
}
