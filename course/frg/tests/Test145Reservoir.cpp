// Lesson 145 · Reservoir storage: keep one sample of many, fairly, in constant memory
#include "GpuKit.hpp"
#include "Test145Spirv.hpp"
#include "TestSupport.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Pipelines/Pipeline.hpp>
#include <PathTracing/Random.hpp>
#include <PathTracing/Reservoir.hpp>

#include <cmath>
#include <cstddef>
#include <cstring>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;
using namespace FRG::Pipelines;
using namespace FRG::PathTracing;

namespace
{
// One RIS estimate of the integral of x^2 over [0, 1]: m uniform candidates, target p_hat = x, f evaluated once.
Reservoir RisReservoir(Rng& rng, uint32_t m, std::vector<float>& xs)
{
    Reservoir r;
    for (uint32_t i = 0; i < m; ++i) {
        const float x = NextFloat(rng);
        xs.push_back(x);
        UpdateReservoir(r, uint32_t(xs.size() - 1), x, x, NextFloat(rng));   // weight = p_hat / p = x / 1
    }
    FinalizeReservoir(r);
    return r;
}
double Estimate(const Reservoir& r, const std::vector<float>& xs) { const double y = xs[r.sample]; return r.contributionWeight > 0 ? y * y * r.contributionWeight : 0.0; }
struct Stats { double mean, spread; };
template <typename F> Stats Measure(int n, F one)
{
    double s = 0, q = 0;
    for (int i = 0; i < n; ++i) { const double v = one(); s += v; q += v * v; }
    return {s / n, std::sqrt(q / n - (s / n) * (s / n))};
}
} // namespace

TEST_SUITE("L145") {

FRG_TEST("The first candidate is always kept, a weightless one never",
         "Before anything is offered, the reservoir holds nothing; the first candidate with a positive weight must be kept whatever u "
         "is. A candidate of weight 0 can never be chosen, not even with u = 0.",
         "weightSum += weight first; then keep it if u x weightSum < weight.")
{
    Reservoir r;
    CHECK(UpdateReservoir(r, 7u, 2.0f, 1.0f, 0.999f));
    CHECK(r.sample == 7u);
    CHECK(r.count == 1u);
    CHECK(r.weightSum == 2.0f);
    CHECK_FALSE(UpdateReservoir(r, 8u, 0.0f, 1.0f, 0.0f));
    CHECK(r.sample == 7u);
    CHECK(r.count == 2u);
}

FRG_TEST("The keep test is a multiplication, as the GPU's must be",
         "u x weightSum < weight, not u < weight / weightSum: Vulkan lets a GPU's division be 2.5 units in the last place off "
         "but rounds a multiplication correctly, so the multiplication is the one that can choose alike. The two differ, by "
         "rounding, for some values: with 0.28125 already summed, a weight of 1 and u = 13094412 / 2^24, the product "
         "0.99999994 is below 1 and the candidate is kept, while 1 / 1.28125 rounds to u itself and u < u is false.",
         "Keep the candidate when u * weightSum < weight, after adding the weight to the sum.")
{
    Reservoir r{3u, 1.0f, 0.28125f, 1u, 0.0f};
    const float u = ToUnitFloat(13094412u << 8u);
    CHECK(UpdateReservoir(r, 9u, 1.0f, 1.0f, u));
    CHECK(r.sample == 9u);
    CHECK(r.weightSum == 1.28125f);
}

FRG_TEST("Each candidate is kept in proportion to its weight",
         "Weights 1, 2, 3 and 4: over 100,000 streams, each must be kept 10%, 20%, 30% and 40% of the time, without the reservoir "
         "ever holding more than one of them.",
         "Keeping candidate k with probability w_k over the sum of the weights so far gives each its share of the final "
         "total: the later ones are less likely to be replaced.")
{
    Rng rng{PcgHash(116u)};
    int kept[4] = {};
    for (int t = 0; t < 100000; ++t) {
        Reservoir r;
        for (uint32_t k = 0; k < 4u; ++k) UpdateReservoir(r, k, float(k + 1), 1.0f, NextFloat(rng));
        ++kept[r.sample];
    }
    for (int k = 0; k < 4; ++k) CHECK(kept[k] / 100000.0 == doctest::Approx(0.1 * (k + 1)).epsilon(0.03));
}

FRG_TEST("The contribution weight, and nothing kept",
         "W = (the sum of w) / (M p_hat(y)) turns the kept sample into an unbiased estimate. A reservoir that kept nothing "
         "has no p_hat to divide by: W must be 0, not infinite and not NaN.",
         "Guard the division: count 0 or targetPdf 0 gives W = 0.")
{
    Reservoir r{3u, 0.5f, 4.0f, 8u, 0.0f};
    FinalizeReservoir(r);
    CHECK(r.contributionWeight == doctest::Approx(1.0f));
    Reservoir empty;
    FinalizeReservoir(empty);
    CHECK(empty.contributionWeight == 0.0f);
    Reservoir zero{1u, 0.0f, 0.0f, 3u, 0.0f};
    FinalizeReservoir(zero);
    CHECK(zero.contributionWeight == 0.0f);
    Reservoir noCount{1u, 0.5f, 0.0f, 0u, 0.0f};                // a target, but no candidates: 0 / (0 x 0.5) is NaN
    FinalizeReservoir(noCount);
    CHECK(noCount.contributionWeight == 0.0f);
}

FRG_TEST("Resampled importance sampling is unbiased, and cheap where it counts",
         "The integral of x^2 over [0, 1] from 8 uniform candidates, target p_hat = x, and f evaluated once: the average is "
         "1/3, and it spreads by about 0.152, where one plain sample spreads by 0.298. The candidates were cheap; only one "
         "was shaded.",
         "Weight p_hat / p for each candidate; W from FinalizeReservoir; the estimate is f(y) x W.")
{
    Rng rng{PcgHash(1160u)};
    std::vector<float> xs;
    const Stats s = Measure(200000, [&] { xs.clear(); const Reservoir r = RisReservoir(rng, 8u, xs); return Estimate(r, xs); });
    CHECK(s.mean == doctest::Approx(1.0 / 3.0).epsilon(0.01));
    CHECK(s.spread == doctest::Approx(0.152).epsilon(0.05));
    const Stats plain = Measure(200000, [&] { const double x = NextFloat(rng); return x * x; });
    CHECK(plain.spread > 1.8 * s.spread);
}

FRG_TEST("Two reservoirs combined behave like one that saw everything",
         "Two reservoirs of 4 candidates each, combined, must give the same estimate as one reservoir of 8: average 1/3 and spread "
         "0.152. This is what lets a pixel reuse its neighbour's candidates, and a frame the last frame's.",
         "Offer the other's sample with weight p_hat x W x M; afterwards the count is the sum of both counts; finalise at the end.")
{
    Rng rng{PcgHash(1161u)};
    std::vector<float> xs;
    const Stats s = Measure(200000, [&] {
        xs.clear();
        const Reservoir a = RisReservoir(rng, 4u, xs), b = RisReservoir(rng, 4u, xs);
        Reservoir c;
        CombineReservoirs(c, a, a.targetPdf, NextFloat(rng));
        CombineReservoirs(c, b, b.targetPdf, NextFloat(rng));
        CHECK(c.count == 8u);
        FinalizeReservoir(c);
        return Estimate(c, xs);
    });
    CHECK(s.mean == doctest::Approx(1.0 / 3.0).epsilon(0.01));
    CHECK(s.spread == doctest::Approx(0.152).epsilon(0.05));
}

FRG_TEST("Another pixel's reservoir is weighed by this pixel's target",
         "Reusing a neighbour's sample, its weight is p_hat here, at this pixel, times its W and its M: the neighbour's own "
         "p_hat says how much it wanted the sample, not how much this pixel does. A neighbour with p_hat 2, W 1 and M 3, "
         "offered where p_hat is 0.5, weighs 1.5, and the kept sample's target is 0.5.",
         "The weight and the target passed on are both targetPdfHere, never other.targetPdf.")
{
    Reservoir other{1u, 2.0f, 6.0f, 3u, 0.0f};
    FinalizeReservoir(other);
    CHECK(other.contributionWeight == 1.0f);
    Reservoir into;
    CHECK(CombineReservoirs(into, other, 0.5f, 0.0f));
    CHECK(into.weightSum == 1.5f);
    CHECK(into.targetPdf == 0.5f);
    CHECK(into.count == 3u);
}

FRG_TEST("A reservoir that kept nothing adds only its count",
         "A neighbour whose candidates all had weight 0 kept nothing, and its W is 0: combining it must not replace a good sample, but "
         "its candidates were seen, so they still count in M.",
         "Its weight is p_hat x 0 x M = 0: UpdateReservoir never keeps it. The count is added regardless.")
{
    Reservoir mine{5u, 2.0f, 6.0f, 3u, 0.0f};
    FinalizeReservoir(mine);
    Reservoir nothing{0u, 0.0f, 0.0f, 4u, 0.0f};
    Reservoir into;
    CombineReservoirs(into, mine, mine.targetPdf, 0.5f);
    CHECK_FALSE(CombineReservoirs(into, nothing, 1.0f, 0.0f));
    CHECK(into.sample == 5u);
    CHECK(into.count == 7u);
}

FRG_TEST("Sixteen bytes on the GPU, two buffers a frame",
         "One reservoir per pixel, 16 bytes (one uvec4's worth): the sample, the sum of w, M and W. Two buffers, this "
         "frame's and last "
         "frame's, so temporal reuse can read one while writing the other. At 1080p that is 33 MB each.",
         "width x height x 16, in 64 bits, twice.")
{
    const GpuReservoir g = ToGpu(Reservoir{9u, 0.25f, 3.0f, 12u, 1.5f});
    CHECK(g.sample == 9u);
    CHECK(g.weightSum == 3.0f);
    CHECK(g.count == 12u);
    CHECK(g.contributionWeight == 1.5f);
    CHECK(offsetof(GpuReservoir, weightSum) == 4u);
    CHECK(offsetof(GpuReservoir, contributionWeight) == 12u);
    const ReservoirPlan plan = PlanReservoirBuffers({1920u, 1080u});
    CHECK(plan.bytesPerBuffer == 33177600ull);
    CHECK(plan.buffers == 2u);
    CHECK(plan.totalBytes == 66355200ull);
    CHECK(PlanReservoirBuffers({65536u, 65536u}).bytesPerBuffer == 68719476736ull);
}

// ------------------------------------------------------------------ the same reservoirs, on the GPU

FRG_TEST("The GPU keeps exactly the candidates your reservoir keeps",
         "A compute shader with the reservoir in GLSL runs 4,096 streams of 8 candidates, x uniform on [0, 1) with weight and "
         "target x, drawn with PCG. Every stream must keep the candidate your UpdateReservoir keeps, with the same sum of the "
         "weights to the bit and the same count; the contribution weight within a millionth, since a GPU's division may be "
         "2.5 units in the last place off. The keep test is a multiplication, which is why the choices can agree.",
         "Another candidate kept: the keep test, or the sum added after it. Another W: FinalizeReservoir's formula.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const Device& dev = kit->gpu.device;
        constexpr uint32_t kStreams = 4096u;
        Buffer words = FRG::Test::MakeBuffer(*kit, kStreams * 4u * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostVisible);
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(dev);
        REQUIRE(layout);
        auto pipeline = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(test145::k_reservoir_comp)).AddDescriptorSetLayout(*layout).Build(dev);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        auto sets = DescriptorAllocatorBuilder().SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(dev);
        REQUIRE(sets);
        auto set = sets->Allocate(*layout);
        REQUIRE(set);
        DescriptorWriter().WriteBuffer(0u, words.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(dev, *set);
        FRG::Test::Run(*kit, [&](VkCommandBuffer c) {
            pipeline->Bind(c);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline->Layout(), 0u, 1u, &*set, 0u, nullptr);
            vkCmdDispatch(c, kStreams / 64u, 1u, 1u);
            VkMemoryBarrier2 mb{};
            mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
            mb.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT; mb.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
            mb.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT; mb.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
            VkDependencyInfo di{};
            di.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; di.memoryBarrierCount = 1u; di.pMemoryBarriers = &mb;
            vkCmdPipelineBarrier2(c, &di);
        });
        REQUIRE(words.Invalidate());   // a no-op on HostVisible memory, which is coherent (Lesson 16)
        const auto* w = static_cast<const uint32_t*>(words.MappedData());
        int wrong = 0;
        for (uint32_t i = 0; i < kStreams; ++i)
        {
            Rng rng{PcgHash(i)};
            Reservoir r;
            for (uint32_t k = 0; k < 8u; ++k)
            {
                const float x = NextFloat(rng);
                UpdateReservoir(r, k, x, x, NextFloat(rng));
            }
            FinalizeReservoir(r);
            float sum = 0.0f, weight = 0.0f;
            std::memcpy(&sum, &w[i * 4u + 1u], 4u);
            std::memcpy(&weight, &w[i * 4u + 3u], 4u);
            if (w[i * 4u] != r.sample || sum != r.weightSum || w[i * 4u + 2u] != r.count
                || std::fabs(weight - r.contributionWeight) > 1e-6f * r.contributionWeight)
                if (++wrong <= 4)
                    MESSAGE("stream " << i << ": the GPU kept " << w[i * 4u] << ", sum " << sum << ", count " << w[i * 4u + 2u]
                            << ", W " << weight << "; the CPU " << r.sample << ", " << r.weightSum << ", " << r.count << ", "
                            << r.contributionWeight);
        }
        CHECK_MESSAGE(wrong == 0, wrong << " of 4,096 streams differ");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
