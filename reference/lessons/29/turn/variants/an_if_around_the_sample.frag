#version 450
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
    bool isFloor = v_uv.y * 2.0 - 1.0 + 0.1 > 0.0;     // below the horizon
    if (isFloor)
    {
    vec2 uv = FloorUv();
    vec2 texels = uv * vec2(textureSize(u_tex, 0));    // the position in texels of level 0
    vec2 dx = dFdx(texels);                            // how far it moves to the next pixel across
    vec2 dy = dFdy(texels);                            // and to the next pixel down
    float rho = max(length(dx), length(dy));           // texels per pixel, the larger of the two
    float lambda = log2(rho);                          // the level of detail: 0 at one texel a pixel
    vec4 floorColour = textureLod(u_tex, uv, lambda);
        out_color = floorColour;
    }
    else
    {
        out_color = vec4(0.35, 0.55, 0.85, 1.0);
    }
}
