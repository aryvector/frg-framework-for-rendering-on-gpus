//@@ step 9
#version 450
// Lesson 83: the colour from the draw's number, with masks: blue, magenta, cyan, white for draws 0 to 3.
layout(location = 0) flat in uint vId;
layout(location = 0) out vec4 colour;
void main()
{
    colour = vec4(float(vId & 1u), float((vId >> 1u) & 1u), 1.0, 1.0);
}
