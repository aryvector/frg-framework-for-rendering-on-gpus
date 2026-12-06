//@@ step 16
#version 450
// Paint: the stroke's colour, streaked by the bristles along it, and a little darker at its edges.
layout(location = 0) in vec2 v_brush;
layout(location = 1) in vec4 v_colour;
layout(location = 0) out vec4 colour;

void main()
{
    const float bristles = 0.5 + 0.5 * sin(v_brush.y * 23.0 + 2.0 * sin(v_brush.x * 9.0));
    const float edge = 1.0 - 0.3 * pow(abs(v_brush.y), 6.0);
    colour = vec4(v_colour.rgb * (0.86 + 0.14 * bristles) * edge, 1.0);
}
//@@ end
