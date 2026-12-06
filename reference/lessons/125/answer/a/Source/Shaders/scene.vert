//@@ step 10
#version 460
// Every draw of the yard: the vertex placed in the world by the object's model matrix, and on the screen by the
// camera's view-projection. The fragment shader gets the world position, the normal, and the vertex as it came in.

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;

layout(set = 0, binding = 1) uniform Camera { mat4 viewProjection; } camera;
layout(push_constant) uniform Draw { mat4 model; vec4 colour; uint kind; } draw;

layout(location = 0) out vec3 worldPosition;
layout(location = 1) out vec3 worldNormal;
layout(location = 2) out vec3 objectPosition;

void main()
{
    const vec4 world = draw.model * vec4(inPosition, 1.0);
    worldPosition  = world.xyz;
    worldNormal    = mat3(draw.model) * inNormal;   // every normal here is along an axis the scale keeps
    objectPosition = inPosition;
    gl_Position    = camera.viewProjection * world;
}
//@@ end
