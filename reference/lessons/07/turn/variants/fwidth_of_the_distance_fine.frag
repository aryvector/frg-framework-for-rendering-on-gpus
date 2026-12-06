#version 450
#extension GL_KHR_shader_subgroup_quad : require
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
vec2 q(vec2 x, uint i) { return subgroupQuadBroadcast(x, i); }
bool right() { return (int(gl_FragCoord.x) & 1) == 1; }
bool bottom() { return (int(gl_FragCoord.y) & 1) == 1; }
vec2 fw(vec2 x) {
    vec2 q0 = q(x, 0u), q1 = q(x, 1u), q2 = q(x, 2u), q3 = q(x, 3u);
    vec2 dx, dy;
    dx = bottom() ? q3 - q2 : q1 - q0; dy = right() ? q3 - q1 : q2 - q0;
    return abs(dx) + abs(dy);
}
void main()
{
    vec2 g = v_uv * 8.0;                                 // in squares: a line where g is whole
    vec2 inSquares = min(fract(g), 1.0 - fract(g));      // to the nearest line, in squares
    vec2 inPixels = inSquares / fw(inSquares);               // in pixels: one pixel is fw(inSquares) squares
    vec2 lines = 1.0 - smoothstep(0.0, 1.0, inPixels);   // 1 on a line, 0 a pixel away
    float line = max(lines.x, lines.y);                  // on either line
    vec3 floorColor = vec3(0.15, 0.2, 0.5);              // Step 2's dark
    vec3 lineColor = vec3(1.0, 0.85, 0.3);               // Step 2's bright
    out_color = vec4(mix(floorColor, lineColor, line), 1.0);
}
