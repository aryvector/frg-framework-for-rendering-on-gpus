//@@ step 8
#version 450
// The pillar: a cube of side 1, scaled and moved, lit once a vertex (each face has its own normal).
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;

layout(push_constant) uniform Camera
{
    mat4 view;
    mat4 projection;
} camera;

layout(location = 0) out vec3 colour;

const vec3 kCentre = vec3(2.3, 0.9, 1.8);
const vec3 kSize   = vec3(0.5, 3.6, 0.5);
const vec3 kStone  = vec3(140.0, 128.0, 112.0) / 255.0;
const vec3 kLight  = normalize(vec3(0.4, 0.5, 0.75));

void main()
{
    colour = kStone * (0.3 + 0.7 * max(dot(normal, kLight), 0.0));
    gl_Position = camera.projection * camera.view * vec4(kCentre + kSize * position, 1.0);
}
//@@ end
