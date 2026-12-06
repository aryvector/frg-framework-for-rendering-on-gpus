#version 450
// Lesson 82's test draw: draw i is an 8 x 8 square at (16 (i % 4), 16 (i / 4)) of a 64 x 64 target, i from
// gl_InstanceIndex, so each indirect command's firstInstance places it.
layout(location = 0) flat out uint id;
void main()
{
    const vec2 corner[6] = vec2[6](vec2(0, 0), vec2(1, 0), vec2(0, 1), vec2(1, 0), vec2(1, 1), vec2(0, 1));
    const uint i = uint(gl_InstanceIndex);
    const vec2 at = vec2(16.0 * float(i % 4u), 16.0 * float(i / 4u)) + 8.0 * corner[gl_VertexIndex];
    gl_Position = vec4(at / 32.0 - 1.0, 0.5, 1.0);
    id = i;
}
