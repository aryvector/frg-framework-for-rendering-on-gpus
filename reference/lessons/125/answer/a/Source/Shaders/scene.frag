//@@ step 10
#version 460
//@@ step 11
#extension GL_EXT_ray_query : require
//@@ step 10 until 11
// Every fragment of the yard: lit by the lamp. The trellises' holes are cut out.
//@@ step 11
// Every fragment of the yard: lit by the lamp unless a ray query finds something between it and the lamp. The
// trellises are not opaque: the traversal hands each of their triangles to this shader as a candidate, and the shader
// decides, by the same rule that cuts their holes when they are drawn.
//@@ step 10

layout(location = 0) in vec3 worldPosition;
layout(location = 1) in vec3 worldNormal;
layout(location = 2) in vec3 objectPosition;

//@@ step 11
layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;
//@@ step 10
layout(push_constant) uniform Draw { mat4 model; vec4 colour; uint kind; } draw;

layout(location = 0) out vec4 outColour;

const uint  kSolid = 0u, kLattice = 1u, kLamp = 2u;
const vec3  kLight   = vec3(-1.4, 2.8, -0.9);   // the lamp
const float kAmbient = 0.16;                    // the night's light, everywhere
//@@ step 11
const float kStart   = 0.001;                   // the ray's tmin: a little off the surface it leaves
//@@ step 10
const float kCells   = 6.0;                     // a trellis is 6 x 6 cells
const float kBar     = 0.3;                     // the bars take this much of each cell, along each side

// A trellis's rule, in its own space (the square, x and z from -0.5 to 0.5): a bar, or a hole.
bool OnBar(vec3 p)
{
    const vec2 cell = fract((p.xz + 0.5) * kCells);
    return cell.x < kBar || cell.y < kBar;
}

//@@ step 11
// Whether the lamp is hidden from this point: a ray from it towards the lamp, which ends at the lamp.
bool Shadowed(vec3 from)
{
    const vec3  toLight = kLight - from;
    const float reach   = length(toLight);
    rayQueryEXT q;
    rayQueryInitializeEXT(q, scene, gl_RayFlagsTerminateOnFirstHitEXT, 0x01, from, kStart, toLight / reach, reach);
    while (rayQueryProceedEXT(q))
    {
        // A trellis's triangle: a hit where the ray crossed a bar, found in the trellis's own space.
        if (rayQueryGetIntersectionTypeEXT(q, false) == gl_RayQueryCandidateIntersectionTriangleEXT)
        {
            const vec3 p = rayQueryGetIntersectionObjectRayOriginEXT(q, false) +
                           rayQueryGetIntersectionObjectRayDirectionEXT(q, false) * rayQueryGetIntersectionTEXT(q, false);
            if (OnBar(p))
                rayQueryConfirmIntersectionEXT(q);
        }
    }
    return rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCommittedIntersectionTriangleEXT;
}

//@@ step 10
void main()
{
    if (draw.kind == kLamp)
    {
        outColour = draw.colour;
        return;
    }
    if (draw.kind == kLattice && !OnBar(objectPosition))
        discard;
    const vec3  toLight = kLight - worldPosition;
    const float lambert = max(dot(normalize(worldNormal), normalize(toLight)), 0.0);
    const float fall    = 9.0 / (1.0 + dot(toLight, toLight));   // the lamp's light thins with distance
//@@ step 10 until 11
    const float lit     = lambert * fall;
//@@ step 11
    const float lit     = lambert > 0.0 && !Shadowed(worldPosition) ? lambert * fall : 0.0;
//@@ step 10
    outColour = vec4(draw.colour.rgb * (kAmbient + lit), 1.0);
}
//@@ end
