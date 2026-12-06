//@@ step 15
#version 450

// The first pass: a corner of the ball, already in the world, through the camera; its place, normal and uv go on.
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUv;

layout(push_constant) uniform Scene
{
    mat4  viewProjection;
    float dimples;
} scene;

layout(location = 0) out vec3 v_world;
layout(location = 1) out vec3 v_normal;
layout(location = 2) out vec2 v_uv;

void main()
{
    v_world     = inPosition;
    v_normal    = inNormal;
    v_uv        = inUv;
    gl_Position = scene.viewProjection * vec4(inPosition, 1.0);
}
//@@ end
