//@@ step 8
#version 450

layout(location = 0) out vec4 outColour;

const vec3 kCream = vec3(0.93, 0.89, 0.80);
const vec3 kSlate = vec3(0.18, 0.20, 0.25);

// A checker of squares 32 pixels a side, cream where the square's column and row add up to an even number.
void main()
{
    const ivec2 square = ivec2(gl_FragCoord.xy) / 32;
    outColour = vec4((((square.x + square.y) & 1) == 0) ? kCream : kSlate, 1.0);
}
//@@ end
