// Lesson 139 · Random numbers per pixel: a generator that never sticks, and a seed per pixel that never repeats
#include "GpuKit.hpp"
#include "Test139Spirv.hpp"
#include "TestSupport.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Pipelines/Pipeline.hpp>
#include <PathTracing/Random.hpp>

#include <cmath>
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
double Correlation(const std::vector<double>& a, const std::vector<double>& b)
{
    double ma = 0, mb = 0; const double n = double(a.size());
    for (size_t i = 0; i < a.size(); ++i) { ma += a[i]; mb += b[i]; }
    ma /= n; mb /= n;
    double sab = 0, saa = 0, sbb = 0;
    for (size_t i = 0; i < a.size(); ++i) { sab += (a[i] - ma) * (b[i] - mb); saa += (a[i] - ma) * (a[i] - ma); sbb += (b[i] - mb) * (b[i] - mb); }
    return sab / std::sqrt(saa * sbb);
}
} // namespace

TEST_SUITE("L139") {

FRG_TEST("PCG's hash is the published one",
         "Jarzynski and Olano's pcg_hash, bit for bit: the same numbers on the CPU and in every shader, so a CPU test can "
         "predict what the GPU draws.",
         "state = input × 747796405 + 2891336453; word = ((state >> ((state >> 28) + 4)) ^ state) × 277803737; (word >> 22) ^ word.")
{
    CHECK(PcgHash(0u) == 129708002u);
    CHECK(PcgHash(1u) == 2831084092u);
}

FRG_TEST("Zero is not a trap",
         "The old hash sent 0 to 0, so a state of 0 stayed 0: without the constant in its seed, Lesson 136 measured pixel "
         "(0, 0) black. PCG's step from 0 goes to 2891336453, and the stream moves on.",
         "The LCG step adds 2891336453: it has no fixed point.")
{
    CHECK(PcgHash(0u) != 0u);
    Rng rng{0u};
    CHECK(NextUint(rng) == 129708002u);
    CHECK(NextUint(rng) == 582399676u);
    CHECK(NextUint(rng) == 1006035121u);
    CHECK(rng.state != 0u);
}

FRG_TEST("The hash never sends two inputs to one output",
         "A permutation of 32 bits: distinct inputs, distinct outputs. That is what makes one seed per pixel possible.",
         "An LCG step with an odd multiplier and PCG's output permutation are each one-to-one; so are the two together.")
{
    std::vector<uint32_t> out(1u << 20);
    for (uint32_t i = 0; i < out.size(); ++i) out[i] = PcgHash(i);
    CHECK(CountRepeatedSeeds(out) == 0u);
}

FRG_TEST("A float in [0, 1), never 1",
         "0xFFFFFFFF / 2³² rounds to exactly 1.0 in float, and so do the 127 patterns below it: a u of 1 makes log(1 − u) "
         "infinite and a bin index u × n one past the end, once in about 34 million draws.",
         "Keep the top 24 bits, a float's precision, and scale by 2⁻²⁴.")
{
    CHECK(ToUnitFloat(0xFFFFFFFFu) < 1.0f);
    CHECK(ToUnitFloat(0xFFFFFFFFu) == 0.99999994f);   // 1 - 2^-24, exactly
    CHECK(ToUnitFloat(0u) == 0.0f);
    CHECK(ToUnitFloat(0x80000000u) == 0.5f);
}

FRG_TEST("A pixel's stream is the formula the shaders use",
         "The GPU computes PixelRng too, in GLSL, and a CPU test can only predict what it draws if both use the same formula "
         "bit for bit. (Measured, for the record: seeding with the pixel index unhashed shows no correlation between "
         "neighbours either: PCG's output permutation hides it. The hash is the contract, not a fix.)",
         "PcgHash((y × width + x) ^ PcgHash(frame)): pixel (3, 2) of a 100-wide image is index 203.")
{
    CHECK(PixelRng(3u, 2u, 100u, 5u).state == PcgHash(203u ^ PcgHash(5u)));
    CHECK(PixelRng(3u, 2u, 100u, 5u).state == 2903713529u);
}

FRG_TEST("Every pixel of a 4K frame gets its own stream",
         "Two pixels with one seed draw the same numbers: their noise is one noise. The pixel index is unique in a frame, "
         "and XOR with a constant and PcgHash keep it unique.",
         "PcgHash(pixel index ^ PcgHash(frame)).")
{
    const uint32_t w = 3840u, h = 2160u;
    std::vector<uint32_t> seeds; seeds.reserve(size_t(w) * h);
    for (uint32_t y = 0; y < h; ++y) for (uint32_t x = 0; x < w; ++x) seeds.push_back(PixelRng(x, y, w, 7u).state);
    CHECK(CountRepeatedSeeds(seeds) == 0u);
}

FRG_TEST("The old seed repeated one pixel in twenty",
         "The measurement shaders of Lessons 134 to 138 seeded with x × 9781 ^ y × 6271 ^ 0x9E3779B9, the input of "
         "their hash. At 1920 × 1080 that gives 99,397 pixels a seed another pixel already has: measured, not guessed. This test keeps the number honest.",
         "CountRepeatedSeeds: sort, then count each seed equal to the one before.")
{
    std::vector<uint32_t> seeds; seeds.reserve(1920u * 1080u);
    for (uint32_t y = 0; y < 1080u; ++y) for (uint32_t x = 0; x < 1920u; ++x) seeds.push_back(x * 9781u ^ y * 6271u ^ 0x9E3779B9u);
    CHECK(CountRepeatedSeeds(seeds) == 99397u);
    const std::vector<uint32_t> three{5u, 5u, 5u};
    CHECK(CountRepeatedSeeds(three) == 2u);
    const std::vector<uint32_t> one{5u};
    CHECK(CountRepeatedSeeds(one) == 0u);
}

FRG_TEST("The numbers are evenly spread",
         "A million draws into 64 bins: each should hold about 15,625. The chi-square sum over the bins is about 63 when they "
         "are uniform; a generator with a lean shows hundreds.",
         "Nothing more to write: this is the stream you built.")
{
    Rng rng{PcgHash(12345u)};
    std::vector<double> bins(64, 0.0);
    int outside = 0;
    for (int i = 0; i < 1000000; ++i)
    {
        const float u = NextFloat(rng);
        if (u >= 0.0f && u < 1.0f) bins[size_t(u * 64.0f)] += 1.0;
        else ++outside;   // counted, never written: a bin of 64 or more would be past the end
    }
    CHECK_MESSAGE(outside == 0, outside << " of a million draws outside [0, 1)");
    double chi = 0.0;
    for (double c : bins) chi += (c - 15625.0) * (c - 15625.0) / 15625.0;
    CHECK(chi < 110.0);
}

FRG_TEST("Draws, neighbours and frames are independent",
         "σ / √N assumes independent samples. Consecutive draws in a stream, the first draws of neighbouring pixels, and the "
         "same pixel's first draw in two frames must not move together: each correlation within 0.01 of zero.",
         "Neighbours differ by 1 in the index, frames by the frame's hash; PcgHash scrambles both.")
{
    Rng rng{PcgHash(99u)};
    std::vector<double> a(200000), b(200000), c(200000);
    for (size_t i = 0; i < a.size(); ++i) { a[i] = NextFloat(rng); b[i] = NextFloat(rng); }
    CHECK(std::fabs(Correlation(a, b)) < 0.01);
    for (uint32_t i = 0; i < 200000u; ++i) { Rng p = PixelRng(i % 1000u, i / 1000u, 1000u, 0u); a[i] = NextFloat(p); }
    std::vector<double> right(a.begin() + 1, a.end()), left(a.begin(), a.end() - 1);
    CHECK(std::fabs(Correlation(left, right)) < 0.01);
    for (uint32_t i = 0; i < 200000u; ++i) { Rng p = PixelRng(i % 1000u, i / 1000u, 1000u, 1u); c[i] = NextFloat(p); }
    CHECK(std::fabs(Correlation(a, c)) < 0.01);
}

// ------------------------------------------------------------------ the same numbers, on the GPU

FRG_TEST("The GPU's PCG draws bit for bit what PixelRng and NextUint predict",
         "A compute shader with PCG in GLSL writes, for every pixel of a 64 x 64 image in frames 0 to 2, the pixel's seed "
         "and its first two numbers: 36,864 words, every one equal to what your PixelRng and NextUint give on the CPU. "
         "Integer arithmetic in 32 bits wraps the same way on both, so not one bit may differ.",
         "A different first word: PixelRng's formula or PcgHash's constants. The same seed and different numbers: NextUint's "
         "step or its output permutation.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const Device& dev = kit->gpu.device;
        constexpr uint32_t kInvocations = 3u * 4096u;
        Buffer words = FRG::Test::MakeBuffer(*kit, kInvocations * 3u * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostVisible);
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(dev);
        REQUIRE(layout);
        auto pipeline = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(test139::k_pcg_comp)).AddDescriptorSetLayout(*layout).Build(dev);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        auto sets = DescriptorAllocatorBuilder().SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(dev);
        REQUIRE(sets);
        auto set = sets->Allocate(*layout);
        REQUIRE(set);
        DescriptorWriter().WriteBuffer(0u, words.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(dev, *set);
        FRG::Test::Run(*kit, [&](VkCommandBuffer c) {
            pipeline->Bind(c);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline->Layout(), 0u, 1u, &*set, 0u, nullptr);
            vkCmdDispatch(c, kInvocations / 64u, 1u, 1u);
            VkMemoryBarrier2 mb{};
            mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
            mb.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT; mb.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
            mb.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT; mb.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
            VkDependencyInfo di{};
            di.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; di.memoryBarrierCount = 1u; di.pMemoryBarriers = &mb;
            vkCmdPipelineBarrier2(c, &di);
        });
        const auto* w = static_cast<const uint32_t*>(words.MappedData());
        int wrong = 0;
        for (uint32_t frame = 0; frame < 3u; ++frame)
            for (uint32_t y = 0; y < 64u; ++y)
                for (uint32_t x = 0; x < 64u; ++x)
                {
                    const uint32_t i = frame * 4096u + y * 64u + x;
                    Rng rng = PixelRng(x, y, 64u, frame);
                    const uint32_t seed = rng.state, first = NextUint(rng), second = NextUint(rng);
                    if (w[i * 3u] != seed || w[i * 3u + 1u] != first || w[i * 3u + 2u] != second)
                    {
                        if (++wrong <= 4)
                            MESSAGE("pixel (" << x << ", " << y << ") of frame " << frame << ": the GPU " << w[i * 3u] << ", "
                                    << w[i * 3u + 1u] << ", " << w[i * 3u + 2u] << "; the CPU " << seed << ", " << first << ", " << second);
                    }
                }
        CHECK_MESSAGE(wrong == 0, wrong << " of 12,288 pixels and frames differ");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// Last in the file on purpose: a loop to size() - 1 reads far past the end of an empty span and crashes, which ends
// the run; here no test of this lesson is left to lose.
FRG_TEST("No seeds, no repeats",
         "An empty frame has no seeds and so no repeats: 0. A loop written to size() - 1 wraps to 2^64 - 1 on an empty span "
         "and reads far past its end.",
         "Start the loop at 1, comparing each seed with the one before: with no seeds it does not run.")
{
    CHECK(CountRepeatedSeeds(std::span<const uint32_t>{}) == 0u);
}

} // TEST_SUITE
