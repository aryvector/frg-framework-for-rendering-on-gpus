kind: debug
title: The large occlusion is never chosen
whose: a colleague's choice

A colleague's `Choose.hpp` picks one option an effect for a frame budget, as Lesson 133's `ChooseEffects` does: the
most total quality that fits. Each option is a cost and a quality, option 0 of each effect off. Within 10 ms, with
occlusion small (2 ms, quality 3) or large (8 ms, 9) and shadows (2 ms, 1), it picks quality 4. `main.cpp` asks `Choose`
for three frames and passes when each choice is the best that fits, and of equal quality the cheapest, which it finds by
trying every combination itself.
It needs no engine. Fix `Choose.hpp`; leave `main.cpp` as it is.

@output
Frame 1 gets quality 4 in 4 ms, where 10 fits in 10 ms; the other two frames come out right.

@hint1
Lesson 133, Step 4: which option does the best quality a millisecond pick for the occlusion, and what does that leave?

@hint2
The colleague takes, effect by effect, the option with the most quality a millisecond: small occlusion, 1.5 a ms,
beats large, 1.125. That leaves the large occlusion out for good, though large occlusion and shadows fit exactly. Try
every combination, as `ChooseEffects` does, and keep the one with the most quality within the budget; of equal quality,
the cheaper, as `ChooseEffects` keeps it.

@answer
```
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
```

Frame 1 now gets large occlusion and shadows, quality 10 in 10 ms. Frame 2 gets quality 5 in 6 ms: kept without the
cheaper of equals, it would be the 7 ms combination the loop meets first (arithmetic: frame 2's combinations of quality 5 cost 7 ms once
and 6 ms twice, and the counter meets the 7 ms one first), and `main.cpp` says so.
