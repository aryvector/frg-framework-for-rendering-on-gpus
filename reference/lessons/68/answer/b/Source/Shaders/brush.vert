//@@ step 16
#version 450
// A ribbon's vertex, as the compute shader wrote it: the position is already in clip space.
layout(location = 0) in vec2 position;
layout(location = 1) in vec2 brush;
layout(location = 2) in vec4 colour;
layout(location = 0) out vec2 v_brush;
layout(location = 1) out vec4 v_colour;

void main()
{
    v_brush = brush;
    v_colour = colour;
    gl_Position = vec4(position, 0.0, 1.0);
}
//@@ end
