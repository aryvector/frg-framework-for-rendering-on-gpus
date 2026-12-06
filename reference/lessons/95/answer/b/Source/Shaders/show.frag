//@@ step 16
#version 460

//@@ step 16 until 19
// The second pass: every pixel's colour from its id. The toy gives the colour, the triangle its tone.
//@@ step 19 until 20
// The second pass: every pixel's colour from its id, and what was picked shown: the picked triangle in white, its
// toy tinted.
//@@ step 20
// The second pass: every pixel's colour from its id, and what was picked shown three ways: the picked triangle in
// white, its toy tinted and rimmed with gold, and the picked number itself in a row of tiles.
//@@ step 16
layout(set = 0, binding = 0) uniform usampler2D ids;
//@@ step 19
layout(push_constant) uniform Pick { uint picked; } pick;   // the id read back at the picked pixel; 0: nothing
//@@ step 16

layout(location = 0) out vec4 colour;

const vec3 kWall = vec3(0.075, 0.085, 0.130);   // where no toy is
//@@ step 20
const vec3 kGold = vec3(1.000, 0.820, 0.200);
const vec3 kDark = vec3(0.160, 0.170, 0.220);   // a tile that is off
//@@ step 19

const uint kNoToy = 0xffffffffu;

// The toy an id belongs to: its upper 16 bits, once the 1 is taken off. 0 is no toy.
uint ToyOf(uint id)
{
    return id == 0u ? kNoToy : (id - 1u) >> 16;
}
//@@ step 16

// A colour for each toy.
vec3 ToyColour(uint toy)
{
    return 0.55 + 0.45 * cos(6.2831853 * (float(toy) / 12.0 + vec3(0.0, 0.33, 0.67)));
}

// A tone for each triangle, from 0.55 to 1, so that the triangles can be told apart.
float Tone(uint triangle)
{
    const uint h = (triangle + 1u) * 2654435761u;
    return 0.55 + 0.45 * float((h >> 16) & 255u) / 255.0;
}

void main()
{
    const ivec2 pixel = ivec2(gl_FragCoord.xy);
//@@ step 20
    const ivec2 size  = textureSize(ids, 0);
//@@ step 16
    const uint  id    = texelFetch(ids, pixel, 0).r;
//@@ step 19
    const uint  mine   = ToyOf(id);
    const uint  theirs = ToyOf(pick.picked);
//@@ step 16

    vec3 shaded = kWall;
    if (id != 0u)
    {
//@@ step 16 until 19
        shaded = ToyColour((id - 1u) >> 16) * Tone((id - 1u) & 0xffffu);
//@@ step 19
        shaded = ToyColour(mine) * Tone((id - 1u) & 0xffffu);
        if (mine == theirs)
            shaded = mix(shaded, vec3(1.0), 0.45);
        if (id == pick.picked)
            shaded = vec3(1.0);
//@@ step 16
    }
//@@ step 20

    // A rim of gold where the picked toy ends: three pixels away, each way.
    if (theirs != kNoToy)
    {
        const ivec2 kAround[4] = ivec2[4](ivec2(3, 0), ivec2(-3, 0), ivec2(0, 3), ivec2(0, -3));
        for (int k = 0; k < 4; ++k)
        {
            const ivec2 there = clamp(pixel + kAround[k], ivec2(0), size - 1);
            if ((ToyOf(texelFetch(ids, there, 0).r) == theirs) != (mine == theirs))
                shaded = kGold;
        }
    }

    // The tiles, 14 pixels square, 18 apart, in the row y 484 to 497: one that says something was picked, four for
    // the toy's number and eight for the triangle's, the highest bit first.
    const ivec2 inRow = pixel - ivec2(16, 484);
    if (inRow.y >= 0 && inRow.y < 14 && inRow.x >= 0 && inRow.x < 15 * 18 && inRow.x % 18 < 14)
    {
        const int  tile   = inRow.x / 18;
        const uint packed = pick.picked - 1u;
        const bool some   = pick.picked != 0u;
        if (tile == 0)
            shaded = some ? kGold : kDark;
        else if (tile >= 2 && tile < 6)
            shaded = some && ((packed >> 16) >> uint(5 - tile) & 1u) == 1u ? kGold : kDark;
        else if (tile >= 7)
            shaded = some && ((packed & 0xffffu) >> uint(14 - tile) & 1u) == 1u ? kGold : kDark;
    }
//@@ step 16
    colour = vec4(shaded, 1.0);
}
//@@ end
