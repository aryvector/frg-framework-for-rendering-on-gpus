//@@ step 12
#version 450
// The bars: command c is a bar 33 pixels wide from x = 16 + 41c, standing on row 506, 2 pixels tall for each toy it
// draws, in its material's colour.
struct Command
{
    uint indexCount;
    uint instanceCount;
    uint firstIndex;
    int  vertexOffset;
    uint firstInstance;
};

layout(std430, set = 0, binding = 4) readonly buffer Commands
{
    Command commands[12];
};

layout(location = 0) out vec3 colour;

const vec2 kCorners[6] = vec2[](vec2(0, 0), vec2(1, 0), vec2(1, 1), vec2(0, 0), vec2(1, 1), vec2(0, 1));
const vec3 kMaterials[3] = vec3[](vec3(0.80, 0.42, 0.28), vec3(0.28, 0.62, 0.88), vec3(0.95, 0.74, 0.26));

void main()
{
    const uint c = uint(gl_InstanceIndex);
    const vec2 corner = kCorners[gl_VertexIndex];
    const float height = 2.0 * float(commands[c].instanceCount);
    const vec2 pixel = vec2(16.0 + 41.0 * float(c) + 33.0 * corner.x, 506.0 - height * corner.y);
    colour = kMaterials[c / 4u];
    gl_Position = vec4(pixel / vec2(512.0) * 2.0 - 1.0, 0.0, 1.0);
}
//@@ end
