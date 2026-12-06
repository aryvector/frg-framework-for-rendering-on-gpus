//@@ step 10
#version 460

// The first pass's vertices: a tile's corner, its texture coordinate and its texture's place, handed on as they are.
layout(location = 0) in vec3 position;
layout(location = 1) in vec2 uv;
layout(location = 2) in uint place;

layout(push_constant) uniform Camera { mat4 viewProjection; } camera;

layout(location = 0) out vec2 outUv;
layout(location = 1) flat out uint outPlace;

void main()
{
    outUv       = uv;
    outPlace    = place;
    gl_Position = camera.viewProjection * vec4(position, 1.0);
}
//@@ end
