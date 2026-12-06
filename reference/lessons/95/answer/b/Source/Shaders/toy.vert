//@@ step 18
#version 460

// One toy's vertex. Which toy: gl_InstanceIndex, which starts at the draw command's firstInstance.
layout(std430, set = 0, binding = 0) readonly buffer Toys { mat4 models[]; };
layout(push_constant) uniform Camera { mat4 viewProjection; } camera;

layout(location = 0) in vec3 inPosition;
layout(location = 0) flat out uint toy;

void main()
{
    toy         = uint(gl_InstanceIndex);
    gl_Position = camera.viewProjection * models[gl_InstanceIndex] * vec4(inPosition, 1.0);
}
//@@ end
