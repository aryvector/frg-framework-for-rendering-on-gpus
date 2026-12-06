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
