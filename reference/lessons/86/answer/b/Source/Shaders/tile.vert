//@@ step 17
#version 450
// The heat map: one rectangle an instance. Instances 0 to 23 are the buildings' tiles, six a row, each in its
// building's colour; instance 24 is the board behind them.
struct Box
{
    vec4 centre;
    vec4 halfSize;
    vec4 colour;
};
layout(std430, set = 0, binding = 0) readonly buffer Boxes { Box boxes[]; };

const uint kOccluders = 13u;   // the boxes before the first building
const uint kBuildings = 24u;

layout(location = 0) flat out vec3 colour;

void main()
{
    const vec2 corners[6] = vec2[6](vec2(0, 0), vec2(0, 1), vec2(1, 1), vec2(0, 0), vec2(1, 1), vec2(1, 0));
    const uint tile = uint(gl_InstanceIndex);
    vec2 origin = vec2(60.0, 368.0);   // the board, in pixels
    vec2 size = vec2(392.0, 136.0);
    colour = vec3(0.07, 0.08, 0.12);
    if (tile < kBuildings)
    {
        origin = vec2(68.0 + 64.0 * float(tile % 6u), 376.0 + 32.0 * float(tile / 6u));
        size = vec2(56.0, 24.0);
        colour = boxes[kOccluders + tile].colour.rgb;
    }
    const vec2 pixel = origin + corners[gl_VertexIndex] * size;
    gl_Position = vec4(pixel / 256.0 - 1.0, 0.0, 1.0);   // the picture is 512 pixels each way
}
//@@ end
