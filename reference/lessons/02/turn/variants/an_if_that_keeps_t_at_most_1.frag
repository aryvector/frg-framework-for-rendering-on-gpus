#version 450

layout(location = 0) out vec4 out_color;

void main()
{
    float t = gl_FragCoord.x / 256.0;                  // how far across: 0 at the left edge, nearly 1 at the right
    if (t > 1.0) t = 1.0;
    vec3 orange = vec3(255.0, 128.0, 0.0) / 255.0;     // the bytes, in the 0 to 1 the picture stores (Step 10)
    out_color = vec4(orange * t, 1.0);                 // the orange, scaled by how far across; alpha stays 1
}
