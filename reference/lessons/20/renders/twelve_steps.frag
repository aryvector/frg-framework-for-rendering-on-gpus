#version 450
// Lesson 20, Step 4: an if whose two sides are 12 fract(sin(...)) steps each, written out, with no loop.
layout(location = 0) out vec4 out_color;
void main()
{
    float v = gl_FragCoord.x * 0.001, w = gl_FragCoord.y * 0.001;
    if (gl_FragCoord.x < 512.0) {
        v = fract(sin(v * 1.3 + 0.0) * 43758.5453);
        v = fract(sin(v * 1.3 + 1.0) * 43758.5453);
        v = fract(sin(v * 1.3 + 2.0) * 43758.5453);
        v = fract(sin(v * 1.3 + 3.0) * 43758.5453);
        v = fract(sin(v * 1.3 + 4.0) * 43758.5453);
        v = fract(sin(v * 1.3 + 5.0) * 43758.5453);
        v = fract(sin(v * 1.3 + 6.0) * 43758.5453);
        v = fract(sin(v * 1.3 + 7.0) * 43758.5453);
        v = fract(sin(v * 1.3 + 8.0) * 43758.5453);
        v = fract(sin(v * 1.3 + 9.0) * 43758.5453);
        v = fract(sin(v * 1.3 + 10.0) * 43758.5453);
        v = fract(sin(v * 1.3 + 11.0) * 43758.5453);
    } else {
        w = fract(sin(w * 1.7 + 0.0) * 43758.5453);
        w = fract(sin(w * 1.7 + 1.0) * 43758.5453);
        w = fract(sin(w * 1.7 + 2.0) * 43758.5453);
        w = fract(sin(w * 1.7 + 3.0) * 43758.5453);
        w = fract(sin(w * 1.7 + 4.0) * 43758.5453);
        w = fract(sin(w * 1.7 + 5.0) * 43758.5453);
        w = fract(sin(w * 1.7 + 6.0) * 43758.5453);
        w = fract(sin(w * 1.7 + 7.0) * 43758.5453);
        w = fract(sin(w * 1.7 + 8.0) * 43758.5453);
        w = fract(sin(w * 1.7 + 9.0) * 43758.5453);
        w = fract(sin(w * 1.7 + 10.0) * 43758.5453);
        w = fract(sin(w * 1.7 + 11.0) * 43758.5453);
        v = w;
    }
    out_color = vec4(v, v, v, 1.0);
}
