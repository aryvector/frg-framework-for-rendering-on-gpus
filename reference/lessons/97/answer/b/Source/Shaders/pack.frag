//@@ step 15
#version 450

// The first pass: the hammered normal, turned into the world by a frame worked out from derivatives (Lesson 33), and
// stored four ways at once.
layout(location = 0) in vec3 v_world;
layout(location = 1) in vec3 v_normal;
layout(location = 2) in vec2 v_uv;

layout(push_constant) uniform Scene
{
    mat4  viewProjection;
    float dimples;
} scene;

layout(location = 0) out vec4 outAlbedo;   // R8G8B8A8_UNORM: the copper, and a 1: something is here
layout(location = 1) out vec4 outFloats;   // R16G16B16A16_SFLOAT: x, y, z as they are
//@@ step 16
layout(location = 2) out vec4 outBytes;    // R8G8B8A8_UNORM: x, y, z, each from -1..1 to 0..1
layout(location = 3) out vec2 outOct8;     // R8G8_UNORM: octahedral, each from -1..1 to 0..1
layout(location = 4) out vec2 outOct16;    // R16G16_UNORM: the same, in 16 bits
//@@ step 15

// ---- Given in the README: the hammered surface. ----
// The normal at uv in tangent space: x where u grows, y where v grows, z out of the surface. Each cell of uv holds
// one dent, a shallow bowl: flat in its middle, steepest part-way out, flat again at its rim. No dents near the poles.
vec3 Hammered(vec2 uv)
{
    const vec2  inCell = fract(uv * vec2(scene.dimples, 0.5 * scene.dimples)) - 0.5;
    const float r      = length(inCell) / 0.42;   // 0 in the dent's middle, 1 at its rim
    if (r >= 1.0 || r == 0.0)
        return vec3(0.0, 0.0, 1.0);
    const float fade  = smoothstep(0.10, 0.25, uv.y) * smoothstep(0.90, 0.75, uv.y);
    const float slope = 1.6 * fade * r * (1.0 - r * r);
    return normalize(vec3(-slope * inCell / length(inCell), 1.0));
}
// ---- End of the given part. ----

//@@ step 16
// A unit vector as a point of the square -1..1: onto the octahedron |x| + |y| + |z| = 1, seen from above; the lower
// half's four triangles folded outwards, each over its outer edge, into the square's corners.
vec2 OctEncode(vec3 n)
{
    n /= abs(n.x) + abs(n.y) + abs(n.z);
    if (n.z < 0.0)
        n.xy = (1.0 - abs(n.yx)) * vec2(n.x >= 0.0 ? 1.0 : -1.0, n.y >= 0.0 ? 1.0 : -1.0);
    return n.xy;
}

//@@ step 15
void main()
{
    // The frame, Lesson 33's: T where u grows, B where v grows, N out of the surface.
    const vec3  N     = normalize(v_normal);
    const vec3  dpdx  = dFdx(v_world), dpdy = dFdy(v_world);
    const vec2  duvdx = dFdx(v_uv), duvdy = dFdy(v_uv);
    const float det   = duvdx.x * duvdy.y - duvdx.y * duvdy.x;
    const vec3  dpdu  = (dpdx * duvdy.y - dpdy * duvdx.y) / det;
    const vec3  dpdv  = (dpdy * duvdx.x - dpdx * duvdy.x) / det;
    const vec3  T     = normalize(dpdu - N * dot(N, dpdu));
    const float handedness = dot(cross(N, T), dpdv) < 0.0 ? -1.0 : 1.0;
    const vec3  B     = cross(N, T) * handedness;
    const vec3  tn    = Hammered(v_uv);
    const vec3  n     = normalize(tn.x * T + tn.y * B + tn.z * N);

    outAlbedo = vec4(0.95, 0.64, 0.54, 1.0);
    outFloats = vec4(n, 1.0);
//@@ step 16
    outBytes  = vec4(n * 0.5 + 0.5, 1.0);
    const vec2 oct = OctEncode(n) * 0.5 + 0.5;
    outOct8  = oct;
    outOct16 = oct;
//@@ step 15
}
//@@ end
