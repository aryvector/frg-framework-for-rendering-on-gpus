//@@ step 10
#version 460

// The G-buffer's vertex shader: each vertex of the courtyard's patches to the view, and what the fragment shader
// writes passed on: the point in the world, the patch's normal, and its surface's number.
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec2 uv;   // x: the surface's number

layout(set = 0, binding = 0, std140) uniform Scene
{
    mat4 viewProjection;
    vec4 eye;
    vec4 toSun;
    uint frame;
    uint samples;
    uint view;
    uint padding;
} scene;

layout(location = 0) out vec3 vPosition;
layout(location = 1) out vec3 vNormal;
layout(location = 2) flat out uint vSurface;

void main()
{
    vPosition   = position;
    vNormal     = normal;
    vSurface    = uint(uv.x + 0.5);
    gl_Position = scene.viewProjection * vec4(position, 1.0);
}
//@@ end
