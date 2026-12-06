// Lesson 138 · Accumulation buffers: keep the average, and know when to throw it away
#include "GpuKit.hpp"
#include "Test138Spirv.hpp"
#include "TestSupport.hpp"
#include <PathTracing/Accumulation.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Pipelines/Pipeline.hpp>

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
AccumulationKey Key()
{
    AccumulationKey k;
    for (int i = 0; i < 16; ++i) k.viewProjection[i] = float(i % 5 == 0);
    k.sceneVersion = 7u; k.extent = {1920u, 1080u}; k.maxBounces = 4u;
    return k;
}
// The shader's numbers, on the CPU: a value in [0, 1) from the value's index and the frame's.
uint32_t Hash(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x;
}
double Drawn(uint32_t i, uint32_t frame) { return double(Hash(i * 9781u ^ frame * 26699u ^ 0x9E3779B9u) >> 8) / 16777216.0; }
} // namespace

TEST_SUITE("L138") {

FRG_TEST("An unchanged frame keeps the average",
         "Nothing that decides the picture has changed, so everything accumulated so far is still a sample of it.",
         "Every field equal: the matrix, the scene version, the size, the bounce count.")
{
    CHECK(AccumulationStillValid(Key(), Key()));
}

FRG_TEST("Anything that changes the picture throws the average away",
         "A camera moved by one thousandth, a scene edited, a window resized in either direction, a bounce more: the average "
         "so far is of a "
         "different image, and keeping it smears the old picture into the new one: the ghost that follows a moving camera.",
         "Compare every field; one difference is enough.")
{
    AccumulationKey moved = Key(); moved.viewProjection[12] += 0.001f;
    AccumulationKey edited = Key(); edited.sceneVersion += 1u;
    AccumulationKey resized = Key(); resized.extent.width = 1280u;
    AccumulationKey shorter = Key(); shorter.extent.height = 720u;    // the height alone: a window made shorter
    AccumulationKey deeper = Key(); deeper.maxBounces = 5u;
    CHECK_FALSE(AccumulationStillValid(Key(), moved));
    CHECK_FALSE(AccumulationStillValid(Key(), edited));
    CHECK_FALSE(AccumulationStillValid(Key(), resized));
    CHECK_FALSE(AccumulationStillValid(Key(), shorter));
    CHECK_FALSE(AccumulationStillValid(Key(), deeper));
}

FRG_TEST("The first frame replaces whatever the buffer held",
         "An accumulation image starts as garbage, or as the last scene's average. The first frame is a reset with weight "
         "1, and an app that assigns the frame on a reset keeps none of it: blended instead, a NaN would survive, "
         "an infinity become NaN and a huge old value swallow the frame.",
         "Nothing accumulated yet is a reset: weight = samples / (0 + samples) = 1.")
{
    AccumulationState state;
    const AccumulationStep step = NextAccumulationFrame(state, Key(), 4u);
    CHECK(step.reset);
    CHECK(step.frame == 0u);
    CHECK(step.weight == 1.0f);
    CHECK(Accumulate({123.0f, -4.0f, 9.0f}, {0.5f, 0.25f, 1.0f}, step.weight) == Vec3{0.5f, 0.25f, 1.0f});
    // Even when the picture's key happens to equal the empty state's own, a default camera, version 0, no size yet:
    // nothing has been accumulated, so it is a reset, and the app must know to replace what the image holds.
    AccumulationState fresh;
    CHECK(NextAccumulationFrame(fresh, AccumulationKey{}, 4u).reset);
}

FRG_TEST("Equal frames get 1, 1/2, 1/3: the running mean",
         "The kth frame's share of a plain average of k frames is 1/k. With those weights the running update gives exactly "
         "the mean of everything so far.",
         "weight = samplesPerFrame / (samples so far + samplesPerFrame).")
{
    AccumulationState state;
    float w[4];
    for (int i = 0; i < 4; ++i) w[i] = NextAccumulationFrame(state, Key(), 4u).weight;
    CHECK(w[0] == 1.0f);
    CHECK(w[1] == doctest::Approx(0.5f));
    CHECK(w[2] == doctest::Approx(1.0f / 3.0f));
    CHECK(w[3] == doctest::Approx(0.25f));
    CHECK(state.frames == 4u);
    CHECK(state.samples == 16u);
    Vec3 average{};
    const float frames[4] = {1.0f, 2.0f, 3.0f, 4.0f};
    for (int i = 0; i < 4; ++i) average = Accumulate(average, {frames[i], frames[i], frames[i]}, w[i]);
    CHECK(average[0] == doctest::Approx(2.5f));
}

FRG_TEST("A frame with more samples counts for more",
         "Raise the samples per frame from 4 to 12 and the new frame holds three times the information of the old one. "
         "Weighting by frames would give it half the average; weighting by samples gives it three quarters, its true share.",
         "Count samples, not frames: 12 / (4 + 12) = 0.75.")
{
    AccumulationState state;
    CHECK(NextAccumulationFrame(state, Key(), 4u).weight == 1.0f);
    const AccumulationStep second = NextAccumulationFrame(state, Key(), 12u);
    CHECK_FALSE(second.reset);
    CHECK(second.weight == doctest::Approx(0.75f));
    Vec3 average = Accumulate({}, {1.0f, 1.0f, 1.0f}, 1.0f);
    average = Accumulate(average, {5.0f, 5.0f, 5.0f}, second.weight);
    CHECK(average[0] == doctest::Approx((4.0f * 1.0f + 12.0f * 5.0f) / 16.0f));
}

FRG_TEST("A changed picture starts the count again",
         "After a reset the new picture's first frame is frame 0 again, weight 1, and the state remembers the new key, so "
         "the frame after it accumulates normally.",
         "On a reset: frames and samples to 0, key to the new one; then the usual weight.")
{
    AccumulationState state;
    for (int i = 0; i < 5; ++i) (void)NextAccumulationFrame(state, Key(), 4u);
    AccumulationKey moved = Key(); moved.sceneVersion = 8u;
    const AccumulationStep step = NextAccumulationFrame(state, moved, 4u);
    CHECK(step.reset);
    CHECK(step.frame == 0u);
    CHECK(step.weight == 1.0f);
    CHECK(state.frames == 1u);
    CHECK(state.samples == 4u);
    const AccumulationStep next = NextAccumulationFrame(state, moved, 4u);
    CHECK_FALSE(next.reset);
    CHECK(next.weight == doctest::Approx(0.5f));
}

FRG_TEST("The noise after N frames is Lesson 136's law",
         "64 frames of 4 samples are 256 samples: 0.298 / 16 = 0.018625, the same as one frame of 256.",
         "σ / √(frames × samples per frame); with no frames, or no samples, there is no estimate: infinity. Return it "
         "yourself: the formula gives σ / 0, which is infinity only while σ is above 0; for σ 0 it is 0 / 0, NaN.")
{
    CHECK(ExpectedNoise(0.298, 4u, 64u) == doctest::Approx(0.018625));
    CHECK(ExpectedNoise(0.298, 256u, 1u) == doctest::Approx(0.018625));
    CHECK(std::isinf(ExpectedNoise(0.298, 4u, 0u)));
    CHECK(std::isinf(ExpectedNoise(0.0, 4u, 0u)));    // a scene with no noise at all, and no frame yet: still no estimate
    CHECK(std::isinf(ExpectedNoise(0.0, 0u, 5u)));    // five frames of no samples: nothing measured
}

FRG_TEST("The frames a target noise costs",
         "One step of 8-bit colour, 1/255, from one sample's spread of 0.298 at 4 samples a frame: (0.298 × 255)² / 4 = "
         "1443.6, so 1,444 frames: 24 seconds at 60 frames a second, for one of the easiest integrals there is.",
         "⌈(σ / target)² / samples per frame⌉, and at least one frame: a scene with no noise, σ 0, gives 0 / target, "
         "and its ceiling 0, but the picture still takes the one frame that draws it.")
{
    CHECK(FramesToReach(0.298, 4u, 1.0 / 255.0) == 1444u);
    CHECK(FramesToReach(0.298, 4u, 0.5) == 1u);
    CHECK(FramesToReach(0.0, 4u, 0.01) == 1u);
    CHECK(ExpectedNoise(0.298, 4u, FramesToReach(0.298, 4u, 0.01)) <= 0.01);
}

FRG_TEST("On an exact boundary, not one frame too many",
         "σ 0.9 at 4 samples a frame reaches 0.03 at exactly 225 frames. In floating point the ratio squared comes out "
         "225.00000000000006, and its ceiling is 226; and 0.9 / √900 comes out 0.030000000000000002, a hair above the "
         "target it equals on paper.",
         "Step back while one frame fewer already reaches the target, allowing a relative 1e-12 in that comparison.")
{
    CHECK(FramesToReach(0.9, 4u, 0.03) == 225u);
    CHECK(FramesToReach(0.9, 1u, 0.03) == 900u);
    CHECK(FramesToReach(1.8, 8u, 0.03) == 450u);
}

FRG_TEST("A moving average stops getting better",
         "Give every frame the same share α and the old frames fade out as fast as new ones come in: the noise settles at "
         "σ·√(α / (2 − α)) and stays there. At α = 0.2 that is exactly a third of one frame's noise, forever.",
         "The formula as written; α = 1 keeps only the latest frame, so its floor is the frame's own noise.")
{
    CHECK(MovingAverageNoiseFloor(0.3, 0.2) == doctest::Approx(0.1));
    CHECK(MovingAverageNoiseFloor(0.3, 1.0) == doctest::Approx(0.3));
    CHECK(MovingAverageNoiseFloor(0.3, 0.05) == doctest::Approx(0.3 * std::sqrt(0.05 / 1.95)));
    CHECK(MovingAverageNoiseFloor(0.3, 0.05) > ExpectedNoise(0.3, 1u, 1000u));   // 1,000 frames of a true average beat it
}

// ------------------------------------------------------------------ the running average, on the GPU

FRG_TEST("On the GPU, NextAccumulationFrame's weights make the running average the mean of every frame since the reset",
         "4,096 running averages, each frame a number drawn in a compute shader and folded in with the weight your "
         "NextAccumulationFrame gives: ten frames of 4, 4, 12, 4 samples, then a new scene and 4, 8, 4, 4, 16, 4. The "
         "history starts as NaN, as an image may. After the last frame each average must be the mean of the six frames "
         "since the reset, each counted by its samples.",
         "A NaN left: the reset's weight is not 1. The mean of all ten frames: the scene's change did not reset. A plain "
         "mean of the six: the weight counts frames, not samples.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const Device& dev = kit->gpu.device;
        constexpr uint32_t kCount = 4096u;
        Buffer history = FRG::Test::MakeBuffer(*kit, kCount * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostVisible);
        auto* h = static_cast<float*>(history.MappedData());
        for (uint32_t i = 0; i < kCount; ++i) h[i] = std::numeric_limits<float>::quiet_NaN();
        auto layout = DescriptorSetLayoutBuilder().AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(dev);
        REQUIRE(layout);
        auto pipeline = ComputePipelineBuilder().SetShader(std::span<const uint32_t>(test138::k_accum_comp)).AddDescriptorSetLayout(*layout)
                            .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, 8u).Build(dev);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        auto sets = DescriptorAllocatorBuilder().SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u).Build(dev);
        REQUIRE(sets);
        auto set = sets->Allocate(*layout);
        REQUIRE(set);
        DescriptorWriter().WriteBuffer(0u, history.Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER).Update(dev, *set);
        const uint32_t samples[10] = {4u, 4u, 12u, 4u, 4u, 8u, 4u, 4u, 16u, 4u};
        AccumulationState state;
        uint32_t resets = 0u;
        for (uint32_t f = 0; f < 10u; ++f)
        {
            AccumulationKey key = Key();
            key.sceneVersion = f < 4u ? 7u : 8u;                    // the scene changes before frame 4
            const AccumulationStep step = NextAccumulationFrame(state, key, samples[f]);
            resets += step.reset;
            FRG::Test::Run(*kit, [&](VkCommandBuffer c) {
                pipeline->Bind(c);
                vkCmdBindDescriptorSets(c, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline->Layout(), 0u, 1u, &*set, 0u, nullptr);
                const struct { uint32_t frameIndex; float weight; } pc{f, step.weight};
                vkCmdPushConstants(c, pipeline->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, 8u, &pc);
                vkCmdDispatch(c, kCount / 64u, 1u, 1u);
                VkMemoryBarrier2 mb{};
                mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
                mb.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT; mb.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
                mb.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT; mb.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
                VkDependencyInfo di{};
                di.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; di.memoryBarrierCount = 1u; di.pMemoryBarriers = &mb;
                vkCmdPipelineBarrier2(c, &di);
            });
        }
        CHECK(resets == 2u);
        int wrong = 0;
        for (uint32_t i = 0; i < kCount; ++i)
        {
            double sum = 0.0, count = 0.0;
            for (uint32_t f = 4u; f < 10u; ++f) { sum += samples[f] * Drawn(i, f); count += samples[f]; }
            const double want = sum / count;
            if (!(std::fabs(double(h[i]) - want) <= 1e-5))
            {
                if (++wrong <= 4) MESSAGE("average " << i << ": " << h[i] << ", the mean since the reset " << want);
            }
        }
        CHECK_MESSAGE(wrong == 0, wrong << " of 4,096 averages are not the mean since the reset");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
