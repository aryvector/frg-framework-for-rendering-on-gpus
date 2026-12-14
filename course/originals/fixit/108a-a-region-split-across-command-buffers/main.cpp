// fixit 108a - "A region split across command buffers." Run it, read what it reports, and fix Labels.hpp; leave main.cpp
// as it is. main.cpp submits three command buffers to one queue, as Lesson 108's figure does: the first opens "frame"
// and "shadows", the second ends "shadows" and opens "lighting", the third ends both. Then a fourth that ends a region
// when none is open. The specification: "When viewed from the linear series of submissions to a single queue, the calls
// to vkCmdBeginDebugUtilsLabelEXT and vkCmdEndDebugUtilsLabelEXT must be matched and balanced".
#include "Labels.hpp"

#include <cstdio>

int main()
{
    using colleague::Event;
    colleague::LabelCheck check;
    struct Step { std::vector<Event> events; int wrong; const char* where; };
    const Step steps[] = {
        {{{true, "frame"}, {true, "shadows"}}, 0, "frame > shadows"},
        {{{false, ""}, {true, "lighting"}}, 0, "frame > lighting"},
        {{{false, ""}, {false, ""}}, 0, ""},
        {{{false, ""}}, 1, ""},
    };
    int bad = 0;
    for (int k = 0; k < 4; ++k)
    {
        const int wrong = check.Submit(steps[k].events);
        const bool right = wrong == steps[k].wrong && check.Where() == steps[k].where;
        bad += right ? 0 : 1;
        std::printf("command buffer %d: ends with none open %d (should be %d); open \"%s\" (should be \"%s\")%s\n", k + 1, wrong,
                    steps[k].wrong, check.Where().c_str(), steps[k].where, right ? "" : "  <- wrong");
    }
    if (bad == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d of 4 command buffers judged wrong\n", bad);
    return 1;
}
