//@@ step 11
#version 460
// Every draw of a moon: the vertex moved to its moon's place, and put on the screen by the camera's view-projection.
// The fragment shaders get the world position and the vertex normal, each blended across the triangle.

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;

layout(set = 0, binding = 1) uniform Camera { mat4 viewProjection; } camera;
layout(push_constant) uniform Draw { vec4 place; uint start; } draw;

layout(location = 0) out vec3 worldPosition;
layout(location = 1) out vec3 worldNormal;

void main()
{
    worldPosition = inPosition + draw.place.xyz;
    worldNormal   = inNormal;   // a move turns no normal
    gl_Position   = camera.viewProjection * vec4(worldPosition, 1.0);
}
//@@ end
