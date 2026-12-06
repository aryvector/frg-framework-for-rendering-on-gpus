// fixit 90a - "The wrong meshlets drawn." Run it, read what it reports, and fix Compaction.hpp; leave main.cpp as it is.
// main.cpp culls sixteen meshlets three ways, compacts the survivors with the colleague's Compact, and draws as the
// mesh workgroups would: workgroup k, for k below the count, draws payload.meshlets[k]. It passes when every frame draws
// exactly its visible meshlets.
#include "Compaction.hpp"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

int main()
{
    const std::vector<std::vector<bool>> frames = {
        {false, false, false, false, false, true, true, false, false, true, true, false, false, false, false, false},
        {true, true, false, false, true, true, false, false, false, false, false, false, false, false, false, false},
        {false, false, false, true, false, false, false, false, false, false, false, false, true, false, false, true}};
    uint32_t wrong = 0u;
    for (size_t f = 0; f < frames.size(); ++f)
    {
        const colleague::Payload p = colleague::Compact(frames[f]);
        std::vector<uint32_t> drawn, visible;
        for (uint32_t k = 0; k < p.count && k < 16u; ++k) drawn.push_back(p.meshlets[k]);
        for (uint32_t i = 0; i < 16u; ++i)
            if (frames[f][i]) visible.push_back(i);
        std::vector<uint32_t> sorted = drawn;
        std::sort(sorted.begin(), sorted.end());
        const bool right = sorted == visible;
        std::string a, b;
        for (const uint32_t m : visible) a += " " + std::to_string(m);
        for (const uint32_t m : drawn) b += " " + std::to_string(m);
        std::printf("frame %zu: visible%s; launched %u; drawn%s%s\n", f, a.c_str(), p.count, b.c_str(), right ? "" : "  (wrong)");
        wrong += right ? 0u : 1u;
    }
    if (wrong == 0u) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %u of %zu frames drew the wrong meshlets\n", wrong, frames.size());
    return 1;
}
