#version 450
// A colleague's terrain shader picks its own mip level: the terrain's coordinate is warped by the camera, so they work
// out the level from the coordinate's derivatives and sample with textureLod. "The derivatives say how fast the
// texture moves; the gentler of the two is the one that matters, or the ground goes blurry." Players report that the
// ground sparkles in the distance.
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 out_color;
layout(set = 0, binding = 0) uniform sampler2D u_tex;

// The floor of Lesson 28, as a function: the floor's own coordinate at this pixel, with the texture repeated a quarter
// of a copy per unit of distance. Above the horizon, and in the last rows below it, the distance is held at 50 (the sky
// is drawn over the part above): every pixel has a coordinate, so every quad has derivatives.
vec2 FloorUv()
{
    vec2 p = v_uv * 2.0 - 1.0;                     // -1 to 1 across, and down from the top
    float below = p.y + 0.1;                       // how far below the horizon, a little above the middle
    float depth = 1.0 / max(below, 0.02);          // how far away the floor is at this pixel
    return vec2(p.x * depth, depth) * 0.25;
}

void main()
{
    vec2 uv = FloorUv();
    vec2 texels = uv * vec2(textureSize(u_tex, 0));
    float rho = max(length(dFdx(texels)), length(dFdy(texels)));   // the faster of the two: no texel skipped
    vec4 ground = textureLod(u_tex, uv, log2(rho));
    bool isGround = v_uv.y * 2.0 - 1.0 + 0.1 > 0.0;
    out_color = isGround ? ground : vec4(0.35, 0.55, 0.85, 1.0);
}
