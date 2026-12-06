//@@ step 16
#version 460
#extension GL_EXT_ray_tracing : require

//@@ step 19
layout(set = 0, binding = 1) uniform accelerationStructureEXT scene;
//@@ step 16
layout(set = 0, binding = 2, std430) readonly buffer Vertices { float vertices[]; };   // the ball's: 8 floats a vertex
layout(set = 0, binding = 3, std430) readonly buffer Indices { uint indices[]; };      // the ball's: 3 a triangle

layout(location = 0) rayPayloadInEXT vec3 colour;
//@@ step 19
layout(location = 1) rayPayloadEXT float sunSeen;
//@@ step 16
hitAttributeEXT vec2 bary;   // the weights of the triangle's corners 1 and 2

const uint kBall = 0u, kGreen = 1u;   // the custom indices

const vec3 kSunDirection = vec3(-0.5025, 0.7035, 0.5025);   // from the left, above, behind the camera: length 1
const vec3 kSkyLight     = vec3(0.20, 0.24, 0.30);
const vec3 kSunLight     = vec3(1.00, 0.94, 0.82);

const vec3  kBallColour   = vec3(0.82, 0.82, 0.80);
//@@ step 17
const vec2  kDimples      = vec2(24.0, 12.0);   // dimples around the ball, and from pole to pole
const float kDimpleRadius = 0.38;               // in a dimple's cell, which is 1 across
const float kDimpleSlope  = 1.5;
//@@ step 16

const vec3  kGrass[2]   = vec3[2](vec3(0.09, 0.26, 0.05), vec3(0.13, 0.34, 0.07));
const float kStripeWide = 1.2;

// One corner of the triangle hit: its index, then its vertex, 8 floats a vertex (Common::Vertex3D).
struct Corner
{
    vec3 position;
    vec3 normal;
    vec2 uv;
};
Corner Fetch(uint corner)
{
    const uint at = indices[3u * uint(gl_PrimitiveID) + corner] * 8u;
    return Corner(vec3(vertices[at], vertices[at + 1u], vertices[at + 2u]),
                  vec3(vertices[at + 3u], vertices[at + 4u], vertices[at + 5u]), vec2(vertices[at + 6u], vertices[at + 7u]));
}
//@@ step 17

// The dimples' normal map, in tangent space: x along T, y along B, z out of the surface. Inside a dimple the surface
// is a shallow cup, its normal tilted towards the dimple's centre.
vec3 DimpleNormal(vec2 uv)
{
    const vec2 d = fract(uv * kDimples) - 0.5;
    if (length(d) >= kDimpleRadius)
        return vec3(0.0, 0.0, 1.0);
    return normalize(vec3(-d * kDimpleSlope, 1.0));
}
//@@ step 16

void main()
{
    const vec3 point = gl_WorldRayOriginEXT + gl_WorldRayDirectionEXT * gl_HitTEXT;
    if (gl_InstanceCustomIndexEXT == kGreen)
    {
//@@ step 16 until 19
        // The green: mown in stripes, lit by the sun everywhere until the shadow rays (Step 19).
        const vec3 grass = kGrass[int(floor(point.x / kStripeWide)) & 1];
        colour = grass * (kSkyLight + kSunLight * kSunDirection.y);
//@@ step 19
        // The green: mown in stripes, lit by the sun where a shadow ray says it is seen.
        const vec3 grass = kGrass[int(floor(point.x / kStripeWide)) & 1];
        sunSeen = 0.0;
        traceRayEXT(scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT,
                    0xFF, 0, 1, 1, point, 0.001, kSunDirection, 1000.0, 1);
        colour = grass * (kSkyLight + kSunLight * kSunDirection.y * sunSeen);
//@@ step 16
        return;
    }

    // The ball. The three corners, and the weights of each at the point hit.
    const Corner c0 = Fetch(0u), c1 = Fetch(1u), c2 = Fetch(2u);
    const vec3   w  = vec3(1.0 - bary.x - bary.y, bary.x, bary.y);
    const vec3   n  = normalize(c0.normal * w.x + c1.normal * w.y + c2.normal * w.z);
//@@ step 17
    const vec2   uv = c0.uv * w.x + c1.uv * w.y + c2.uv * w.z;

    // The tangent frame from the triangle's edges (Lesson 33): how the position moves as u, and as v, grows.
    const vec3  e1 = c1.position - c0.position, e2 = c2.position - c0.position;
    const vec2  d1 = c1.uv - c0.uv, d2 = c2.uv - c0.uv;
    const float det = d1.x * d2.y - d2.x * d1.y;
    const vec3  dPdu = (e1 * d2.y - e2 * d1.y) / det;
    const vec3  dPdv = (e2 * d1.x - e1 * d2.x) / det;
//@@ step 16

    // Into the world: the ball's transform is a turn and a move, so its upper 3 x 3 turns normals too.
    const mat3 toWorld = mat3(gl_ObjectToWorldEXT);
    const vec3 N = normalize(toWorld * n);
//@@ step 16 until 17
    colour = kBallColour * (kSkyLight + kSunLight * max(dot(N, kSunDirection), 0.0));
//@@ step 17
    const vec3 U = toWorld * dPdu, V = toWorld * dPdv;
    const vec3 T = normalize(U - N * dot(N, U));
    vec3       B = cross(N, T);
    if (dot(B, V) < 0.0)
        B = -B;   // the frame's handedness: B points the way v grows

    const vec3 m       = DimpleNormal(uv);
    const vec3 shading = normalize(T * m.x + B * m.y + N * m.z);
    colour = kBallColour * (kSkyLight + kSunLight * max(dot(shading, kSunDirection), 0.0));
//@@ step 16
}
//@@ end
