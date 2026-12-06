#version 450
layout(location = 0) out vec4 out_color;
void main()
{
    // the triangle's number within the draw, as a grey: 0 is 64, 1 is 128, 2 is 191, 3 is 255
    out_color = vec4(vec3(float(gl_PrimitiveID + 1) / 4.0), 1.0);
}
