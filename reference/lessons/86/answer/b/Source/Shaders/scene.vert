//@@ step 15
#version 450
// One vertex of a box: the cube's vertex, scaled by the box's half sizes and moved to its centre.
layout(location = 0) in vec3 position;   // the cube's: -1 to 1 each way
layout(location = 1) in vec3 normal;

struct Box
{
    vec4 centre;
    vec4 halfSize;
    vec4 colour;
};
layout(std430, set = 0, binding = 0) readonly buffer Boxes { Box boxes[]; };

layout(push_constant) uniform Draw
{
    mat4 viewProjection;
    uint mode;
} draw;

layout(location = 0) flat out vec3 faceNormal;
layout(location = 1) flat out vec3 colour;

void main()
{
    const Box box = boxes[gl_InstanceIndex];
    faceNormal = normal;
    colour = box.colour.rgb;
    gl_Position = draw.viewProjection * vec4(box.centre.xyz + position * box.halfSize.xyz, 1.0);
}
//@@ end
