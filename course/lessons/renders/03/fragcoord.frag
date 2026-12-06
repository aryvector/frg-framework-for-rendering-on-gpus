#version 450

layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;

void main()
{
    vec2 uv = clamp(gl_FragCoord.xy / 256.0, 0.0, 1.0);   // the pixel's place on the screen, not on the plane
    out_color = vec4(uv, 0.0, 1.0);
}
