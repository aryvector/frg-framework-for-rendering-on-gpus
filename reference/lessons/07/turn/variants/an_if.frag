#version 450

layout(location = 0) in vec2 v_uv;        // smooth, the default, as in Step 2
layout(location = 0) out vec4 out_color;

void main()
{
    vec2 g = v_uv * 8.0;                                 // in squares: a line where g is whole
    vec2 inSquares = min(fract(g), 1.0 - fract(g));      // to the nearest line, in squares
    vec2 inPixels = inSquares / fwidth(g);               // in pixels: one pixel is fwidth(g) squares
    vec2 lines = 1.0 - smoothstep(0.0, 1.0, inPixels);   // 1 on a line, 0 a pixel away
    float line = max(lines.x, lines.y);                  // on either line
    vec3 floorColor = vec3(0.15, 0.2, 0.5);              // Step 2's dark
    vec3 lineColor = vec3(1.0, 0.85, 0.3);               // Step 2's bright
    if (line > 0.5) out_color = vec4(lineColor, 1.0); else out_color = vec4(floorColor, 1.0);
}
