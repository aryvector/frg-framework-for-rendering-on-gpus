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
    std::vector<uint32_t> chosen(effects.size(), 0u);
    double spent = 0.0;
    // Each effect in turn takes its option with the most quality a millisecond that still fits.
    for (size_t e = 0; e < effects.size(); ++e)
    {
        double bestRatio = 0.0;
        for (uint32_t o = 1; o < effects[e].size(); ++o)
        {
            const Option& option = effects[e][o];
            const double ratio = option.quality / option.ms;
            if (spent + option.ms <= budgetMs && ratio > bestRatio)
            {
                bestRatio = ratio;
                chosen[e] = o;
            }
        }
        spent += effects[e][chosen[e]].ms;
    }
    return chosen;
}

} // namespace colleague
