// A colleague's choice of effect settings for a frame budget, as Lesson 133 makes it: one option an effect, the most
// total quality whose total milliseconds fit. Each option here is already a cost and a quality; option 0 of each effect
// is off. Within 10 ms, with occlusion small (2 ms, 3) or large (8 ms, 9) and shadows (2 ms, 1), it picks quality 4
// where 10 fits (Lesson 133, Step 4).
#pragma once

#include <cstdint>
#include <vector>

namespace colleague
{

struct Option
{
    double ms = 0.0;
    double quality = 0.0;
};

// One option index an effect.
inline std::vector<uint32_t> Choose(const std::vector<std::vector<Option>>& effects, double budgetMs)
{
    // Every combination, the first index turning fastest; the most total quality that fits, and of equal quality the
    // cheaper, as ChooseEffects keeps it.
    std::vector<uint32_t> at(effects.size(), 0u), chosen(effects.size(), 0u);
    double best = -1.0, bestMs = 0.0;
    for (;;)
    {
        double quality = 0.0, ms = 0.0;
        for (size_t e = 0; e < effects.size(); ++e)
        {
            quality += effects[e][at[e]].quality;
            ms += effects[e][at[e]].ms;
        }
        if (ms <= budgetMs && (quality > best || (quality == best && ms < bestMs)))
        {
            best = quality;
            bestMs = ms;
            chosen = at;
        }
        size_t k = 0;
        while (k < at.size() && ++at[k] == effects[k].size()) at[k++] = 0u;
        if (k == at.size()) break;
    }
    return chosen;
}

} // namespace colleague
