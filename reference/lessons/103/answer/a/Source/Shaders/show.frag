//@@ step 11
#version 450
// The grid, 8 x 8 pixels a cell: each wire's colour where its byte of the count is not 0, brighter the more of its
// triangles touched the cell; the colours of wires that share a cell added.

layout(set = 0, binding = 0, r32ui) uniform readonly uimage2D cells;
layout(location = 0) out vec4 colour;

const vec3 kBackground = vec3(0.055, 0.063, 0.090);
const vec3 kGrid       = vec3(0.120, 0.135, 0.180);
const vec3 kWires[3]   = vec3[3](vec3(0.95, 0.22, 0.25), vec3(0.20, 0.85, 0.35), vec3(0.25, 0.45, 1.00));

void main()
{
    const ivec2 pixel = ivec2(gl_FragCoord.xy);
    const ivec2 cell  = pixel / 8;
    vec3 c = kBackground;
    if (all(lessThan(cell, ivec2(64))))
    {
        const uint count = imageLoad(cells, cell).r;
        for (uint w = 0u; w < 3u; ++w)
        {
            const uint n = (count >> (8u * w)) & 255u;
            if (n > 0u) c += kWires[w] * (0.30 + 0.175 * float(min(n, 4u)));
        }
        if (pixel.x % 8 == 0 || pixel.y % 8 == 0) c = mix(c, kGrid, 0.6);
    }
    colour = vec4(min(c, vec3(1.0)), 1.0);
}
//@@ end
