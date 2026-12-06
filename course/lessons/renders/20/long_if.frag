#version 450
// Lesson 12's coherent.frag, copied: an if whose two sides are each a loop of 200 steps.
layout(location = 0) out vec4 out_color;
float Work(float x, float k)
{
    for (int i = 0; i < 200; ++i) x = fract(sin(x * k + float(i)) * 43758.5453);
    return x;
}
void main()
{
    float v;
    if (gl_FragCoord.x < 512.0) v = Work(gl_FragCoord.x * 0.001, 1.3);
    else       v = Work(gl_FragCoord.y * 0.001, 1.7);
    out_color = vec4(v, v, v, 1.0);
}
