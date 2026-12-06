//@@ step 13
#version 450

layout(location = 0) in vec3 inPosition;   // in the world
layout(location = 1) in vec2 inUv;

layout(push_constant) uniform Camera
{
    mat4 viewProjection;
} camera;

layout(location = 0) out vec2 outUv;

void main()
{
    outUv       = inUv;
    gl_Position = camera.viewProjection * vec4(inPosition, 1.0);
}
//@@ end
