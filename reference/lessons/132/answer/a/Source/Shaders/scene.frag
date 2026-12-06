//@@ step 11
#version 460
//@@ step 12
#extension GL_EXT_ray_query : require
//@@ step 11
// A moon's surface, shaded with the smooth normal: the vertex normals blended, so the flat triangles look round.
//@@ step 12
// In shadow where a ray query towards the sun meets a triangle.
//@@ step 13
// The ray starts from the offset origin alone (the left moon) or from Hanika's shift (the right moon).
//@@ step 11

layout(location = 0) in vec3 worldPosition;   // on the flat triangle
layout(location = 1) in vec3 worldNormal;     // the vertex normals blended: the smooth normal, not yet of length 1

//@@ step 12
layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;
layout(set = 0, binding = 2, std430) readonly buffer Vertices { float vertexData[]; };   // Common::Vertex3D: 8 floats
layout(set = 0, binding = 3, std430) readonly buffer Indices { uint index[]; };
//@@ step 11
layout(push_constant) uniform Draw { vec4 place; uint start; } draw;

layout(location = 0) out vec4 outColour;

//@@ step 13
const uint  kOffsetAlone = 0u, kShifted = 1u;
//@@ step 11
const vec3  kSun     = normalize(vec3(1.0, 0.35, 0.3));   // towards the sun
const vec3  kAlbedo  = vec3(0.85, 0.8, 0.75);
const float kAmbient = 0.04;
//@@ step 12

// Vertex v of the mesh, from the vertex buffer, as the world has it: its position moved to this moon's place.
vec3 Position(uint v) { return vec3(vertexData[8u * v], vertexData[8u * v + 1u], vertexData[8u * v + 2u]) + draw.place.xyz; }
vec3 Normal(uint v) { return vec3(vertexData[8u * v + 3u], vertexData[8u * v + 4u], vertexData[8u * v + 5u]); }

// Lesson 129's OffsetRayOrigin: p moved off its surface along the unit normal n, by float steps.
vec3 OffsetRayOrigin(vec3 p, vec3 n)
{
    const ivec3 of = ivec3(256.0 * n);
    const vec3  stepped = intBitsToFloat(floatBitsToInt(p) + ivec3(p.x < 0.0 ? -of.x : of.x, p.y < 0.0 ? -of.y : of.y,
                                                                    p.z < 0.0 ? -of.z : of.z));
    return vec3(abs(p.x) < 1.0 / 32.0 ? p.x + n.x / 65536.0 : stepped.x,
                abs(p.y) < 1.0 / 32.0 ? p.y + n.y / 65536.0 : stepped.y,
                abs(p.z) < 1.0 / 32.0 ? p.z + n.z / 65536.0 : stepped.z);
}

// Whether anything lies between o and the sun.
bool Blocked(vec3 o)
{
    rayQueryEXT q;
    rayQueryInitializeEXT(q, scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF, o, 0.0, kSun, 100.0);
    while (rayQueryProceedEXT(q)) {}
    return rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCommittedIntersectionTriangleEXT;
}
//@@ step 11

void main()
{
    const vec3 ns  = normalize(worldNormal);
    float      lit = max(dot(ns, kSun), 0.0);
//@@ step 12
    if (lit > 0.0)
    {
        // The triangle under this fragment, from the mesh's own buffers.
        const uint t  = uint(gl_PrimitiveID);
        const uint i0 = index[3u * t], i1 = index[3u * t + 1u], i2 = index[3u * t + 2u];
        const vec3 A = Position(i0), B = Position(i1), C = Position(i2);
        const vec3 p = worldPosition;
        const vec3 face = cross(B - A, C - A);
        const vec3 ng = normalize(dot(face, ns) < 0.0 ? -face : face);   // the flat normal, on the smooth one's side

        vec3 origin = p;
//@@ step 13
        if (draw.start == kShifted)
        {
            const vec3 nA = Normal(i0), nB = Normal(i1), nC = Normal(i2);
            // Where p lies in the triangle: each corner's share, the area of the triangle p makes with the other two.
            const float wA = dot(cross(C - B, p - B), face) / dot(face, face);
            const float wB = dot(cross(A - C, p - C), face) / dot(face, face);
            const float wC = 1.0 - wA - wB;
            // Hanika's shift: p lifted onto each corner's tangent plane where it lies below it, the three blended.
            vec3 tA = p - A, tB = p - B, tC = p - C;
            tA -= min(dot(tA, nA), 0.0) * nA;
            tB -= min(dot(tB, nB), 0.0) * nB;
            tC -= min(dot(tC, nC), 0.0) * nC;
            origin = wA * (A + tA) + wB * (B + tB) + wC * (C + tC);
        }
//@@ step 12
        if (Blocked(OffsetRayOrigin(origin, ng)))
            lit = 0.0;
    }
//@@ step 11
    outColour = vec4(kAlbedo * (lit + kAmbient), 1.0);
}
//@@ end
