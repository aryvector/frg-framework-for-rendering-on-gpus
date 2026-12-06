//@@ step 14
#version 450
// One fragment adds 1 to its cell's count (the pipeline blends by adding). Emulated, only when the sliver overlaps the
// cell's square: the test the GPU's conservative mode would have done.

layout(push_constant) uniform Draw { vec2 origin; uint emulated; };

layout(location = 0) flat in vec2 cornerA;
layout(location = 1) flat in vec2 cornerB;
layout(location = 2) flat in vec2 cornerC;

layout(location = 0) out float count;

float Cross(vec2 a, vec2 b) { return a.x * b.y - a.y * b.x; }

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
    const vec2 cell = floor(gl_FragCoord.xy) - origin;
    if (emulated != 0u && !Overlaps(cornerA, cornerB, cornerC, cell, cell + 1.0))
        discard;
    count = 1.0;
}
//@@ end
