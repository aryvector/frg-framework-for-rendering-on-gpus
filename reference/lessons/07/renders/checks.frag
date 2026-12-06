// checks.frag
#version 450

layout(location = 0) in vec2 v_uv;      // smooth, the default
layout(location = 0) out vec4 out_color;

void main()
{
    vec2 cell = floor(v_uv * 8.0);              // 8 by 8 squares across the plane
    float light = mod(cell.x + cell.y, 2.0);    // 0 or 1, alternating
    vec3 dark = vec3(0.15, 0.2, 0.5);
    vec3 bright = vec3(1.0, 0.85, 0.3);
    out_color = vec4(mix(dark, bright, light), 1.0);
}
