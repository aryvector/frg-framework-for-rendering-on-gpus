// Lesson 144 · Low-discrepancy sequences: points that cover the square more evenly than chance
#include "GpuKit.hpp"
#include "Test144Spirv.hpp"
#include "TestSupport.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <PathTracing/LowDiscrepancy.hpp>
#include <Pipelines/Pipeline.hpp>
#include <PathTracing/Random.hpp>

#include <cmath>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;
using namespace FRG::Pipelines;
using namespace FRG::PathTracing;

namespace
{
constexpr double kQuarterDisc = 3.14159265358979 / 4.0;
double Frac(uint32_t bits) { return bits / 4294967296.0; }
std::vector<Point2> Sobol(uint32_t n, bool scramble, uint32_t sx = 0u, uint32_t sy = 0u)
{
    std::vector<Point2> p;
    for (uint32_t i = 0; i < n; ++i)
        p.push_back(scramble ? ScrambledSobol(i, sx, sy) : Point2{ToUnitFloat(SobolDimension0(i)), ToUnitFloat(SobolDimension1(i))});
    return p;
}
double QuarterDisc(const std::vector<Point2>& p)
{
    double inside = 0.0;
    for (const Point2& q : p) inside += double(q[0]) * q[0] + double(q[1]) * q[1] < 1.0;
    return inside / double(p.size());
}
} // namespace

TEST_SUITE("L144") {

FRG_TEST("Bits reversed, end to end",
         "The Sobol sequence's first dimension is the index read backwards in binary: 1 becomes one half, 2 a quarter, 3 three quarters.",
         "Swap the halves, the bytes in each half, the nibbles, the pairs and the single bits, in any order; or loop over the 32 bits.")
{
    CHECK(ReverseBits(1u) == 0x80000000u);
    CHECK(ReverseBits(0xFu) == 0xF0000000u);
    CHECK(ReverseBits(0x12345678u) == 0x1E6A2C48u);
    CHECK(ReverseBits(ReverseBits(0xDEADBEEFu)) == 0xDEADBEEFu);
}

FRG_TEST("The first points of the Sobol sequence",
         "Dimension 0: 0, 1/2, 1/4, 3/4, 1/8, 5/8, 3/8, 7/8. Dimension 1: 0, 1/2, 3/4, 1/4, 5/8, 1/8, 3/8, 7/8. Each new point "
         "falls in a cell of the finer grids that the ones before it left empty.",
         "Dimension 1: for each set bit of i, XOR in v; v starts at 1 << 31 and becomes v ^ (v >> 1) at every bit.")
{
    const double d0[8] = {0, 0.5, 0.25, 0.75, 0.125, 0.625, 0.375, 0.875}, d1[8] = {0, 0.5, 0.75, 0.25, 0.625, 0.125, 0.375, 0.875};
    for (uint32_t i = 0; i < 8u; ++i) {
        CHECK(Frac(SobolDimension0(i)) == d0[i]);
        CHECK(Frac(SobolDimension1(i)) == d1[i]);
    }
}

FRG_TEST("Every power-of-two prefix is stratified",
         "16 Sobol points put exactly one point in every cell of the 16 x 1, 8 x 2, 4 x 4, 2 x 8 and 1 x 16 grids, and 256 do "
         "the same for all nine grids of 256 cells. Sixteen random points almost never do: this test's own do not.",
         "IsStratified: for each a from 0 to k, 2^a columns by 2^(k - a) rows, every cell holding one point.")
{
    CHECK(IsStratified(Sobol(16u, false)));
    CHECK(IsStratified(Sobol(256u, false)));
    Rng rng{PcgHash(115u)};
    std::vector<Point2> random;
    for (int i = 0; i < 16; ++i) random.push_back({NextFloat(rng), NextFloat(rng)});
    CHECK_FALSE(IsStratified(random));
    CHECK_FALSE(IsStratified(Sobol(12u, false)));            // 12 is not a power of two
    CHECK_FALSE(IsStratified(std::vector<Point2>{}));        // nor is 0: no points stratify nothing
    const std::vector<Point2> clumped(4, Point2{0.1f, 0.1f});
    CHECK_FALSE(IsStratified(clumped));
    // A regular 4 x 4 grid is stratified as squares and nothing else: its 16 x 1 grid has only 4 columns in use.
    std::vector<Point2> grid;
    for (int j = 0; j < 4; ++j) for (int i = 0; i < 4; ++i) grid.push_back({(i + 0.5f) / 4.0f, (j + 0.5f) / 4.0f});
    CHECK_FALSE(IsStratified(grid));
    // Sixteen Sobol points with one moved: into the sixteenth-wide column of another point in its own eighth-wide column.
    // Every coarser grid is unchanged; only the 16 x 1 grid has a cell with two points in it: one collision, in one grid.
    std::vector<Point2> nearly = Sobol(16u, false);
    bool moved = false;
    for (size_t i = 0; i < nearly.size() && !moved; ++i)
        for (size_t j = i + 1; j < nearly.size() && !moved; ++j)
            if (int(nearly[i][0] * 8.0f) == int(nearly[j][0] * 8.0f)) { nearly[j][0] = nearly[i][0]; moved = true; }
    CHECK(moved);
    CHECK_FALSE(IsStratified(nearly));
}

FRG_TEST("Owen scrambling keeps the strata",
         "Whether a bit flips depends only on the bits above it: fractions that agree in their top bits still agree after "
         "scrambling, in scrambled form. So a stratified set stays stratified, and every seed gives a new set just as even.",
         "Reverse the bits, add the seed, XOR in x times each even constant, reverse back. Even constants only move bits upwards.")
{
    for (uint32_t base = 0; base < 256u; ++base) {
        const uint32_t top = OwenScramble(base << 24, 0x1234567u) & 0xFF000000u;
        for (uint32_t low : {1u, 0x7777u, 0x00FFFFFFu})
            CHECK((OwenScramble((base << 24) | low, 0x1234567u) & 0xFF000000u) == top);
    }
    CHECK(IsStratified(Sobol(16u, true, 11u, 22u)));
    CHECK(IsStratified(Sobol(256u, true, 0xC0FFEEu, 0xBADF00Du)));
    CHECK(Sobol(16u, true, 11u, 22u) != Sobol(16u, true, 33u, 44u));
}

FRG_TEST("Owen scrambling is one-to-one",
         "A scramble that sent two fractions to one would put two points where the sequence had one: it must be a permutation.",
         "Each step can be undone: adding the seed, XOR with x times an even constant, reversing the bits.")
{
    std::vector<uint32_t> out;
    for (uint32_t i = 0; i < (1u << 16); ++i) out.push_back(OwenScramble(i << 16, 99u));
    CHECK(CountRepeatedSeeds(out) == 0u);
}

FRG_TEST("A scrambled point is each dimension scrambled with its own seed",
         "x is dimension 0 scrambled with seedX, y dimension 1 scrambled with seedY, each made a float by ToUnitFloat. One "
         "seed for both would scramble x and y alike, where the shader gives each its own.",
         "ScrambledSobol: {ToUnitFloat(OwenScramble(SobolDimension0(i), seedX)), ToUnitFloat(OwenScramble(SobolDimension1(i), "
         "seedY))}.")
{
    for (uint32_t i = 0; i < 16u; ++i) {
        const Point2 p = ScrambledSobol(i, 11u, 22u);
        CHECK(p[0] == ToUnitFloat(OwenScramble(SobolDimension0(i), 11u)));
        CHECK(p[1] == ToUnitFloat(OwenScramble(SobolDimension1(i), 22u)));
    }
}

FRG_TEST("Unscrambled, every pixel makes the same error",
         "Sixteen Sobol points put 13 of 16 inside the quarter disc, 0.8125 against 0.7854, in every pixel that uses them. No "
         "noise, and every pixel wrong by the same amount: the error has become a pattern.",
         "Nothing to write: the unscrambled points are the same everywhere, so their error is too.")
{
    CHECK(QuarterDisc(Sobol(16u, false)) == 0.8125);
}

FRG_TEST("At 256 points, scrambled Sobol errs less than half as much as random",
         "The quarter disc's area from 256 points, over 64 pixels' worth of seeds: random points err by 0.028 (root mean square), "
         "scrambled Sobol points by 0.0066: Monte Carlo's 1 / sqrt(N) against about N^(-3/4).",
         "PcgHash of the pixel for each dimension's seed; ScrambledSobol for the points.")
{
    double sobolErr = 0.0, randomErr = 0.0;
    for (uint32_t pixel = 0; pixel < 64u; ++pixel) {
        const double s = QuarterDisc(Sobol(256u, true, PcgHash(2u * pixel + 1u), PcgHash(2u * pixel + 2u)));
        Rng rng = PixelRng(pixel, 0u, 64u, 0u);
        std::vector<Point2> random;
        for (int i = 0; i < 256; ++i) random.push_back({NextFloat(rng), NextFloat(rng)});
        const double r = QuarterDisc(random);
        sobolErr += (s - kQuarterDisc) * (s - kQuarterDisc);
        randomErr += (r - kQuarterDisc) * (r - kQuarterDisc);
    }
    sobolErr = std::sqrt(sobolErr / 64.0); randomErr = std::sqrt(randomErr / 64.0);
    MESSAGE("rms error over 64 pixels at 256 points: scrambled Sobol " << sobolErr << ", random " << randomErr);
    CHECK(sobolErr < 0.012);
    CHECK(randomErr > 0.017);
    CHECK(sobolErr < randomErr / 2.0);
}

// ------------------------------------------------------------------ the same points, on the GPU

FRG_TEST("The GPU's Sobol points are bit for bit what your functions predict",
         "A compute shader with the Sobol sequence and Owen scrambling in GLSL writes, for 64 pixels' seeds, the first 256 "
         "scrambled points, and the first 256 unscrambled ones: 33,280 words, every one equal to what your SobolDimension0, "
         "SobolDimension1 and OwenScramble give on the CPU. GLSL's bitfieldReverse is your ReverseBits.",
         "Only the scrambled words differ: OwenScramble's constants or its two reversals. Dimension 1 differs as well: "
         "SobolDimension1's v ^= v >> 1.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const Device& dev = kit->gpu.device;
        constexpr uint32_t kInvocations = 64u * 256u, kWords = kInvocations * 2u + 512u;
        Buffer words = FRG::Test::MakeBuffer(*kit, kWords * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostVisible);
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(dev);
        REQUIRE(layout);
        auto pipeline = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(test144::k_sobol_comp)).AddDescriptorSetLayout(*layout).Build(dev);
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
        REQUIRE(words.Invalidate());   // a no-op on HostVisible memory, which is coherent (Lesson 16)
        const auto* w = static_cast<const uint32_t*>(words.MappedData());
        int wrong = 0;
        for (uint32_t pixel = 0; pixel < 64u; ++pixel)
            for (uint32_t i = 0; i < 256u; ++i)
            {
                const uint32_t k = pixel * 256u + i;
                const uint32_t x = OwenScramble(SobolDimension0(i), PcgHash(2u * pixel + 1u));
                const uint32_t y = OwenScramble(SobolDimension1(i), PcgHash(2u * pixel + 2u));
                if (w[k * 2u] != x || w[k * 2u + 1u] != y)
                    if (++wrong <= 4)
                        MESSAGE("pixel " << pixel << ", point " << i << ": the GPU " << w[k * 2u] << ", " << w[k * 2u + 1u]
                                << "; the CPU " << x << ", " << y);
            }
        for (uint32_t i = 0; i < 256u; ++i)
            if (w[32768u + i * 2u] != SobolDimension0(i) || w[32768u + i * 2u + 1u] != SobolDimension1(i))
                if (++wrong <= 8)
                    MESSAGE("unscrambled point " << i << ": the GPU " << w[32768u + i * 2u] << ", " << w[32768u + i * 2u + 1u]
                            << "; the CPU " << SobolDimension0(i) << ", " << SobolDimension1(i));
        CHECK_MESSAGE(wrong == 0, wrong << " of 16,640 points differ");
        // The GPU's own points for one pixel, made floats as ToUnitFloat does, are stratified too.
        std::vector<Point2> gpuPoints;
        for (uint32_t i = 0; i < 256u; ++i) gpuPoints.push_back({ToUnitFloat(w[i * 2u]), ToUnitFloat(w[i * 2u + 1u])});
        CHECK(IsStratified(gpuPoints));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
