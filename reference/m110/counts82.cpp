#include <Profiling/CommandTally.hpp>
#include <cstdio>
using namespace FRG::Profiling;
int main() {
    for (uint32_t n : {12u, 120u, 1200u, 12000u}) {
        std::vector<ObjectDraw> v; for (uint32_t i = 0; i < n; ++i) v.push_back({i, i % 3u, (i / 3u) % 2u});
        const auto u = Tally(RecordCpuDriven(v, 64u)), s = Tally(RecordCpuDriven(SortForState(v), 64u)), g = Tally(RecordGpuDriven(3u, 2u));
        std::printf("%u %u %u %u %u %u\n", n, u.commands, s.commands, g.commands, s.pushConstantBytes, u.pipelineBinds);
    }
}
