// Lesson 72: the tests of PrefixSum: sweeps of the counts, many runs of one object, and the validation layer's
// synchronization checks, once and with two recordings in one command buffer.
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

namespace
{
//@@ step 8
// count random 32-bit values, from seed: their running totals pass 2^32, so a wrong sum cannot match by chance.
std::vector<uint32_t> Values(uint32_t count, uint32_t seed)
{
    std::mt19937 random(seed);
    std::vector<uint32_t> values(count);
    for (uint32_t& v : values) v = static_cast<uint32_t>(random());
    return values;
}

// What PrefixSum promises: each running total, in uint32_t, which wraps as the shaders' uint does.
std::vector<uint32_t> RunningTotals(const std::vector<uint32_t>& values)
{
    std::vector<uint32_t> totals(values.size());
    uint32_t sum = 0u;
    for (size_t i = 0; i < values.size(); ++i) totals[i] = sum += values[i];
    return totals;
}

// "" when they agree; otherwise the first place they differ, and how many do.
std::string FirstDifference(const std::vector<uint32_t>& got, const std::vector<uint32_t>& want)
{
    if (got.size() != want.size()) return std::to_string(got.size()) + " sums for " + std::to_string(want.size()) + " values";
    size_t wrong = 0u, first = 0u;
    for (size_t i = 0; i < got.size(); ++i)
        if (got[i] != want[i] && wrong++ == 0u) first = i;
    if (wrong == 0u) return "";
    std::ostringstream s;
    s << "at " << first << ", " << got[first] << " for " << want[first] << "; " << wrong << " of " << got.size() << " wrong";
    return s.str();
}
//@@ end
} // namespace

TEST_SUITE("L72")
{

//@@ step 8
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
        std::vector<uint32_t> counts;
        for (uint32_t c = 1u; c <= 193u; ++c) counts.push_back(c);   // one group, two, three, and one value of a fourth
        counts.push_back(4096u);                                      // the capacity: 64 full groups
        uint32_t wrong = 0u;
        std::string first;
        for (uint32_t count : counts)
        {
            Result<PrefixSum> sum = PrefixSum::Create(*kit, 4096u);     // a PrefixSum of its own: each count's result is its own
            REQUIRE_MESSAGE(sum, (sum ? "" : sum.GetError().Detail()));
            const std::vector<uint32_t> values = Values(count, count);
            Result<std::vector<uint32_t>> got = sum->Run(values);
            REQUIRE_MESSAGE(got, count << " values: " << (got ? "" : got.GetError().Detail()));
            const std::string difference = FirstDifference(*got, RunningTotals(values));
            if (!difference.empty() && wrong++ == 0u) first = std::to_string(count) + " values: " + difference;
        }
        CHECK_MESSAGE(wrong == 0u, wrong << " of " << counts.size() << " counts summed wrong; the first, " << first);
        Result<PrefixSum> sum = PrefixSum::Create(*kit, 4096u);
        REQUIRE_MESSAGE(sum, (sum ? "" : sum.GetError().Detail()));
        const std::vector<uint32_t> tooMany(4097u, 1u);
        Result<std::vector<uint32_t>> refused = sum->Run(tooMany);
        CHECK_MESSAGE((!refused && refused.GetError().Code() == ErrorCode::InvalidArgument), "4097 values for a capacity of 4096 must be refused");
        Result<std::vector<uint32_t>> none = sum->Run({});
        CHECK_MESSAGE((none && none->empty()), "no values must give no sums");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
//@@ end

//@@ step 9
FRG_TEST("One PrefixSum, run 100 times, is right every time",
         "A PrefixSum keeps its buffers from run to run: a mistake that depends on what the last run left shows only from "
         "the second run on, and a race may show in some runs and not others.",
         "One PrefixSum, two lists of 1000 random values, run in turn, a hundred runs: every run's sums right. Report how "
         "many runs were wrong, and the first.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        Result<PrefixSum> sum = PrefixSum::Create(*kit, 1000u);
        REQUIRE_MESSAGE(sum, (sum ? "" : sum.GetError().Detail()));
        const std::vector<uint32_t> lists[2] = {Values(1000u, 1u), Values(1000u, 2u)};
        const std::vector<uint32_t> totals[2] = {RunningTotals(lists[0]), RunningTotals(lists[1])};
        uint32_t wrong = 0u;
        std::string first;
        for (uint32_t run = 1u; run <= 100u; ++run)
        {
            const uint32_t k = run % 2u;                              // the two lists in turn
            Result<std::vector<uint32_t>> got = sum->Run(lists[k]);
            REQUIRE_MESSAGE(got, "run " << run << ": " << (got ? "" : got.GetError().Detail()));
            const std::string difference = FirstDifference(*got, totals[k]);
            if (!difference.empty() && wrong++ == 0u) first = "run " + std::to_string(run) + ": " + difference;
        }
        CHECK_MESSAGE(wrong == 0u, wrong << " of 100 runs summed wrong; the first, " << first);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
//@@ end

//@@ step 10
FRG_TEST("With synchronization validation, one run reports no hazard",
         "On the course's GPU the sums came out right without the barrier when nothing stopped the calls: only the "
         "validation layer's synchronization checks see a barrier that is missing or waits at the wrong stage.",
         "A kit made with synchronization validation (MakeKit's third argument), skipped where the validation layer is "
         "not installed; a ValidationWatch first. One run of 1000 values: the sums right, and no validation error.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed: nothing checks the barriers");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit({}, false, true);                    // synchronization validation on
        Result<PrefixSum> sum = PrefixSum::Create(*kit, 1000u);
        REQUIRE_MESSAGE(sum, (sum ? "" : sum.GetError().Detail()));
        const std::vector<uint32_t> values = Values(1000u, 3u);
        Result<std::vector<uint32_t>> got = sum->Run(values);
        REQUIRE_MESSAGE(got, (got ? "" : got.GetError().Detail()));
        const std::string difference = FirstDifference(*got, RunningTotals(values));
        CHECK_MESSAGE(difference.empty(), "the sums are wrong: " << difference);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
//@@ end

//@@ step 11
FRG_TEST("Recorded twice in one command buffer, no hazard and the sums right",
         "PrefixSum promises it can be recorded more than once into one command buffer: the second recording's first pass "
         "overwrites what the first recording's second pass read, and only the barrier at the end orders them.",
         "The same kit. Write 1000 values; in one FRG::Test::Run, Record them twice. The sums right, and no validation error. "
         "Record of a count of 0, and of one above the capacity, is refused.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed: nothing checks the barriers");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit({}, false, true);
        Result<PrefixSum> sum = PrefixSum::Create(*kit, 1000u);
        REQUIRE_MESSAGE(sum, (sum ? "" : sum.GetError().Detail()));
        const std::vector<uint32_t> values = Values(1000u, 4u);
        sum->Write(values);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            for (int time = 0; time < 2; ++time)
            {
                Result<void> recorded = sum->Record(cb, 1000u);
                REQUIRE_MESSAGE(recorded, (recorded ? "" : recorded.GetError().Detail()));
            }
        });
        const std::string difference = FirstDifference(sum->Read(1000u), RunningTotals(values));
        CHECK_MESSAGE(difference.empty(), "recorded twice, the sums are wrong: " << difference);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            Result<void> zero = sum->Record(cb, 0u);
            CHECK_MESSAGE((!zero && zero.GetError().Code() == ErrorCode::InvalidArgument), "a count of 0 must be refused");
            Result<void> above = sum->Record(cb, 1001u);
            CHECK_MESSAGE((!above && above.GetError().Code() == ErrorCode::InvalidArgument), "1001 for a capacity of 1000 must be refused");
        });
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}
//@@ end

} // TEST_SUITE
