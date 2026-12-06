//@@ step 17
#version 450
// A tile of the heat map: one colour.
layout(location = 0) flat in vec3 colour;
layout(location = 0) out vec4 outColour;

void main()
{
    outColour = vec4(colour, 1.0);
}
//@@ end
