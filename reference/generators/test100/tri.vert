#version 450
// Lesson 100's test draw: one triangle, centred at `offset`, its corners listed one way when id is even and the other
// way round when it is odd; x multiplied by `mirror`; at `depth`.
layout(push_constant) uniform Draw { vec2 offset; float mirror; float depth; uint id; } pc;
layout(location = 0) flat out uint id;
void main()
{
    const vec2 corner[3] = vec2[3](vec2(-0.3, -0.3), vec2(0.3, -0.3), vec2(0.0, 0.3));
    vec2 p = corner[(pc.id & 1u) == 0u ? gl_VertexIndex : 2 - gl_VertexIndex];
    p.x *= pc.mirror;
    gl_Position = vec4(pc.offset + p, pc.depth, 1.0);
    id = pc.id;
}
