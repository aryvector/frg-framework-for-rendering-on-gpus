#version 450
layout(location = 0) in vec3 inPos;
layout(location = 0) out vec3 vColour;
void main()
{
    gl_Position = vec4(inPos.xy, 0.5, 1.0);
    vColour = vec3(inPos.xy * 0.5 + 0.5, 0.5 + 0.5 * sin(12.0 * inPos.x) * cos(12.0 * inPos.y));
}
