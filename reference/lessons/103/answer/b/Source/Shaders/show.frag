//@@ step 15
#version 450
// The two maps, 8 x 8 pixels a cell, from row 128: the ordinary rasterizer's on the left, the conservative one's on
// the right. A cell's colour is its count: none, 1, 2, 3, 4, or 5 and more.

layout(set = 0, binding = 0) uniform sampler2D coverage;
layout(location = 0) out vec4 colour;

const vec3 kBackground = vec3(0.050, 0.055, 0.075);
const vec3 kGrid       = vec3(0.140, 0.150, 0.190);
const vec3 kCounts[5]  = vec3[5](vec3(0.13, 0.35, 0.72), vec3(0.10, 0.62, 0.58), vec3(0.55, 0.80, 0.30),
                                 vec3(0.98, 0.78, 0.25), vec3(0.98, 0.42, 0.22));

void main()
{
    const ivec2 pixel = ivec2(gl_FragCoord.xy);
    const ivec2 local = pixel - ivec2(0, 128);
    vec3 c = kBackground;
    if (local.y >= 0 && local.y < 256)
    {
        const int   side = local.x / 256;
        const ivec2 cell = ivec2(local.x % 256, local.y) / 8;
        const float n    = texelFetch(coverage, cell + ivec2(32 * side, 0), 0).r;
        if (n > 0.5) c = kCounts[min(int(n + 0.5), 5) - 1];
        if (local.x % 8 == 0 || local.y % 8 == 0) c = mix(c, kGrid, 0.6);
    }
    colour = vec4(c, 1.0);
}
//@@ end
