// fixit 133a - "The large occlusion is never chosen." Run it, read what it reports, and fix Choose.hpp; leave main.cpp
// as it is. main.cpp asks the colleague's Choose for Lesson 133's example and two more, and passes when each choice is
// the one with the most total quality that fits, and of equal quality the cheapest, as Lesson 133's ChooseEffects
// keeps it; main.cpp finds that by trying every combination itself.
#include "Choose.hpp"

#include <cstdio>

int main()
{
    using colleague::Option;
    const std::vector<std::vector<std::vector<Option>>> frames = {
        {{{0, 0}, {2, 3}, {8, 9}}, {{0, 0}, {2, 1}}},                       // Lesson 133's: occlusion, shadows
        {{{0, 0}, {1, 1}, {4, 3}}, {{0, 0}, {3, 2}}, {{0, 0}, {2, 2}}},     // three effects
        {{{0, 0}, {5, 5}}, {{0, 0}, {5, 4}}}};
    const double budgets[3] = {10.0, 7.0, 5.0};
    int wrong = 0;
    for (size_t f = 0; f < frames.size(); ++f)
    {
        const auto& effects = frames[f];
        const std::vector<uint32_t> chosen = colleague::Choose(effects, budgets[f]);
        double quality = 0.0, ms = 0.0;
        for (size_t e = 0; e < effects.size(); ++e) { quality += effects[e][chosen[e]].quality; ms += effects[e][chosen[e]].ms; }
        // The best, by trying every combination: the first index turns fastest. Of equal quality, the fewest milliseconds.
        std::vector<uint32_t> at(effects.size(), 0u);
        double best = -1.0, bestMs = 0.0;
        for (;;)
        {
            double q = 0.0, m = 0.0;
            for (size_t e = 0; e < effects.size(); ++e) { q += effects[e][at[e]].quality; m += effects[e][at[e]].ms; }
            if (m <= budgets[f] && (q > best || (q == best && m < bestMs))) { best = q; bestMs = m; }
            size_t k = 0;
            while (k < at.size() && ++at[k] == effects[k].size()) at[k++] = 0u;
            if (k == at.size()) break;
        }
        std::printf("frame %zu, %.0f ms: quality %.0f in %.0f ms; the most that fits is %.0f, in %.0f ms\n", f + 1, budgets[f], quality,
                    ms, best, bestMs);
        if (ms > budgets[f] || quality < best || (quality == best && ms > bestMs)) ++wrong;
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of the choices %s not the best that fits\n", wrong, wrong == 1 ? "is" : "are");
    return 1;
}
