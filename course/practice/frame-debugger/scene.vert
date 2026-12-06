#version 450
// The practice scene's vertex shader. Capture a frame in RenderDoc and this is the source you will step through.
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;

layout(set = 0, binding = 0) uniform Camera { mat4 viewProjection; vec4 lightDirection; } camera;
layout(push_constant) uniform Object { mat4 model; } object;

layout(location = 0) out vec3 outNormal;
layout(location = 1) out vec2 outUv;

void main()
{
    gl_Position = camera.viewProjection * object.model * vec4(inPosition, 1.0);
    outNormal = mat3(object.model) * inNormal;
    outUv = inUv;
}
