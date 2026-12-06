//@@ step 14
#version 450
// A point of the baton: its position (0 to 1, from the top left) to the canvas, its colour on.
layout(location = 0) in vec2 position;
layout(location = 1) in vec4 colour;
layout(location = 0) out vec4 outColour;

void main()
{
    gl_Position = vec4(position * 2.0 - 1.0, 0.0, 1.0);
    outColour   = colour;
}
//@@ end
