//@@ step 13
#version 460

//@@ step 13 until 15
// The second pass, in a first form: what the first pass stored. The grout where no tessera is; elsewhere each id as
// a colour of its own.
//@@ step 15 until 16
// The second pass, in a second form: from a pixel's id to its texture coordinate and that coordinate's two rates. The
// triangle's corners are fetched and put on the screen as the first pass put them; the pixel's place among them gives
// the coordinate, and the same rebuild one pixel to the right and one pixel down gives the rates, from this triangle
// alone. The coordinate is shown as a colour, u in red and v in green.
//@@ step 16
// The second pass: from a pixel's id to its stone. The triangle's corners are fetched and put on the screen as the
// first pass put them; the pixel's place among them gives its texture coordinate, and the same rebuild one pixel to
// the right and one pixel down gives the coordinate's two rates, from this triangle alone. The stone is one part of
// an atlas: the coordinate and its rates are moved into that part, and kept inside it.
//@@ step 15
struct Corner { float x, y, z; uint stone; };

//@@ step 13
layout(set = 0, binding = 0) uniform usampler2D ids;
//@@ step 16
layout(set = 0, binding = 1) uniform sampler2D  atlas;
//@@ step 15
layout(std430, set = 1, binding = 0) readonly buffer Corners { Corner corners[]; };
layout(std430, set = 1, binding = 1) readonly buffer Indices { uint indices[]; };

layout(push_constant) uniform Camera { mat4 viewProjection; } camera;
//@@ step 13

layout(location = 0) out vec4 colour;

const vec3  kGrout      = vec3(0.16, 0.14, 0.12);   // where no tessera is
//@@ step 16
const float kAtlasSize  = 256.0;                    // texels across the atlas
const float kShare      = 0.25;                     // a stone's part of the atlas, each way
//@@ step 17
const float kLastLevel  = 4.0;                      // the atlas's last level: a stone is one block there
//@@ step 13 until 15

// A colour of its own for every id.
vec3 IdColour(uint id)
{
    const uint h = id * 2654435761u;
    return vec3(float((h >> 8) & 255u), float((h >> 16) & 255u), float((h >> 24) & 255u)) / 255.0;
}
//@@ step 15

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
//@@ step 13

void main()
{
    const ivec2 pixel = ivec2(gl_FragCoord.xy);
    const uint  id    = texelFetch(ids, pixel, 0).r;
    if (id == 0u)
    {
        colour = vec4(kGrout, 1.0);
        return;
    }
//@@ step 13 until 15
    colour = vec4(IdColour(id), 1.0);
//@@ step 15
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
//@@ step 16
    const uint stone = corners[indices[3u * triangle]].stone;
//@@ step 15

    // The coordinate here, and one pixel right and one pixel down, all on this triangle.
    const vec2 here = UVAt(gl_FragCoord.xy, s, c, uv);
    const vec2 dx   = UVAt(gl_FragCoord.xy + vec2(1.0, 0.0), s, c, uv) - here;
    const vec2 dy   = UVAt(gl_FragCoord.xy + vec2(0.0, 1.0), s, c, uv) - here;
//@@ step 15 until 16
    colour = vec4(here, 0.0, 1.0);
//@@ step 16

    // Into the atlas: the stone's part, a quarter each way, and the rates a quarter as large.
    const vec2 origin = vec2(float(stone % 4u), float(stone / 4u)) * kShare;
    const vec2 ddx    = dx * kShare;
    const vec2 ddy    = dy * kShare;
//@@ step 16 until 17
    colour = vec4(textureGrad(atlas, origin + here * kShare, ddx, ddy).rgb, 1.0);
//@@ step 17
    // Half a texel of the coarser of the two levels the sampler blends: the coordinate keeps that far inside its
    // stone, so that the filter never reaches a neighbour's texels.
    const float lambda = log2(max(length(ddx), length(ddy)) * kAtlasSize);
    const float inset  = 0.5 * exp2(clamp(ceil(lambda), 0.0, kLastLevel)) / kAtlasSize;
    const vec2  at     = clamp(origin + here * kShare, origin + inset, origin + kShare - inset);
    colour = vec4(textureGrad(atlas, at, ddx, ddy).rgb, 1.0);
//@@ step 13
}
//@@ end
