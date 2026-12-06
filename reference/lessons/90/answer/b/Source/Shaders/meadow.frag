//@@ step 16
#version 460

// Every pixel gets the colour its triangle's three vertices blend to.
layout(location = 0) in vec3 vColour;
layout(location = 0) out vec4 colour;

void main()
{
    colour = vec4(vColour, 1.0);
}
//@@ end
