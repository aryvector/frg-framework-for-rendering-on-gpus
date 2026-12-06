#include <GpuDriven/SceneUpdate.hpp>
#include <cstdio>
using namespace FRG::GpuDriven;
int main() {
    for (uint32_t gap : {0u, 1u, 2u, 4u}) {
        DirtyTracker t(1000u, 2u);
        for (uint32_t o = 100u; o < 112u; ++o) t.MarkDirty(o);
        for (uint32_t o = 400u; o < 430u; o += 2u) t.MarkDirty(o);
        for (uint32_t o : {7u, 250u, 251u, 600u, 601u, 602u, 800u, 950u, 951u, 999u}) t.MarkDirty(o);
        const auto r = t.TakeUploads(0u, 64u, gap);
        std::printf("  maxGap %u: %2zu ranges, %5llu bytes (the whole scene: 64000)\n", gap, r.size(), (unsigned long long)UploadBytes(r));
    }
}
