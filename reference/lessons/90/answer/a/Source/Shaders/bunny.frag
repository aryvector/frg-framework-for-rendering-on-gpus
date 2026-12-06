//@@ step 9
#version 460
#extension GL_EXT_mesh_shader : require

// Every pixel of a triangle gets the colour the mesh shader gave that triangle.
layout(location = 0) perprimitiveEXT in vec3 pColour;
layout(location = 0) out vec4 colour;

void main()
{
    colour = vec4(pColour, 1.0);
}
//@@ end
