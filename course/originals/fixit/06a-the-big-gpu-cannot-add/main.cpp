// main.cpp - given. Two GPUs on one machine, and what the renderer's shaders need of them.
#include "GpuPicker.hpp"

#include <cstdio>

static bool Expect(const char* what, const std::vector<Gpu>& gpus, uint32_t needed, int expected)
{
    const int chosen = PickGpu(gpus, needed);
    std::printf("%-44s chose %-12s expected %s\n", what, chosen < 0 ? "none" : gpus[chosen].name.c_str(),
                expected < 0 ? "none" : gpus[expected].name.c_str());
    return chosen == expected;
}

int main()
{
    const std::vector<Gpu> gpus = {
        {"BigGpu",   SubgroupBasic | SubgroupVote | SubgroupBallot, 32},
        {"RightGpu", SubgroupBasic | SubgroupVote | SubgroupArithmetic | SubgroupBallot | SubgroupShuffle, 16},
    };
    bool ok = true;
    ok &= Expect("the reduction shader: arithmetic and ballot", gpus, SubgroupArithmetic | SubgroupBallot, 1);
    ok &= Expect("the vote shader: vote only", gpus, SubgroupVote, 0);
    ok &= Expect("the blur shader: arithmetic and quad", gpus, SubgroupArithmetic | SubgroupQuad, -1);
    std::printf(ok ? "PASS\n" : "FAIL: a GPU must have every operation a shader needs, or it is not chosen\n");
    return ok ? 0 : 1;
}
