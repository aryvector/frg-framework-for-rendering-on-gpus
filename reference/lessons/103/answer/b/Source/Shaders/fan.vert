//@@ step 14
#version 450
// One sliver: its three corners, read from the buffer, handed on flat. As it is, the vertex is the sliver's own corner;
// emulated, it is a corner of a triangle twice the size of the sliver's box, grown by a cell on every side, so that
// every cell the sliver touches has a fragment for count.frag to test.

layout(std430, set = 0, binding = 1) readonly buffer Fan { vec2 v[]; };
layout(push_constant) uniform Draw { vec2 origin; uint emulated; };

layout(location = 0) flat out vec2 cornerA;
layout(location = 1) flat out vec2 cornerB;
layout(location = 2) flat out vec2 cornerC;

const float kCells = 32.0;

void main()
{
    const int first = gl_VertexIndex / 3 * 3;
    cornerA = v[first];
    cornerB = v[first + 1];
    cornerC = v[first + 2];
    vec2 p = v[gl_VertexIndex];
    if (emulated != 0u)
    {
        const vec2 lo   = min(min(cornerA, cornerB), cornerC) - 1.0;
        const vec2 size = max(max(cornerA, cornerB), cornerC) + 1.0 - lo;
        const int  k    = gl_VertexIndex - first;
        p = lo + vec2(k == 1 ? 2.0 * size.x : 0.0, k == 2 ? 2.0 * size.y : 0.0);
    }
    gl_Position = vec4(p / kCells * 2.0 - 1.0, 0.0, 1.0);
}
//@@ end
