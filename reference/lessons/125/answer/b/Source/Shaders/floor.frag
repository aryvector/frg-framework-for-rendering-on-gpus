//@@ step 15
#version 460
//@@ step 16
#extension GL_EXT_ray_query : require
//@@ step 15 until 16
// The floor: polished tiles, black and white, lit by the sun.
//@@ step 16 until 18
// The floor: polished tiles, black and white. Each fragment asks a ray query what it mirrors, a ball or the sky, and
// mixes that in.
//@@ step 18
// The floor: polished tiles, black and white, with bevelled edges from a normal map in tangent space. Each fragment
// asks a ray query what it mirrors, a ball or the sky, and mixes that in by Schlick's Fresnel term.
//@@ step 15

layout(location = 0) in vec3 worldPosition;
layout(location = 1) in vec3 worldNormal;
layout(location = 2) in vec2 uv;

//@@ step 16
layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;
layout(set = 0, binding = 1) uniform Camera { mat4 viewProjection; vec4 eye; } camera;

//@@ step 15
layout(location = 0) out vec4 outColour;

const vec3  kSun      = normalize(vec3(0.5, 0.9, 0.6));   // the balls' sun
const float kAmbient  = 0.25;
const float kTiles    = 30.0;                             // tiles across the floor: one a unit
const vec3  kWhite    = vec3(0.80, 0.79, 0.76);
const vec3  kBlack    = vec3(0.05, 0.05, 0.06);
//@@ step 16
const vec3  kHorizon  = vec3(0.722, 0.784, 0.863);        // the sky
const vec3  kZenith   = vec3(0.25, 0.42, 0.75);
const float kF0       = 0.04;                             // polished stone, square on
const float kStart    = 0.001;                            // the reflection ray's tmin
//@@ step 18
const float kBevel    = 0.08;                             // each edge's bevel, in parts of a tile
const float kSlope    = 0.6;                              // how steeply a bevel leans

//@@ step 16
vec3 Sky(vec3 d)
{
    return mix(kHorizon, kZenith, clamp(d.y * 1.5, 0.0, 1.0));
}

//@@ step 15
// A surface's own colour, lit by the sun.
vec3 Lit(vec3 albedo, vec3 n)
{
    return albedo * (kAmbient + (1.0 - kAmbient) * max(dot(n, kSun), 0.0));
}

//@@ step 16
// A ball's point seen from direction toEye: ball.frag's Shade, its colour lit and a highlight.
vec3 Shade(vec3 albedo, vec3 n, vec3 toEye)
{
    return Lit(albedo, n) + 0.35 * pow(max(dot(n, normalize(kSun + toEye)), 0.0), 60.0);
}

//@@ step 18
// The normal map: in tangent space, x along u, y along v, z out of the floor. Flat inside a tile; on its bevels,
// leaning out towards the tile's edge.
vec3 TileNormal(vec2 tile)
{
    const vec2 f = fract(tile);
    vec2 lean = vec2(0.0);
    lean.x = f.x < kBevel ? -kSlope : f.x > 1.0 - kBevel ? kSlope : 0.0;
    lean.y = f.y < kBevel ? -kSlope : f.y > 1.0 - kBevel ? kSlope : 0.0;
    return normalize(vec3(lean, 1.0));
}

//@@ step 16
// What the floor mirrors along r: the ball the ray meets first, lit, or the sky.
vec3 Mirrored(vec3 from, vec3 r)
{
    rayQueryEXT q;
    rayQueryInitializeEXT(q, scene, gl_RayFlagsNoneEXT, 0xFF, from, kStart, r, 100.0);
    while (rayQueryProceedEXT(q))
    {
    }
    if (rayQueryGetIntersectionTypeEXT(q, true) != gl_RayQueryCommittedIntersectionTriangleEXT)
        return Sky(r);
    const vec3 hit    = from + r * rayQueryGetIntersectionTEXT(q, true);
    const vec3 centre = rayQueryGetIntersectionObjectToWorldEXT(q, true)[3];   // the ball's centre: its move
    const uint c      = rayQueryGetIntersectionInstanceCustomIndexEXT(q, true);  // its colour, 0xRRGGBB
    const vec3 albedo = vec3((c >> 16) & 0xFFu, (c >> 8) & 0xFFu, c & 0xFFu) / 255.0;
    return Shade(albedo, normalize(hit - centre), -r);
}

//@@ step 15
void main()
{
//@@ step 18
    // The frame from derivatives (Lesson 33): T where u grows, B where v grows, N the floor's normal.
//@@ step 15
    const vec3  N     = normalize(worldNormal);
//@@ step 18
    const vec3  dpdx  = dFdx(worldPosition), dpdy = dFdy(worldPosition);
    const vec2  duvdx = dFdx(uv), duvdy = dFdy(uv);
    const float det   = duvdx.x * duvdy.y - duvdx.y * duvdy.x;
    const vec3  dpdu  = (dpdx * duvdy.y - dpdy * duvdx.y) / det;
    const vec3  dpdv  = (dpdy * duvdx.x - dpdx * duvdy.x) / det;
    const vec3  T     = normalize(dpdu - N * dot(N, dpdu));
    const vec3  B     = cross(N, T) * (dot(cross(N, T), dpdv) < 0.0 ? -1.0 : 1.0);
//@@ step 15

    const vec2 tile = uv * kTiles;
//@@ step 18
    const vec3 n    = normalize(mat3(T, B, N) * TileNormal(tile));
//@@ step 16
    const vec3 V    = normalize(camera.eye.xyz - worldPosition);
//@@ step 15
    const bool dark = ((int(floor(tile.x)) + int(floor(tile.y))) & 1) == 0;
//@@ step 15 until 16
    outColour = vec4(Lit(dark ? kBlack : kWhite, N), 1.0);
//@@ step 16 until 17
    // For now a fixed share, F0, of what the ray brings back, taken from the floor's own colour.
    outColour = vec4(Lit(dark ? kBlack : kWhite, N) * (1.0 - kF0) + Mirrored(worldPosition, reflect(-V, N)) * kF0, 1.0);
//@@ step 17

//@@ step 17 until 18
    // Schlick (Lesson 38): for a mirror, the angle is between N and V.
    const float F    = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(N, V), 0.0), 5.0);
    outColour = vec4(Lit(dark ? kBlack : kWhite, N) * (1.0 - F) + Mirrored(worldPosition, reflect(-V, N)) * F, 1.0);
//@@ step 18
    // Schlick (Lesson 38): for a mirror, the angle is between n and V.
    const float F    = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(n, V), 0.0), 5.0);
    outColour = vec4(Lit(dark ? kBlack : kWhite, n) * (1.0 - F) + Mirrored(worldPosition, reflect(-V, n)) * F, 1.0);
//@@ step 15
}
//@@ end
