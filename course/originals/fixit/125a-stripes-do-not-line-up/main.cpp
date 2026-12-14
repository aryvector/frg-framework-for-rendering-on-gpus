// fixit 125a - "The shadow's stripes do not line up." Run it, read what it reports, and fix Shadow.hpp; leave main.cpp
// as it is. main.cpp walks across the shaft in object space, x from -0.4375 to -0.2625, each point a quarter stripe
// from an edge; takes each to world space by the arrow's model matrix, and asks the colleague's BlocksLight about it.
// It passes when every answer is the rasteriser's: a solid stripe where fract(x x 10) >= 0.5, in object space.
#include "Shadow.hpp"

#include <cstdio>

int main()
{
    const colleague::Model model{2.f, 0.3f};
    int wrong = 0;
    for (int k = 0; k < 8; ++k)
    {
        const float objectX = -0.4375f + 0.025f * float(k);
        const float worldX = objectX * model.scale + model.moveX;
        const bool drawn = colleague::Fract(objectX * 10.f) >= 0.5f;
        const bool blocks = colleague::BlocksLight(model, worldX);
        std::printf("object x %.4f, world x %.3f: the stripe is %s; the shadow test says %s\n", objectX, worldX,
                    drawn ? "solid" : "cut", blocks ? "blocked" : "lit");
        wrong += drawn != blocks;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 8 points shadowed unlike the stripe drawn there\n", wrong);
    return 1;
}
