//@@ step 14
#version 460

// The first pass's vertices: a tessera's corner, put on the screen.
layout(location = 0) in vec3 position;

layout(push_constant) uniform Camera { mat4 viewProjection; } camera;

void main()
{
    gl_Position = camera.viewProjection * vec4(position, 1.0);
}
//@@ end
