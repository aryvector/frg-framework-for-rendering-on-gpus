// Lesson 151, the denoiser pass: blur the noise, not the picture
#include "GpuKit.hpp"
#include "Test151Spirv.hpp"
#include "TestSupport.hpp"
#include <Descriptors/DescriptorSetLayout.hpp>
#include <PathTracing/Denoiser.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Pipelines/Pipeline.hpp>
#include <PathTracing/Random.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <vector>

using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Descriptors;
using namespace FRG::Pipelines;
using namespace FRG::RayTracing;
using namespace FRG::PathTracing;

namespace
{
struct Image { uint32_t w, h; std::vector<float> v, depth, gradient; std::vector<Vec3> normal; };
Image Flat(uint32_t w, uint32_t h, float value)
{
    Image im{w, h, std::vector<float>(size_t(w) * h, value), std::vector<float>(size_t(w) * h, 1.0f), std::vector<float>(size_t(w) * h, 0.0f),
             std::vector<Vec3>(size_t(w) * h, Vec3{0.0f, 1.0f, 0.0f})};
    return im;
}
DenoiserGuides Guides(const Image& im) { return DenoiserGuides{im.depth, im.normal, im.gradient, 1.0f, 128.0f}; }
} // namespace

TEST_SUITE("L151") {

FRG_TEST("The gaps double: five passes reach 125 pixels",
         "1, 2, 4, 8, 16: each pass's 5 taps span 4 gaps, and together five passes reach 4 x (1 + 2 + 4 + 8 + 16) + 1 = 125 pixels across.",
         "1 << iteration.")
{
    for (uint32_t i = 0; i < 5u; ++i) CHECK(ATrousStepWidth(i) == (1u << i));
}

FRG_TEST("The B3-spline kernel sums to one",
         "Its centre is (3/8)^2 = 0.140625, its corners (1/16)^2 = 1/256; the 25 weights sum to exactly 1, so a flat image stays flat.",
         "The product of the two 1D taps; 0 beyond two steps.")
{
    CHECK(ATrousWeight(0, 0) == doctest::Approx(0.140625f));
    CHECK(ATrousWeight(2, -2) == doctest::Approx(1.0f / 256.0f));
    CHECK(ATrousWeight(3, 0) == 0.0f);
    float sum = 0.0f;
    for (int dy = -2; dy <= 2; ++dy) for (int dx = -2; dx <= 2; ++dx) sum += ATrousWeight(dx, dy);
    CHECK(sum == doctest::Approx(1.0f));
}

FRG_TEST("Depth decides what is an edge",
         "The same depth counts fully. On a flat surface, no change across the screen, any real jump is an edge: weight near 0. On a "
         "slope, a change that matches the slope is not: exactly the expected change gives 1 / e at sigma 1, whichever way the slope goes, and "
         "1 / sqrt(e) at sigma 2.",
         "exp(-|depthP - depthQ| / (sigma x max(|gradient| x distance, 1e-4))).")
{
    CHECK(DepthWeight(2.0f, 2.0f, 0.0f, 3.0f, 1.0f) == doctest::Approx(1.0f));
    CHECK(DepthWeight(1.0f, 1.3f, 0.0f, 3.0f, 1.0f) < 1e-6f);
    CHECK(DepthWeight(1.0f, 1.3f, 0.1f, 3.0f, 1.0f) == doctest::Approx(std::exp(-1.0f)).epsilon(1e-4));
    // A slope going the other way is as much a slope; a larger sigma forgives more: at sigma 2, 1 / sqrt(e).
    CHECK(DepthWeight(1.0f, 1.3f, -0.1f, 3.0f, 1.0f) == doctest::Approx(std::exp(-1.0f)).epsilon(1e-4));
    CHECK(DepthWeight(1.0f, 1.3f, 0.1f, 3.0f, 2.0f) == doctest::Approx(std::exp(-0.5f)).epsilon(1e-4));
}

FRG_TEST("Normals decide which surfaces share light",
         "Facing the same way: 1. At 60 degrees with sigma 1: cos 60 degrees, 0.5; 8 degrees apart with sigma 128, 0.286. At right "
         "angles, or facing away: 0: max(0, dot), not an absolute value, or a surface would borrow light from its back.",
         "max(0, nP . nQ) to the power sigma.")
{
    const Vec3 up{0.0f, 1.0f, 0.0f};
    CHECK(NormalWeight(up, up, 128.0f) == doctest::Approx(1.0f));
    CHECK(NormalWeight(up, Vec3{0.8660254f, 0.5f, 0.0f}, 1.0f) == doctest::Approx(0.5f).epsilon(1e-4));
    CHECK(NormalWeight(up, Vec3{1.0f, 0.0f, 0.0f}, 1.0f) == 0.0f);
    CHECK(NormalWeight(up, Vec3{0.0f, -1.0f, 0.0f}, 1.0f) == 0.0f);
    // At sigma 128, as the guides use it, 8 degrees apart already counts for 0.286: cos 8 degrees to the 128th.
    const float tilt = 8.0f * 3.14159265f / 180.0f;
    CHECK(NormalWeight(up, Vec3{std::sin(tilt), std::cos(tilt), 0.0f}, 128.0f) == doctest::Approx(0.2860f).epsilon(1e-3));
}

FRG_TEST("A flat image passes through unchanged, to the border",
         "Taps that fall outside the image are skipped and the rest renormalised: a corner pixel averages only what exists, and a constant "
         "stays that constant everywhere, with or without guides. Skipped, not clamped: the left end of the ramp 0, 1, 2, ... averages "
         "0, 1 and 2 to 6/11; clamped to the edge it would count 0 three times and come out 0.375. Each image sits in the middle of a "
         "longer buffer of NaN, so a tap outside the image, read as an index, comes out NaN.",
         "Divide by the sum of the weights actually used, not by 1; skip a tap outside the image before it is used as an index.")
{
    const float nan = std::numeric_limits<float>::quiet_NaN();
    constexpr size_t pad = 512u;   // more than the farthest tap outside: 2 x 8 rows of 20, and 16 more
    const Image im = Flat(20u, 12u, 0.42f);
    const size_t n = im.v.size();
    std::vector<float> v(pad + n + pad, nan), depth(pad + n + pad, nan), gradient(pad + n + pad, nan);
    std::vector<Vec3> normal(pad + n + pad, Vec3{nan, nan, nan});
    std::copy(im.v.begin(), im.v.end(), v.begin() + pad);
    std::copy(im.depth.begin(), im.depth.end(), depth.begin() + pad);
    std::copy(im.gradient.begin(), im.gradient.end(), gradient.begin() + pad);
    std::copy(im.normal.begin(), im.normal.end(), normal.begin() + pad);
    const std::span<const float> in(v.data() + pad, n);
    const DenoiserGuides g{std::span<const float>(depth.data() + pad, n), std::span<const Vec3>(normal.data() + pad, n),
                           std::span<const float>(gradient.data() + pad, n), 1.0f, 128.0f};
    std::vector<float> out(n);
    for (uint32_t it = 0; it < 4u; ++it) {
        ATrousIteration(in, out, im.w, im.h, it, nullptr);
        for (float o : out) CHECK(o == doctest::Approx(0.42f));
        ATrousIteration(in, out, im.w, im.h, it, &g);
        for (float o : out) CHECK(o == doctest::Approx(0.42f));
    }
    // A ramp one row high: at its left end only the taps at 0, 1 and 2 exist, weighed 3/8, 1/4 and 1/16.
    std::vector<float> ramp(pad + 8u + pad, nan), rampOut(8u);
    for (uint32_t x = 0; x < 8u; ++x) ramp[pad + x] = float(x);
    ATrousIteration(std::span<const float>(ramp.data() + pad, 8u), rampOut, 8u, 1u, 0u, nullptr);
    CHECK(rampOut[0] == doctest::Approx(6.0f / 11.0f));
    CHECK(rampOut[7] == doctest::Approx(7.0f - 6.0f / 11.0f));
}

FRG_TEST("One pass cuts independent noise to 0.273 of its spread",
         "The variance of a weighted sum of independent samples is the sum of w^2 times theirs: (the 1D taps' sum of w^2)^2 = 0.2734^2 = 0.0748. Measured away from the "
         "border, on 256 x 256 pixels of unit noise, within 5%.",
         "Nothing more to write: this is the kernel doing what the arithmetic says.")
{
    const uint32_t n = 256u; std::vector<float> in(n * n), out(n * n);
    Rng rng{PcgHash(122u)};
    for (float& v : in) v = (NextFloat(rng) - 0.5f) * std::sqrt(12.0f);          // mean 0, variance 1
    ATrousIteration(in, out, n, n, 0u, nullptr);
    double s = 0, q = 0; int c = 0;
    for (uint32_t y = 4; y < n - 4; ++y) for (uint32_t x = 4; x < n - 4; ++x) { const double v = out[y * n + x]; s += v; q += v * v; ++c; }
    const double var = q / c - (s / c) * (s / c);
    const double expected = 0.2734375 * 0.2734375;
    CHECK(std::fabs(var - expected) <= 0.05 * expected);        // within 5% of it
}

FRG_TEST("Guides stop the blur at an edge",
         "A step: value 0 at depth 1 on the left, value 1 at depth 2 on the right, both flat. Unguided, the pixels beside the edge blur towards "
         "each other. Guided by depth, each side averages only itself and stays 0 and 1, to within a millionth or two.",
         "Multiply each tap's kernel weight by DepthWeight x NormalWeight when guides are given.")
{
    Image im = Flat(16u, 8u, 0.0f);
    for (uint32_t y = 0; y < im.h; ++y) for (uint32_t x = 8; x < im.w; ++x) { im.v[y * im.w + x] = 1.0f; im.depth[y * im.w + x] = 2.0f; }
    std::vector<float> out(im.v.size());
    ATrousIteration(im.v, out, im.w, im.h, 1u, nullptr);
    CHECK(out[3 * im.w + 7] > 0.1f);
    CHECK(out[3 * im.w + 8] < 0.9f);
    const DenoiserGuides g = Guides(im);
    ATrousIteration(im.v, out, im.w, im.h, 1u, &g);
    CHECK(out[3 * im.w + 7] == doctest::Approx(0.0f).epsilon(1e-6));
    CHECK(out[3 * im.w + 8] == doctest::Approx(1.0f).epsilon(1e-6));
}

FRG_TEST("What a denoiser's images cost",
         "Two ping-pong images and a history, RGBA16F; moments RG32F; a history length R16; depth and a packed normal: 42 bytes a pixel, "
         "87 MB at 1080p, before the path tracer's own buffers.",
         "Per pixel: 16 + 8 + 8 + 2 + 8; every size in 64 bits; at most 8 passes.")
{
    const DenoiserPlan d = PlanDenoiser({1920u, 1080u}, 5u);
    CHECK(d.extent.width == 1920u);
    CHECK(d.extent.height == 1080u);
    CHECK(d.pingPongBytes == 33177600ull);
    CHECK(d.totalBytes == 87091200ull);
    CHECK(d.stepWidths[4] == 16u);
    CHECK(d.stepWidths[5] == 0u);
    CHECK(PlanDenoiser({1920u, 1080u}, 12u).iterations == 8u);
    CHECK(PlanDenoiser({65536u, 65536u}, 5u).totalBytes == 180388626432ull);
}

// ------------------------------------------------------------------ the same pass on the GPU

FRG_TEST("The GPU's guided pass agrees with yours",
         "A compute shader runs one guided pass, gap 2, over a 32 x 16 image of noise with everything the guides can do in it: a "
         "jump in depth from 1 to 2 halfway across, a slope of 0.05 a pixel on the right, and the bottom four rows' normals "
         "tilted 8 degrees. Every pixel must agree with your ATrousIteration within 0.0001 of its value: a GPU's exp and pow "
         "need not be correctly rounded, so the last bits may differ, but no more.",
         "A pixel off by more: a weight the GPU applies and yours does not, or the other way round. Check the distance given "
         "to DepthWeight, |(dx, dy)| x step, and that the gradient is the centre pixel's.")
{
    FRG_REQUIRE_GPU();
    constexpr uint32_t w = 32u, h = 16u, n = w * h;
    std::vector<float> colour(n), depth(n), gradient(n);
    std::vector<Vec3> normal(n);
    Rng rng{PcgHash(151u)};
    const float tilt = 8.0f * 3.14159265f / 180.0f;
    for (uint32_t y = 0; y < h; ++y)
        for (uint32_t x = 0; x < w; ++x)
        {
            const uint32_t i = y * w + x;
            colour[i] = NextFloat(rng);
            depth[i] = x < 16u ? 1.0f : 2.0f + 0.05f * float(x - 16u);
            gradient[i] = x < 16u ? 0.0f : 0.05f;
            normal[i] = y < 12u ? Vec3{0.0f, 1.0f, 0.0f} : Vec3{std::sin(tilt), std::cos(tilt), 0.0f};
        }
    const DenoiserGuides guides{depth, normal, gradient, 1.0f, 128.0f};
    std::vector<float> mine(n);
    ATrousIteration(colour, mine, w, h, 1u, &guides);
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const Device& dev = kit->gpu.device;
        Buffer data = FRG::Test::MakeBuffer(*kit, 7u * n * sizeof(float), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostVisible);
        auto* v = static_cast<float*>(data.MappedData());
        std::memcpy(v, colour.data(), n * sizeof(float));
        std::memcpy(v + n, depth.data(), n * sizeof(float));
        std::memcpy(v + 2u * n, gradient.data(), n * sizeof(float));
        for (uint32_t i = 0; i < n; ++i)
            for (uint32_t k = 0; k < 3u; ++k) v[3u * n + 3u * i + k] = normal[i][k];
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(dev);
        REQUIRE(layout);
        auto pipeline = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(test151::k_atrous_comp)).AddDescriptorSetLayout(*layout)
                            .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, 12u).Build(dev);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        auto sets = DescriptorAllocatorBuilder().SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(dev);
        REQUIRE(sets);
        auto set = sets->Allocate(*layout);
        REQUIRE(set);
        DescriptorWriter().WriteBuffer(0u, data.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(dev, *set);
        FRG::Test::Run(*kit, [&](VkCommandBuffer c) {
            pipeline->Bind(c);
            vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline->Layout(), 0u, 1u, &*set, 0u, nullptr);
            struct { uint32_t iteration; float sigmaDepth, sigmaNormal; } pushed{1u, 1.0f, 128.0f};
            vkCmdPushConstants(c, pipeline->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof pushed, &pushed);
            vkCmdDispatch(c, w / 8u, h / 8u, 1u);
            VkMemoryBarrier2 mb{};
            mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
            mb.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT; mb.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
            mb.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT; mb.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
            VkDependencyInfo di{};
            di.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; di.memoryBarrierCount = 1u; di.pMemoryBarriers = &mb;
            vkCmdPipelineBarrier2(c, &di);
        });
        REQUIRE(data.Invalidate());   // a no-op on HostVisible memory, which is coherent (Lesson 16)
        const float* gpu = v + 6u * n;
        int wrong = 0;
        for (uint32_t i = 0; i < n; ++i)
            if (std::fabs(gpu[i] - mine[i]) > 1e-4f * std::fabs(mine[i]) + 1e-6f)
                if (++wrong <= 4)
                    MESSAGE("pixel (" << i % w << ", " << i / w << "): the GPU " << gpu[i] << ", yours " << mine[i]);
        CHECK_MESSAGE(wrong == 0, wrong << " of 512 pixels differ");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
