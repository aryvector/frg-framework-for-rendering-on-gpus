// Fixit 72a: a colleague's test of PrefixSum's barriers. "A missing barrier is a race, and a race shows in some runs
// and not others, so the test runs a hundred times." It passes on the correct PrefixSum, and on one with no barrier
// between the passes too. Fix the test, not PrefixSum.
#include "GpuKit.hpp"
#include "PrefixSum.hpp"
#include "TestSupport.hpp"

#include <cstdint>
#include <random>
#include <vector>

using namespace FRG::Core;
using namespace Subject;      // the code under test (subject/)

TEST_SUITE("L72")
{

FRG_TEST("PrefixSum's passes are ordered by their barriers",
         "Pass 2 reads what pass 1 wrote: without the barrier between them, a GPU may start pass 2 before pass 1 is done.",
         "Lesson 72, Step 3: on the course's GPU the sums are right without the barrier. What sees it?")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed: nothing checks the barriers");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit({}, false, true);                // synchronization validation: what sees the barriers
        Result<PrefixSum> sum = PrefixSum::Create(*kit, 1000u);
        REQUIRE_MESSAGE(sum, (sum ? "" : sum.GetError().Detail()));
        std::mt19937 random(72u);
        std::vector<uint32_t> values(1000u), totals(1000u);
        uint32_t total = 0u;
        for (size_t i = 0; i < values.size(); ++i) totals[i] = total += values[i] = static_cast<uint32_t>(random());
        uint32_t wrongRuns = 0u;
        for (int run = 0; run < 100; ++run)                       // a race shows in some runs: a hundred chances
        {
            Result<std::vector<uint32_t>> got = sum->Run(values);
            REQUIRE_MESSAGE(got, (got ? "" : got.GetError().Detail()));
            if (*got != totals) ++wrongRuns;
        }
        CHECK_MESSAGE(wrongRuns == 0u, wrongRuns << " of 100 runs summed wrong");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
