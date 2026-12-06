#version 450

// The three corners, in clip space: a pixel p of the 256 by 256 picture is at p / 128 - 1 on each axis,
// so the picture's left and top edges are -1 and its right and bottom edges +1 (Step 2: y is -1 at the top).
vec2 positions[3] = vec2[](
    vec2( 0.0,  -0.75),   // pixel (128, 32), near the top
    vec2( 0.75,  0.75),   // pixel (224, 224), bottom right
    vec2(-0.75,  0.25)    // pixel (32, 160), on the left
);
vec3 colors[3] = vec3[](vec3(1.0, 0.0, 0.0), vec3(0.0, 1.0, 0.0), vec3(0.0, 0.0, 1.0));

layout(location = 0) flat out vec3 v_color;   // one colour for each corner, blended on the way

void main()
{
    gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);   // w = 1: the division by w changes nothing
    v_color = colors[gl_VertexIndex];
}
