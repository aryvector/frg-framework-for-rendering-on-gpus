// Lesson 72, narrowed: one test of PrefixSum, one run of 1000 random values on a new PrefixSum, each sum checked;
// the synchronization checks off. The other three tests are as shipped, empty. Judged by narrow.sh.
#include "GpuKit.hpp"
#include "PrefixSum.hpp"
#include "TestSupport.hpp"

#include <cstdint>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace Subject;      // the code under test (subject/)

TEST_SUITE("L72")
{

FRG_TEST("The sums are right for every count up to 193, and at the capacity",
         "A sum that is right for 64 values can be wrong for 65, or for 1: the counts around a group's edge are where a "
         "group is left out or a step of the scan goes wrong.",
         "Every count from 1 to 193, then 4096, each on a new PrefixSum of capacity 4096: random 32-bit values, Run, and "
         "each sum against the running totals worked out in uint32_t. Report the first wrong count by name. Then 4097 values are "
         "refused, and no values give no sums.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        Result<PrefixSum> sum = PrefixSum::Create(*kit, 1000u);
        REQUIRE_MESSAGE(sum, (sum ? "" : sum.GetError().Detail()));
        std::mt19937 random(1u);
        std::vector<uint32_t> values(1000u);
        for (uint32_t& v : values) v = static_cast<uint32_t>(random());
        Result<std::vector<uint32_t>> got = sum->Run(values);
        REQUIRE_MESSAGE(got, (got ? "" : got.GetError().Detail()));
        uint32_t total = 0u, wrong = 0u;
        for (size_t i = 0; i < values.size(); ++i) wrong += (*got)[i] != (total += values[i]) ? 1u : 0u;
        CHECK_MESSAGE(wrong == 0u, wrong << " of 1000 sums wrong");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("One PrefixSum, run 100 times, is right every time",
         "A PrefixSum keeps its buffers from run to run: a mistake that depends on what the last run left shows only from "
         "the second run on, and a race may show in some runs and not others.",
         "One PrefixSum, two lists of 1000 random values, run in turn, a hundred runs: every run's sums right. Report how "
         "many runs were wrong, and the first.")
{
    // your test
}

FRG_TEST("With synchronization validation, one run reports no hazard",
         "On the course's GPU the sums came out right without the barrier when nothing stopped the calls: only the "
         "validation layer's synchronization checks see a barrier that is missing or waits at the wrong stage.",
         "A kit made with synchronization validation (MakeKit's third argument), skipped where the validation layer is "
         "not installed; a ValidationWatch first. One run of 1000 values: the sums right, and no validation error.")
{
    // your test
}

FRG_TEST("Recorded twice in one command buffer, no hazard and the sums right",
         "PrefixSum promises it can be recorded more than once into one command buffer: the second recording's first pass "
         "overwrites what the first recording's second pass read, and only the barrier at the end orders them.",
         "The same kit. Write 1000 values; in one FRG::Test::Run, Record them twice. The sums right, and no validation error. "
         "Record of a count of 0, and of one above the capacity, is refused.")
{
    // your test
}

} // TEST_SUITE
