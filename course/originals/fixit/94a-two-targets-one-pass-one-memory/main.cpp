// fixit 94a - "Two targets, one pass, one memory." Run it, read what it reports, and fix Packer.hpp; leave main.cpp as
// it is. main.cpp packs Lesson 94's deferred frame, six targets listed in pass order, with the colleague's Pack and checks
// the plan with your Lesson 94 ValidateAliases. It passes when nothing is reported.
#include "Packer.hpp"

#include <FrameGraph/RenderTargets.hpp>

#include <cstdio>
#include <string>
#include <vector>

int main()
{
    auto life = [](uint32_t first, uint32_t last, VkDeviceSize bytes, bool loads) {
        FRG::FrameGraph::TargetLifetime t;
        t.firstPass = first;
        t.lastPass = last;
        t.bytes = bytes;
        t.loadsPreviousContents = loads;
        return t;
    };
    // albedo, normal, depth, occlusion at half size, lighting, history: their passes and bytes at 1920 x 1080
    const std::vector<FRG::FrameGraph::TargetLifetime> targets = {life(0u, 1u, 8294400u, false),  life(0u, 1u, 16588800u, false),
                                                      life(0u, 3u, 8294400u, false),  life(1u, 2u, 518400u, false),
                                                      life(2u, 3u, 16588800u, false), life(3u, 3u, 16588800u, true)};
    const FRG::FrameGraph::AliasPlan plan = colleague::Pack(targets);
    std::printf("the plan: %llu bytes in %zu slots; targets in slots", (unsigned long long)plan.totalBytes, plan.slotBytes.size());
    for (const uint32_t s : plan.slotOf) std::printf(" %u", s);
    std::printf("\n");
    const std::vector<std::string> problems = FRG::FrameGraph::ValidateAliases(targets, plan);
    for (const std::string& p : problems) std::printf("ValidateAliases: %s\n", p.c_str());
    if (problems.empty()) { std::printf("PASS\n"); return 0; }
    std::printf("FAIL: %zu problems\n", problems.size());
    return 1;
}
