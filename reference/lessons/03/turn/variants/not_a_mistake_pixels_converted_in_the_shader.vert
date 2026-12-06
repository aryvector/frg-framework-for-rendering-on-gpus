#version 450

// The three corners, in clip space: a pixel p of the 256 by 256 picture is at p / 128 - 1 on each axis,
// so the picture's left and top edges are -1 and its right and bottom edges +1 (Step 2: y is -1 at the top).
vec2 positions[3] = vec2[](
    vec2(128.0,  32.0),
    vec2(224.0, 224.0),
    vec2( 32.0, 160.0)
);
vec3 colors[3] = vec3[](vec3(1.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0), vec3(0.0, 0.0, 1.0));

layout(location = 0) out vec3 v_color;   // one colour for each corner, blended on the way

void main()
{
    gl_Position = vec4(positions[gl_VertexIndex] / 128.0 - 1.0, 0.0, 1.0);   // w = 1: the division by w changes nothing
    v_color = colors[gl_VertexIndex];
}
