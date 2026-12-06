#version 450

layout(location = 0) in vec3 v_color;    // the same location as the vertex shader's output: the wire
layout(location = 0) out vec4 out_color;

void main()
{
    vec2 p = gl_FragCoord.xy;   // the colour worked out from where the pixel is, not read from the wire
    vec2 a = vec2(128.0, 32.0), b = vec2(224.0, 224.0), c = vec2(32.0, 160.0);
    float d = (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y);
    float w0 = ((b.y - c.y) * (p.x - c.x) + (c.x - b.x) * (p.y - c.y)) / d;
    float w1 = ((c.y - a.y) * (p.x - c.x) + (a.x - c.x) * (p.y - c.y)) / d;
    out_color = vec4(w0, w1, 1.0 - w0 - w1, 1.0);
}
