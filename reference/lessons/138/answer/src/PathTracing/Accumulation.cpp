// Accumulation buffers: keep the average, know when to throw it away, and what a target noise costs.
#include "Pch.hpp"   // the standard library, for this module (frg/src/PathTracing/Pch.hpp)
#include <PathTracing/Accumulation.hpp>

using namespace FRG::RayTracing;

namespace FRG::PathTracing
{

//@@ step 8
bool AccumulationStillValid(const AccumulationKey& before, const AccumulationKey& now) noexcept
{
    return before.viewProjection == now.viewProjection && before.sceneVersion == now.sceneVersion &&
           before.extent.width == now.extent.width && before.extent.height == now.extent.height &&
           before.maxBounces == now.maxBounces;
}

AccumulationStep NextAccumulationFrame(AccumulationState& state, const AccumulationKey& now, uint32_t samplesPerFrame) noexcept
{
    AccumulationStep step;
    step.reset = state.frames == 0u || !AccumulationStillValid(state.key, now);   // nothing yet counts as a reset
    if (step.reset)
    {
        state.frames = 0u;
        state.samples = 0u;
        state.key = now;
    }
    step.frame = state.frames;
    step.weight = float(double(samplesPerFrame) / double(state.samples + samplesPerFrame));   // before adding this frame
    state.frames += 1u;
    state.samples += samplesPerFrame;
    return step;
}
//@@ end

//@@ step 9
Vec3 Accumulate(Vec3 average, Vec3 sample, float weight) noexcept
{
    return {average[0] + (sample[0] - average[0]) * weight, average[1] + (sample[1] - average[1]) * weight,
            average[2] + (sample[2] - average[2]) * weight};
}

double ExpectedNoise(double sigmaPerSample, uint32_t samplesPerFrame, uint64_t frames) noexcept
{
    if (frames == 0u || samplesPerFrame == 0u) return std::numeric_limits<double>::infinity();   // no estimate yet
    return sigmaPerSample / std::sqrt(double(frames) * double(samplesPerFrame));
}
//@@ end

//@@ step 10
uint64_t FramesToReach(double sigmaPerSample, uint32_t samplesPerFrame, double targetNoise) noexcept
{
    const double ratio = sigmaPerSample / targetNoise;
    const double frames = ratio * ratio / double(samplesPerFrame);
    uint64_t n = frames <= 1.0 ? 1u : uint64_t(std::ceil(frames));
    // A ratio equal to a whole number on paper can land a hair above it: step back while one frame fewer reaches it.
    while (n > 1u && ExpectedNoise(sigmaPerSample, samplesPerFrame, n - 1u) <= targetNoise * (1.0 + 1e-12)) --n;
    return n;
}

double MovingAverageNoiseFloor(double sigmaPerFrame, double alpha) noexcept
{
    return sigmaPerFrame * std::sqrt(alpha / (2.0 - alpha));
}
//@@ end

} // namespace FRG::PathTracing
