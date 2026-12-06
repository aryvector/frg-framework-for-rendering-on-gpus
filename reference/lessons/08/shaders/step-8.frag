#version 450

layout(location = 0) out vec4 out_color;

void main()
{
    // which face of the cube: each face is two triangles, drawn one after the other
    int face = gl_PrimitiveID / 2;
    vec3 palette[6] = vec3[](
        vec3(1.0, 0.0, 0.0),    // face 0, the front: red
        vec3(0.0, 1.0, 0.0),    // face 1: green
        vec3(0.0, 0.0, 1.0),    // face 2: blue
        vec3(1.0, 1.0, 0.0),    // face 3: yellow
        vec3(0.0, 1.0, 1.0),    // face 4, the top: cyan
        vec3(1.0, 0.0, 1.0));   // face 5: magenta
    // which triangle of the face: 0 or 1; the second is drawn at 0.6 of the colour
    int second = gl_PrimitiveID % 2;
    float strength = 1.0 - 0.4 * float(second);
    out_color = vec4(palette[face] * strength, 1.0);
}
