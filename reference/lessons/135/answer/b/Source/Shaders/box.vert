//@@ step 15
#version 450

layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 albedo;
layout(location = 3) in float emission;

layout(push_constant) uniform Push
{
    mat4 viewProjection;
    uint term;   // which term this view shows: terms.frag's
} push;

layout(location = 0) out vec3 worldPosition;
layout(location = 1) out vec3 worldNormal;
layout(location = 2) out vec3 surfaceAlbedo;
layout(location = 3) flat out float surfaceEmission;

// The box is built in the world: no model matrix.
void main()
{
    worldPosition   = position;
    worldNormal     = normal;
    surfaceAlbedo   = albedo;
    surfaceEmission = emission;
    gl_Position     = push.viewProjection * vec4(position, 1.0);
}
