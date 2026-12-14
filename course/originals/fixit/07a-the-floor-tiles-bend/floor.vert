#version 450
// floor.vert - a colleague's vertex shader: shadertool's plane drawn as a floor running away from you.

layout(location = 0) in vec3 in_pos;     // the plane: x and z from -1 to 1
layout(location = 1) in vec3 in_normal;  // unused
layout(location = 2) in vec2 in_uv;

layout(location = 0) noperspective out vec2 v_uv;

void main()
{
    // z = 1 is 1 unit away from you, z = -1 is 4 units away
    float distance = 2.5 - 1.5 * in_pos.z;
    gl_Position = vec4(0.9 * in_pos.x, 0.9, 0.0, distance);   // w = distance: the GPU divides by it
    v_uv = in_uv;
}
