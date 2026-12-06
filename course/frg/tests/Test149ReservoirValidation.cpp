// Lesson 149 · Reservoir validation: is it healthy, and is it biased?
#include "GpuKit.hpp"
#include "Test149Spirv.hpp"
#include "TestSupport.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Pipelines/Pipeline.hpp>
#include <PathTracing/ReservoirValidation.hpp>

#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;
using namespace FRG::Pipelines;
using namespace FRG::PathTracing;

TEST_SUITE("L149") {

FRG_TEST("A sane buffer is healthy, empty reservoirs included",
         "A reservoir that kept nothing is all zeros, and that is not a fault: pixels whose candidates all had weight 0 look like this. "
         "Some renderers mark such a reservoir with a light index that is no light, 0xFFFFFFFF; with W 0, that is not a fault either.",
         "Only count a problem when a rule is actually broken; an all-zero reservoir breaks none, and the light index only matters "
         "when W > 0.")
{
    const std::vector<GpuReservoir> rs{{3u, 1.5f, 8u, 0.4f}, {0u, 0.0f, 0u, 0.0f}, {31u, 2.0f, 160u, 1.2f}, {UINT32_MAX, 0.0f, 0u, 0.0f}};
    const ReservoirHealth h = ValidateReservoirs(rs, 32u, 160u);
    CHECK(h.Healthy());
    CHECK(h.checked == 4u);
    CHECK(h.bad == 0u);
    CHECK(h.firstBad == UINT64_MAX);
}

FRG_TEST("Each problem is found, and counted",
         "A NaN W, an infinite weight sum, a negative W, a light past the end, a runaway count, a weight with no candidates: each is a "
         "different bug upstream, so each is counted on its own.",
         "One check per rule; the rules are in the header.")
{
    const float nan = std::numeric_limits<float>::quiet_NaN(), inf = std::numeric_limits<float>::infinity();
    const std::vector<GpuReservoir> rs{{1u, 1.0f, 4u, 0.5f},                // fine
                                       {1u, 1.0f, 4u, nan},                 // not finite
                                       {1u, inf, 4u, 0.5f},                 // not finite
                                       {1u, 1.0f, 4u, -0.5f},               // negative
                                       {40u, 1.0f, 4u, 0.5f},               // light out of range
                                       {1u, 1.0f, 999u, 0.5f},              // over the cap
                                       {1u, 1.0f, 0u, 0.5f}};               // weight without count
    const ReservoirHealth h = ValidateReservoirs(rs, 32u, 160u);
    CHECK(h.notFinite == 2u);
    CHECK(h.negative == 1u);
    CHECK(h.lightOutOfRange == 1u);
    CHECK(h.countOverCap == 1u);
    CHECK(h.weightWithoutCount == 1u);
    CHECK(h.bad == 6u);
    CHECK(h.firstBad == 1u);
    CHECK_FALSE(h.Healthy());
    // The boundary: with 32 lights, index 32 is the first one past the end, and 31 is the last one that exists.
    const std::vector<GpuReservoir> edge{{32u, 1.0f, 4u, 0.5f}, {31u, 1.0f, 4u, 0.5f}};
    CHECK(ValidateReservoirs(edge, 32u, 160u).lightOutOfRange == 1u);
    CHECK(ValidateReservoirs(edge, 32u, 160u).firstBad == 0u);
    // The light and the count matter only while W > 0: a negative W with a light past the end and no count breaks one rule.
    const std::vector<GpuReservoir> negativeOnly{{40u, 1.0f, 0u, -0.5f}};
    const ReservoirHealth n = ValidateReservoirs(negativeOnly, 32u, 160u);
    CHECK(n.negative == 1u);
    CHECK(n.lightOutOfRange == 0u);
    CHECK(n.weightWithoutCount == 0u);
    CHECK(n.bad == 1u);
    // A count past the cap is a fault whatever W is, 0 included: the cap does not wait for W > 0.
    const std::vector<GpuReservoir> capNoWeight{{1u, 1.0f, 999u, 0.0f}};
    CHECK(ValidateReservoirs(capNoWeight, 32u, 160u).countOverCap == 1u);
}

FRG_TEST("A reservoir with several problems counts once",
         "`bad` answers how many reservoirs to look at, not how many rules broke: a reservoir with a negative weight and a runaway count is "
         "one reservoir.",
         "Count each problem, but add the reservoir to `bad` once.")
{
    const std::vector<GpuReservoir> rs{{50u, -1.0f, 500u, 0.5f}};
    const ReservoirHealth h = ValidateReservoirs(rs, 32u, 160u);
    CHECK(h.negative == 1u);
    CHECK(h.lightOutOfRange == 1u);
    CHECK(h.countOverCap == 1u);
    CHECK(h.bad == 1u);
    CHECK(h.firstBad == 0u);
}

FRG_TEST("An unbiased renderer: renders scatter around the answer",
         "Means 1, 2, 3, 4, 5 against an exact 3: the mean is 3, the standard error 0.707, the bias 0: not significant, however noisy.",
         "The sample standard deviation, dividing by n - 1, then over sqrt(n).")
{
    const std::vector<double> m{1, 2, 3, 4, 5};
    const BiasEstimate e = EstimateBias(m, 3.0);
    CHECK(e.renders == 5u);
    CHECK(e.mean == doctest::Approx(3.0));
    CHECK(e.standardError == doctest::Approx(0.7071068).epsilon(1e-6));
    CHECK(e.bias == doctest::Approx(0.0));
    CHECK_FALSE(e.significant);
}

FRG_TEST("A biased renderer: renders agree with each other, not with the answer",
         "Means 1.10, 1.12, 1.08, 1.11, 1.09 against an exact 1.0: a standard error of 0.00707 and a bias of 0.1: 14.1 standard errors. "
         "Each render alone looks fine; together they cannot be.",
         "z = bias / standard error; significant beyond the threshold, 3 by default, and not on it: |z| > threshold.")
{
    const std::vector<double> m{1.10, 1.12, 1.08, 1.11, 1.09};
    const BiasEstimate e = EstimateBias(m, 1.0);
    CHECK(e.bias == doctest::Approx(0.1));
    CHECK(e.standardError == doctest::Approx(0.0070711).epsilon(1e-5));
    CHECK(e.z == doctest::Approx(14.142).epsilon(1e-4));
    CHECK(e.significant);
    CHECK_FALSE(EstimateBias(m, 1.0, 20.0).significant);    // a stricter threshold
    // Too dark is as wrong as too bright: against 1.2 the bias is -0.1, z -14.1, and just as significant.
    CHECK(EstimateBias(m, 1.2).z == doctest::Approx(-14.142).epsilon(1e-4));
    CHECK(EstimateBias(m, 1.2).significant);
    // On the threshold is not past it: means 1 and 3 against -1, a bias of 3 and a standard error of exactly 1: z is 3.
    const std::vector<double> onIt{1.0, 3.0};
    CHECK(EstimateBias(onIt, -1.0).z == 3.0);
    CHECK_FALSE(EstimateBias(onIt, -1.0).significant);
}

FRG_TEST("One render cannot show bias; identical renders are a special case",
         "With one render there is no standard error to measure against: never significant. With every render identical the standard "
         "error is 0: any bias at all is infinitely many standard errors: a deterministic renderer that is simply wrong.",
         "Fewer than 2: the standard error infinite, z = 0. Identical renders still differ by rounding, about 1e-16, so treat a standard error or bias within 1e-12 "
         "of the mean's size as 0: then z is 0 if the bias is 0, otherwise infinite with the bias's sign.")
{
    const std::vector<double> one{1.5}, none;
    CHECK_FALSE(EstimateBias(one, 1.0).significant);
    CHECK(EstimateBias(one, 1.0).z == 0.0);
    CHECK(std::isinf(EstimateBias(one, 1.0).standardError));
    CHECK(std::isinf(EstimateBias(none, 1.0).standardError));
    CHECK_FALSE(EstimateBias(none, 1.0).significant);
    const std::vector<double> same{0.8, 0.8, 0.8};
    CHECK(EstimateBias(same, 0.8).z == 0.0);
    CHECK_FALSE(EstimateBias(same, 0.8).significant);
    CHECK(std::isinf(EstimateBias(same, 0.7).z));
    CHECK(EstimateBias(same, 0.7).significant);
    CHECK(EstimateBias(same, 0.9).z == -std::numeric_limits<double>::infinity());   // too dark: minus infinity
    // Crumbs grow with the values: three renders of 987,654.3 have a standard error of about 8e-11, past 1e-12 but
    // within 1e-12 of the mean's size.
    const std::vector<double> big{987654.3, 987654.3, 987654.3};
    CHECK(EstimateBias(big, 987654.3).z == 0.0);
}

FRG_TEST("How many renders a bias needs to show",
         "Lesson 146's 2% bias, 0.005 against one render's spread of 0.001, shows in 2 renders. A bias of 0.001 against a spread of 0.05 needs "
         "22,500, and floating point says 22,500.000000000007, whose ceiling is one too many.",
         "The ceiling of (threshold x spread / |bias|)^2, at least 2, stepping back while one fewer suffices; UINT32_MAX for a bias of 0 or "
         "a count past 32 bits.")
{
    CHECK(RendersToDetect(0.005, 0.001) == 2u);
    CHECK(RendersToDetect(0.001, 0.05) == 22500u);
    CHECK(RendersToDetect(0.0008, 0.0022) == 69u);
    CHECK(RendersToDetect(-0.001, 0.002) == 36u);            // the sign of the bias does not matter
    CHECK(RendersToDetect(0.0, 0.1) == UINT32_MAX);
    CHECK(RendersToDetect(0.001, 100.0) == UINT32_MAX);      // 9e10 renders: past 32 bits
}

// ------------------------------------------------------------------ reservoirs the GPU wrote

FRG_TEST("Faults the GPU itself makes are found",
         "A compute shader writes 1,024 reservoirs of eight kinds, a reservoir's kind its index mod 8: healthy, a NaN W, an infinite "
         "sum, a negative W, a light past the 32, a count past the cap of 168, a weight with no count, and empty. Read back, "
         "your ValidateReservoirs must count 128 of each fault (256 not finite: the NaN W and the infinite sum), 768 bad, and "
         "find the first at index 1. The shader writes the "
         "NaN and the infinity as their bits: Vulkan lets a shader without SignedZeroInfNanPreserve assume there are none, "
         "and an AMD Radeon RX 9070 XT made 0 / 0 finite (the learner's run; not run here).",
         "Use std::isfinite, not a comparison: NaN compares false with everything, so W < 0 and W > 0 both miss it.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const Device& dev = kit->gpu.device;
        constexpr uint32_t kCount = 1024u;
        Buffer words = FRG::Test::MakeBuffer(*kit, kCount * sizeof(GpuReservoir), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostVisible);
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(dev);
        REQUIRE(layout);
        auto pipeline = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(test149::k_faults_comp)).AddDescriptorSetLayout(*layout)
                            .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, 8u).Build(dev);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        auto sets = DescriptorAllocatorBuilder().SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(dev);
        REQUIRE(sets);
        auto set = sets->Allocate(*layout);
        REQUIRE(set);
        DescriptorWriter().WriteBuffer(0u, words.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(dev, *set);
        FRG::Test::Run(*kit, [&](VkCommandBuffer c) {
            pipeline->Bind(c);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline->Layout(), 0u, 1u, &*set, 0u, nullptr);
            const float pushed[2] = {0.0f, 1e30f};
            vkCmdPushConstants(c, pipeline->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof pushed, pushed);
            vkCmdDispatch(c, kCount / 64u, 1u, 1u);
            VkMemoryBarrier2 mb{};
            mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
            mb.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT; mb.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
            mb.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT; mb.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
            VkDependencyInfo di{};
            di.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; di.memoryBarrierCount = 1u; di.pMemoryBarriers = &mb;
            vkCmdPipelineBarrier2(c, &di);
        });
        REQUIRE(words.Invalidate());   // a no-op on HostVisible memory, which is coherent (Lesson 16)
        const auto* r = static_cast<const GpuReservoir*>(words.MappedData());
        const ReservoirHealth h = ValidateReservoirs(std::span<const GpuReservoir>(r, kCount), 32u, 168u);
        CHECK(h.checked == 1024u);
        CHECK(h.notFinite == 256u);
        CHECK(h.negative == 128u);
        CHECK(h.lightOutOfRange == 128u);
        CHECK(h.countOverCap == 128u);
        CHECK(h.weightWithoutCount == 128u);
        CHECK(h.bad == 768u);
        CHECK(h.firstBad == 1u);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
