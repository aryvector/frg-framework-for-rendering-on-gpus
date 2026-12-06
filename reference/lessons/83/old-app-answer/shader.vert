//@@ step 9
#version 450
// Lesson 83: one pool of vertices, a triangle at 0 to 2 and a quad at 3 to 8. gl_VertexIndex already includes the
// command's firstVertex, so the command chooses the shape; gl_InstanceIndex, its firstInstance, chooses the quadrant.
const vec2 kPool[9] = vec2[9](
    vec2(-0.4, -0.4), vec2( 0.4, -0.4), vec2( 0.0,  0.4),   // triangle
    vec2(-0.4, -0.4), vec2( 0.4, -0.4), vec2( 0.4,  0.4),   // quad, first half
    vec2(-0.4, -0.4), vec2( 0.4,  0.4), vec2(-0.4,  0.4));  // quad, second half
layout(location = 0) flat out uint vId;
void main()
{
    const uint id = uint(gl_InstanceIndex);
    const vec2 centre = vec2((id & 1u) != 0u ? 0.5 : -0.5, (id & 2u) != 0u ? 0.5 : -0.5);
    gl_Position = vec4(centre + kPool[gl_VertexIndex], 0.0, 1.0);
    vId = id;
}
