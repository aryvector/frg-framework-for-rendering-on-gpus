//@@ step 17
#version 450

// A round point: the corners of its square left out.
layout(location = 0) in vec3 colour;
layout(location = 0) out vec4 target;

void main()
{
    if (length(gl_PointCoord - vec2(0.5)) > 0.5) discard;
    target = vec4(colour, 1.0);
}
//@@ end
