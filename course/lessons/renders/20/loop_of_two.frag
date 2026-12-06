#version 450
// Lesson 20, Step 4: coherent.frag (Lesson 12) with a loop of 2 steps in place of 200.
layout(location = 0) out vec4 out_color;
float Work(float x, float k) { for (int i = 0; i < 2; ++i) x = fract(sin(x * k + float(i)) * 43758.5453); return x; }
void main()
{
    float v;
    if (gl_FragCoord.x < 512.0) v = Work(gl_FragCoord.x * 0.001, 1.3);
    else v = Work(gl_FragCoord.y * 0.001, 1.7);
    out_color = vec4(v, v, v, 1.0);
}
