//@@ step 8
#version 450
// One fragment, one cell: add 1 to this wire's byte of the cell's count. Emulated, first the test the GPU's
// conservative mode would have done: does the triangle overlap the cell's square at all?

layout(set = 0, binding = 0, r32ui) uniform uimage2D cells;
layout(push_constant) uniform Cells { uint emulated; uint wire; };

layout(location = 0) flat in vec2 cornerA;
layout(location = 1) flat in vec2 cornerB;
layout(location = 2) flat in vec2 cornerC;

float Cross(vec2 a, vec2 b) { return a.x * b.y - a.y * b.x; }

// The separating axis test: the square's two axes (the triangle's box), then the three edges' inward normals, each
// asked of the square's corner furthest inward. On the line counts as outside: a touch is not an overlap.
bool Overlaps(vec2 a, vec2 b, vec2 c, vec2 lo, vec2 hi)
{
    if (max(max(a.x, b.x), c.x) <= lo.x || min(min(a.x, b.x), c.x) >= hi.x) return false;
    if (max(max(a.y, b.y), c.y) <= lo.y || min(min(a.y, b.y), c.y) >= hi.y) return false;
    const float s = sign(Cross(b - a, c - a));
    const vec2 p[3] = vec2[3](a, b, c);
    for (int k = 0; k < 3; ++k)
    {
        const vec2 e0 = p[k];
        const vec2 e1 = p[(k + 1) % 3];
        const vec2 inward = s * vec2(-(e1.y - e0.y), e1.x - e0.x);
        const vec2 q = vec2(inward.x > 0.0 ? hi.x : lo.x, inward.y > 0.0 ? hi.y : lo.y);
        if (dot(q - e0, inward) <= 0.0) return false;
    }
    return true;
}

void main()
{
    const ivec2 cell = ivec2(gl_FragCoord.xy);
    if (emulated != 0u && !Overlaps(cornerA, cornerB, cornerC, vec2(cell), vec2(cell) + 1.0))
        discard;
    imageAtomicAdd(cells, cell, 1u << (8u * wire));
}
//@@ end
