#version 450
// A floor to the horizon, worked out per pixel in one draw that covers the whole picture (a full-screen pass): the
// lower part of the picture is near and the texture magnified, the part near the horizon is far and the texture
// minified, many texels to a pixel.
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;
void main()
{
    vec2 p = v_uv * 2.0 - 1.0;                     // -1 to 1 across, and down from the top
    float below = p.y + 0.1;                       // how far below the horizon, a little above the middle
    float depth = 1.0 / max(below, 0.02);          // how far away the floor is at this pixel
    vec2 uv = vec2(p.x * depth, depth) * 0.25;     // the floor's own coordinates: a quarter of a copy per unit
    vec4 floorColour = texture(u_tex, uv);
    out_color = below > 0.0 ? floorColour : vec4(0.35, 0.55, 0.85, 1.0);
}
