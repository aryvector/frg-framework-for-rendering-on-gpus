// road.vert
#version 450

layout(location = 0) in vec3 in_pos;     // the plane: x and z from -1 to 1
layout(location = 1) in vec3 in_normal;  // unused (see below)
layout(location = 2) in vec2 in_uv;

layout(location = 0) out vec2 v_uv;

void main()
{
    // z = 1 is 1 unit away from you, z = -1 is 4 units away
    float distance = 2.5 - 1.5 * in_pos.z;
    // where the point would be on the screen if it were 1 unit away
    vec2 onScreen = vec2(0.9 * in_pos.x, 0.9);
    // w = distance: the GPU divides by it
    gl_Position = vec4(onScreen, distance - 1.0, distance);
    v_uv = in_uv;
}
