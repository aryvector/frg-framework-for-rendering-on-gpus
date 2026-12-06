//@@ step 14
#version 450
// The census: instance k is a bar 24 pixels wide, 3 pixels tall for each house of kind k, read from command k.
struct Command
{
    uint indexCount;
    uint instanceCount;
    uint firstIndex;
    int  vertexOffset;
    uint firstInstance;
};

layout(std430, set = 0, binding = 0) readonly buffer Commands
{
    Command commands[3];
};

layout(location = 0) flat out vec3 shade;

const vec3 kColours[3] = vec3[3](vec3(217, 100, 74) / 255.0, vec3(181, 131, 90) / 255.0, vec3(143, 168, 200) / 255.0);
const vec2 kCorners[6] = vec2[6](vec2(0, 0), vec2(1, 0), vec2(1, 1), vec2(0, 0), vec2(1, 1), vec2(0, 1));

void main()
{
    float height = 3.0 * float(commands[gl_InstanceIndex].instanceCount);
    vec2 topLeft = vec2(420.0 + 32.0 * float(gl_InstanceIndex), 400.0 - height);
    vec2 pixel = topLeft + kCorners[gl_VertexIndex] * vec2(24.0, height);
    gl_Position = vec4(pixel / 256.0 - 1.0, 0.0, 1.0);
    shade = kColours[gl_InstanceIndex];
}
//@@ end
