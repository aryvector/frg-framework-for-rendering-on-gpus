//@@ step 11
#version 450

// Both first passes: a corner of a gem, already in the world, through the camera.
layout(location = 0) in vec3 inPosition;

layout(push_constant) uniform Camera
{
    mat4 viewProjection;
} camera;

void main()
{
    gl_Position = camera.viewProjection * vec4(inPosition, 1.0);
}
//@@ end
