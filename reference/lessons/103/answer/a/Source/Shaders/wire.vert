//@@ step 12
#version 450
// A point of a wire's strip, in cells, onto the grid's 512 x 512 pixels.

layout(location = 0) in vec2 point;

void main()
{
    gl_Position = vec4(point / 64.0 * 2.0 - 1.0, 0.0, 1.0);
}
//@@ end
