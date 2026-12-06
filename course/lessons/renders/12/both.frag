#version 450
layout(location = 0) out vec4 out_color;
float Work(float x, float k)
{
    for (int i = 0; i < 200; ++i) x = fract(sin(x * k + float(i)) * 43758.5453);
    return x;
}
void main()
{
    // no branch: both computed for every pixel, one chosen by arithmetic
    float a = Work(gl_FragCoord.x * 0.001, 1.3);
    float b = Work(gl_FragCoord.y * 0.001, 1.7);
    float pick = float(((int(gl_FragCoord.x) + int(gl_FragCoord.y)) & 1) == 0);
    float v = mix(b, a, pick);
    out_color = vec4(v, v, v, 1.0);
}
