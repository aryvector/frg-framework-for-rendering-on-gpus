// fixit 119a - "Every group names stage 0." Run it, read what it reports, and fix Groups.hpp; leave main.cpp as it is.
// main.cpp makes Lesson 119's three groups with the colleague's functions, ray generation (stage 0), miss (stage 1)
// and a triangles hit group with its closest hit (stage 2), and checks each field the group does not use against the
// specification's rule: it must be VK_SHADER_UNUSED_KHR. It passes when every one is.
#include "Groups.hpp"

#include <cstdio>

int main()
{
    using namespace colleague;
    const Group groups[3] = {GeneralGroup(0u), GeneralGroup(1u), TriangleHitGroup(2u)};
    int wrong = 0;
    auto unused = [&](int n, const char* field, uint32_t value) {
        if (value == kUnused) return;
        std::printf("group %d: %s is %u, which names stage %u; it must be VK_SHADER_UNUSED_KHR\n", n, field, value, value);
        ++wrong;
    };
    for (int n = 0; n < 3; ++n)
    {
        const Group& g = groups[n];
        if (g.type == GroupType::General) { unused(n, "closestHit", g.closestHit); unused(n, "anyHit", g.anyHit); unused(n, "intersection", g.intersection); }
        else { unused(n, "general", g.general); unused(n, "anyHit", g.anyHit); unused(n, "intersection", g.intersection); }
    }
    if (wrong == 0) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %d fields name a stage they should not\n", wrong);
    return 1;
}
