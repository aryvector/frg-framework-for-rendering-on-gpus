// fixit 76a - "The clamp for Lesson 76's shader." Run it, read what it reports, and fix Clamp.hpp; leave main.cpp as it
// is.
// The shader draws at max(wanted, firstResident), and a level of detail can ask for any level from firstResident to
// the last. main.cpp hands the colleague's FirstResident the bound levels of a 9-level texture in four states of a
// streamer, the last after Lesson 74's eviction took one level out of the middle, and checks that every level the
// shader can then read is bound. It passes when none of them reads a level without memory.
#include "Clamp.hpp"

#include <cstdio>
#include <string>
#include <vector>

int main()
{
    struct State { const char* name; std::vector<bool> bound; };
    const std::vector<State> states = {
        {"levels 2 to 8 bound", {false, false, true, true, true, true, true, true, true}},
        {"every level bound", {true, true, true, true, true, true, true, true, true}},
        {"only level 8 bound", {false, false, false, false, false, false, false, false, true}},
        {"levels 2 to 8 bound, then level 4 evicted", {false, false, true, true, false, true, true, true, true}},
    };
    uint32_t bad = 0u;
    for (const State& s : states)
    {
        const uint32_t first = colleague::FirstResident(s.bound);
        std::string unbound;
        for (uint32_t k = first; k < s.bound.size(); ++k)
            if (!s.bound[k]) unbound += " " + std::to_string(k);
        std::printf("%s: firstResident %u; levels the shader can read without memory:%s\n", s.name, first,
                    unbound.empty() ? " none" : unbound.c_str());
        bad += unbound.empty() ? 0u : 1u;
    }
    if (bad == 0u) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: in %u of 4 states the shader can read a level with no memory, as black\n", bad);
    return 1;
}
