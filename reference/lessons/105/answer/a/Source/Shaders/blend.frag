//@@ step 11
#version 450

layout(push_constant) uniform PaneBlock
{
    vec2  centre;
    vec2  radius;
    vec4  colour;
    float depth;
    uint  first;
} pane;

layout(location = 0) out vec4 outColour;

// The pane's colour and alpha: the blend mixes it over what is there.
void main()
{
    outColour = pane.colour;
}
//@@ end
