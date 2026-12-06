// A colleague's running average, as Lesson 138's accumulation buffer keeps it: each frame's estimate, the average of its
// samples, folded into the history with a weight, average = average + (frame - average) x weight. The renderer raises
// the samples a frame when the GPU has time to spare, so frames differ in how many samples they hold.
#pragma once

#include <cstdint>

namespace colleague
{

struct Accumulator
{
    double average = 0.0;
    uint32_t frames = 0;
    uint64_t samples = 0;

    // Folds in one frame's estimate, made from samplesThisFrame samples.
    void Add(double estimate, uint32_t samplesThisFrame)
    {
        const double weight = double(samplesThisFrame) / double(samples + samplesThisFrame);   // its share of every sample
        average = frames == 0u ? estimate : average + (estimate - average) * weight;
        frames += 1u;
        samples += samplesThisFrame;
    }
};

} // namespace colleague
