//@@ step 9
#version 450
//@@ step 9 until 13
// One vertex of a box: the cube's vertex, scaled by the box's half sizes and moved to its centre.
//@@ step 13
// One vertex of a box: the cube's vertex, scaled by the box's half sizes and moved to its centre. With mode 1 only the
// buildings the test kept are drawn, with mode 2 only the ones it culled: the others are put outside the clip volume.
//@@ step 9
layout(location = 0) in vec3 position;   // the cube's: -1 to 1 each way
layout(location = 1) in vec3 normal;

struct Box
{
    vec4 centre;
    vec4 halfSize;
    vec4 colour;   // a is 1 for a building, 0 for the wall and the ground
};
layout(std430, set = 0, binding = 0) readonly buffer Boxes { Box boxes[]; };
//@@ step 13
layout(std430, set = 0, binding = 1) readonly buffer Verdicts { uint kept[]; };   // by building: 1 for kept
//@@ step 9

layout(push_constant) uniform Draw
{
    mat4 viewProjection;
    uint mode;
} draw;
//@@ step 13

const uint kOccluders = 13u;   // the boxes before the first building
//@@ step 9

layout(location = 0) out vec3 world;
layout(location = 1) flat out vec3 faceNormal;
layout(location = 2) flat out vec4 colour;

void main()
{
    const Box box = boxes[gl_InstanceIndex];
    world = box.centre.xyz + position * box.halfSize.xyz;
    faceNormal = normal;
    colour = box.colour;
    gl_Position = draw.viewProjection * vec4(world, 1.0);
//@@ step 13
    if (draw.mode != 0u)
    {
        const bool isKept = kept[gl_InstanceIndex - kOccluders] != 0u;
        if (isKept != (draw.mode == 1u))
            gl_Position = vec4(0.0, 0.0, 2.0, 1.0);   // beyond the far plane: every triangle of the box is clipped away
    }
//@@ step 9
}
//@@ end
