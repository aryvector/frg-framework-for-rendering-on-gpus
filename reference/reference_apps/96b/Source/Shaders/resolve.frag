#version 460

// The second pass: from a pixel's id to its stone. The triangle's corners are fetched and put on the screen as the
// first pass put them; the pixel's place among them gives its texture coordinate, and the same rebuild one pixel to
// the right and one pixel down gives the coordinate's two rates, from this triangle alone. The stone is one part of
// an atlas: the coordinate and its rates are moved into that part, and kept inside it.
struct Corner { float x, y, z; uint stone; };

layout(set = 0, binding = 0) uniform usampler2D ids;
layout(set = 0, binding = 1) uniform sampler2D  atlas;
layout(std430, set = 1, binding = 0) readonly buffer Corners { Corner corners[]; };
layout(std430, set = 1, binding = 1) readonly buffer Indices { uint indices[]; };

layout(push_constant) uniform Camera { mat4 viewProjection; } camera;

layout(location = 0) out vec4 colour;

const vec3  kGrout      = vec3(0.16, 0.14, 0.12);   // where no tessera is
const float kAtlasSize  = 256.0;                    // texels across the atlas
const float kShare      = 0.25;                     // a stone's part of the atlas, each way
const float kLastLevel  = 4.0;                      // the atlas's last level: a stone is one block there

float Cross2(vec2 a, vec2 b)
{
    return a.x * b.y - b.x * a.y;
}

// A corner's texture coordinate from its vertex's number: corner k of a tessera is (k & 1, k >> 1).
vec2 CornerUV(uint vertex)
{
    const uint k = vertex % 4u;
    return vec2(float(k & 1u), float(k >> 1u));
}

// The coordinate at screen position p on the triangle whose corners are at s on the screen, at clip w c[k].w: the
// weights of p among the corners, corrected for perspective, times the corners' coordinates.
vec2 UVAt(vec2 p, vec2 s[3], vec4 c[3], vec2 uv[3])
{
    const vec2  e1  = s[1] - s[0];
    const vec2  e2  = s[2] - s[0];
    const vec2  d   = p - s[0];
    const float den = Cross2(e1, e2);
    const float b1  = Cross2(d, e2) / den;
    const float b2  = Cross2(e1, d) / den;
    vec3 w = vec3(1.0 - b1 - b2, b1, b2) / vec3(c[0].w, c[1].w, c[2].w);
    w /= w.x + w.y + w.z;
    return w.x * uv[0] + w.y * uv[1] + w.z * uv[2];
}

void main()
{
    const ivec2 pixel = ivec2(gl_FragCoord.xy);
    const uint  id    = texelFetch(ids, pixel, 0).r;
    if (id == 0u)
    {
        colour = vec4(kGrout, 1.0);
        return;
    }
    const uint triangle = id - 1u;
    const vec2 size     = vec2(textureSize(ids, 0));
    vec4 c[3];
    vec2 s[3];
    vec2 uv[3];
    for (int k = 0; k < 3; ++k)
    {
        const uint   vertex = indices[3u * triangle + uint(k)];
        const Corner corner = corners[vertex];
        c[k]  = camera.viewProjection * vec4(corner.x, corner.y, corner.z, 1.0);
        s[k]  = (c[k].xy / c[k].w * 0.5 + 0.5) * size;
        uv[k] = CornerUV(vertex);
    }
    const uint stone = corners[indices[3u * triangle]].stone;

    // The coordinate here, and one pixel right and one pixel down, all on this triangle.
    const vec2 here = UVAt(gl_FragCoord.xy, s, c, uv);
    const vec2 dx   = UVAt(gl_FragCoord.xy + vec2(1.0, 0.0), s, c, uv) - here;
    const vec2 dy   = UVAt(gl_FragCoord.xy + vec2(0.0, 1.0), s, c, uv) - here;

    // Into the atlas: the stone's part, a quarter each way, and the rates a quarter as large.
    const vec2 origin = vec2(float(stone % 4u), float(stone / 4u)) * kShare;
    const vec2 ddx    = dx * kShare;
    const vec2 ddy    = dy * kShare;
    // Half a texel of the coarser of the two levels the sampler blends: the coordinate keeps that far inside its
    // stone, so that the filter never reaches a neighbour's texels.
    const float lambda = log2(max(length(ddx), length(ddy)) * kAtlasSize);
    const float inset  = 0.5 * exp2(clamp(ceil(lambda), 0.0, kLastLevel)) / kAtlasSize;
    const vec2  at     = clamp(origin + here * kShare, origin + inset, origin + kShare - inset);
    colour = vec4(textureGrad(atlas, at, ddx, ddy).rgb, 1.0);
}
