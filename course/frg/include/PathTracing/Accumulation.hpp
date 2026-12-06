/**
 * @file    Accumulation.hpp
 * @brief   Accumulation buffers: keep a running average of the frames, know when to throw it away, and what a target
 *          noise costs.
 * @details Design discussion: lessons/138-accumulation-buffers.html
 *
 * A path tracer that draws each frame from scratch is stuck at one frame's noise. Keep a running average instead, and
 * every frame adds its samples to all the ones before: after N frames of s samples the noise is Lesson 136's
 * sigma / sqrt(N s), still falling. Measured on the course's GPU, Lesson 136's floor at 4 samples a frame: 0.0047 after
 * 1,024 frames in a 32-bit float history, where an 8-bit history stopped at 0.0137 and drifted from 1/3 to 0.3407.
 *
 *   - AccumulationStillValid, NextAccumulationFrame: whether the average so far still describes the picture asked for,
 *     and the new frame's share of it, its samples over all the samples so far.
 *   - Accumulate: the running average's update, as the shader does it.
 *   - ExpectedNoise, FramesToReach: the noise after some frames, and the frames a target noise costs.
 *   - MovingAverageNoiseFloor: where a fixed share, as a temporal filter uses, stops getting better.
 */
#pragma once

#include <RayTracing/ShadowRays.hpp>   // Vec3: Lesson 129

#include <array>
#include <cstdint>

#include <vulkan/vulkan_core.h>

namespace FRG::PathTracing
{

/// Everything that decides what the image is. If any of it changes, the average so far is of a different picture.
struct AccumulationKey final
{
    std::array<float, 16> viewProjection{};   ///< the camera: any change moves every pixel
    uint64_t   sceneVersion{0u};              ///< bumped whenever anything in the scene moves, appears or changes
    VkExtent2D extent{0u, 0u};
    uint32_t   maxBounces{0u};                ///< fewer bounces is a darker image, not a noisier one
};

/// @brief   Whether an average made under @p before still describes the image asked for by @p now: every field equal.
[[nodiscard]] bool AccumulationStillValid(const AccumulationKey& before, const AccumulationKey& now) noexcept;

/// What has been accumulated so far.
struct AccumulationState final
{
    AccumulationKey key{};
    uint32_t frames{0u};    ///< frames in the average
    uint64_t samples{0u};   ///< samples a pixel in the average, over all its frames
};

/// One frame's instructions: whether to start over, and the share of the average the new frame gets.
struct AccumulationStep final
{
    bool     reset{true};   ///< nothing usable is accumulated: the new frame replaces the average
    uint32_t frame{0u};     ///< this frame's index in the average, 0 after a reset
    float    weight{1.0f};  ///< average = average + (frame - average) x weight
};

/**
 * @brief   Advances @p state by one frame of @p samplesPerFrame samples, rendered under @p now. With nothing accumulated
 *          yet, or a key that is no longer valid, it starts over: frames and samples 0, the key @p now, and reset true.
 *          The weight is samplesPerFrame over the samples so far plus samplesPerFrame, taken before this frame is
 *          counted; frame is the frames so far. Then the frame and its samples are added to @p state.
 * @pre     @p samplesPerFrame is at least 1: a frame of no samples has no share, and the first one's weight would be
 *          0 / 0.
 */
[[nodiscard]] AccumulationStep NextAccumulationFrame(AccumulationState& state, const AccumulationKey& now,
                                                     uint32_t samplesPerFrame) noexcept;

/// @brief   The running average's update, a channel at a time, as the shader does it: average + (sample - average) x weight.
[[nodiscard]] RayTracing::Vec3 Accumulate(RayTracing::Vec3 average, RayTracing::Vec3 sample, float weight) noexcept;

/// @brief   The noise after @p frames frames of @p samplesPerFrame samples, one sample's spread being @p sigmaPerSample:
///          sigma / sqrt(frames x samplesPerFrame). Infinite with no frames, or no samples.
[[nodiscard]] double ExpectedNoise(double sigmaPerSample, uint32_t samplesPerFrame, uint64_t frames) noexcept;

/**
 * @brief   The fewest frames, at least 1, at which ExpectedNoise is at most @p targetNoise: the ceiling of
 *          (sigma / target)^2 / samplesPerFrame. Where that is a whole number on paper, floating point can land a hair
 *          above it, so one frame fewer is taken while it already reaches the target, within a relative 1e-12.
 * @pre     @p samplesPerFrame is at least 1 and @p targetNoise above 0: otherwise no number of frames reaches it, and
 *          the formula divides by 0.
 */
[[nodiscard]] uint64_t FramesToReach(double sigmaPerSample, uint32_t samplesPerFrame, double targetNoise) noexcept;

/**
 * @brief   The noise an exponential moving average, every frame the same share @p alpha, settles at and never goes
 *          below, given one frame's spread @p sigmaPerFrame: sigma x sqrt(alpha / (2 - alpha)). Alpha 1 keeps only the
 *          latest frame: sigma.
 */
[[nodiscard]] double MovingAverageNoiseFloor(double sigmaPerFrame, double alpha) noexcept;

} // namespace FRG::PathTracing