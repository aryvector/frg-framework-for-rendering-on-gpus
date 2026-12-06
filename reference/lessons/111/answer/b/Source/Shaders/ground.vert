//@@ step 11
#version 450
// The floor: a square 25 across at y = 0, its green darker towards the back.
layout(push_constant) uniform Camera
{
    mat4 viewProjection;
} camera;

layout(location = 0) out vec3 colour;

const vec2 kCorners[6] = vec2[](vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, -1), vec2(1, 1), vec2(-1, 1));

void main()
{
    const vec2 corner = kCorners[gl_VertexIndex];
    colour = mix(vec3(0.07, 0.11, 0.09), vec3(0.20, 0.31, 0.20), corner.y * 0.5 + 0.5);
    gl_Position = camera.viewProjection * vec4(12.5 * corner.x, 0.0, 12.5 * corner.y, 1.0);
}
//@@ end
