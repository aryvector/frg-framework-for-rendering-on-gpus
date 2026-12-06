//@@ step 15
#version 460
// Both draws: the vertex placed in the world by the object's model matrix, and on the screen by the camera. The
// fragment shaders get the world position, the normal and the texture coordinate.

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;

layout(set = 0, binding = 1) uniform Camera { mat4 viewProjection; vec4 eye; } camera;
layout(push_constant) uniform Draw { mat4 model; vec4 colour; } draw;

layout(location = 0) out vec3 worldPosition;
layout(location = 1) out vec3 worldNormal;
layout(location = 2) out vec2 uv;

void main()
{
    const vec4 world = draw.model * vec4(inPosition, 1.0);
    worldPosition = world.xyz;
    worldNormal   = mat3(draw.model) * inNormal;   // the balls are scaled the same way along every axis
    uv            = inUv;
    gl_Position   = camera.viewProjection * world;
}
//@@ end
