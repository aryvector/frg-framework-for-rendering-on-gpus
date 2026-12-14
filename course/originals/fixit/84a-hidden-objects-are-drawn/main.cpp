// fixit 84a - "Hidden objects are drawn." Run it, read what it reports, and fix Predicates.hpp; leave main.cpp
// as it is. main.cpp writes the predicates of eight objects with the colleague's WritePredicates, objects 1, 2, 5 and 6
// hidden, and for each object checks its place with your Lesson 84 ValidatePredicate. It then reads each predicate as
// the GPU does, the 32 bits at its offset, and asks your Executes whether the object's draw would run. It passes when
// nothing is reported and exactly the seen objects would be drawn.
#include "Predicates.hpp"

#include <Commands/ConditionalRendering.hpp>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

int main()
{
    const std::vector<bool> visible = {true, false, false, true, true, false, false, true};
    const std::vector<uint8_t> bytes = colleague::WritePredicates(visible);
    std::printf("the predicates: %zu bytes for %zu objects\n", bytes.size(), visible.size());
    const VkBufferUsageFlags usage = VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT;
    uint32_t problems = 0u, wrong = 0u;
    for (uint32_t k = 0; k < visible.size(); ++k)
    {
        const uint64_t offset = colleague::OffsetOf(k);
        const std::vector<std::string> p = FRG::Commands::ValidatePredicate(usage, bytes.size(), offset);
        for (const std::string& m : p) std::printf("object %u: ValidatePredicate: %s\n", k, m.c_str());
        problems += uint32_t(p.size());
        uint32_t value = 0u;   // the 32 bits the GPU reads at the offset; past the end, nothing is defined: 0 here
        if (offset + 4u <= bytes.size()) std::memcpy(&value, bytes.data() + offset, 4u);
        const bool drawn = FRG::Commands::Executes(value, false);
        std::printf("object %u: %s; the predicate read: 0x%08x; drawn: %s%s\n", k, visible[k] ? "seen" : "hidden", value,
                    drawn ? "yes" : "no", drawn == visible[k] ? "" : "  (wrong)");
        wrong += drawn == visible[k] ? 0u : 1u;
    }
    if (problems == 0u && wrong == 0u) { std::printf("PASS\n"); return 0; }
    std::string why;
    if (problems) why += std::to_string(problems) + " problems with the predicates' places";
    if (wrong) why += std::string(why.empty() ? "" : "; ") + std::to_string(wrong) + " of 8 objects drawn or skipped wrongly";
    std::printf("FAIL: %s\n", why.c_str());
    return 1;
}
