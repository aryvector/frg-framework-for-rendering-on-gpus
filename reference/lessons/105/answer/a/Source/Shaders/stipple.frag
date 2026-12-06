//@@ step 9
#version 450

layout(push_constant) uniform PaneBlock
{
    vec2  centre;
    vec2  radius;
    vec4  colour;   // rgb, and alpha
    float depth;
    uint  first;    // the sample the mask starts from
} pane;

layout(location = 0) out vec4 outColour;

// The 2 x 2 dither: a threshold for each pixel of a 2 x 2 block, (B + 0.5) / 4 with B = 0 2 / 3 1.
// In the order (0, 0), (1, 0), (0, 1), (1, 1) of the pixel's x and y, each taken mod 2.
const float kThreshold[4] = float[4](0.125, 0.625, 0.875, 0.375);

void main()
{
    const ivec2 inBlock = ivec2(gl_FragCoord.xy) & 1;
    const int   kept    = int(floor(pane.colour.a * 4.0 + kThreshold[inBlock.x + 2 * inBlock.y]));   // 0 to 4
    const int   bits    = (1 << kept) - 1;   // the lowest `kept` bits
//@@ step 9 until 10
    gl_SampleMask[0] = bits;
//@@ step 10
    const int   first   = int(pane.first);
    // Turned round inside the four bits, so that it starts at sample `first`.
    gl_SampleMask[0] = ((bits << first) | (bits >> (4 - first))) & 15;
//@@ step 9
    outColour = vec4(pane.colour.rgb, 1.0);
}
//@@ end
