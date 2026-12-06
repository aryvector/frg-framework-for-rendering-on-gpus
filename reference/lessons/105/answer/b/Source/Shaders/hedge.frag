//@@ step 13
#version 450

layout(set = 0, binding = 0) uniform sampler2D grass;
//@@ step 15

layout(push_constant) uniform Side
{
    layout(offset = 64) uint cutout;   // 1: the left hedge, a cut-out; 0: the right hedge, alpha to coverage
} side;
//@@ step 13

layout(location = 0) in vec2 inUv;
layout(location = 0) out vec4 outColour;

void main()
{
    // The level is the GPU's choice, from how fast the coordinate moves across the pixels.
    const vec4 texel = texture(grass, inUv);
//@@ step 13 until 15
    if (texel.a < 0.5)
//@@ step 15
    if (side.cutout != 0u && texel.a < 0.5)
//@@ step 13
        discard;
//@@ step 13 until 15
    outColour = texel;
//@@ step 15
    // The alpha goes out with the colour: with alpha to coverage on, it says how many samples the fragment keeps.
    outColour = texel;
//@@ step 13
}
//@@ end
