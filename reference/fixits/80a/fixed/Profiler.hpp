// A colleague's profiler: one region of your GpuTimer a pass, written into each frame's command buffer and read once the
// frame has run.
#pragma once

#include <Profiling/Timestamps.hpp>

#include <cstdint>

class Profiler
{
public:
    explicit Profiler(const FRG::Profiling::GpuTimer& timer) : timer_(timer) {}

    // First in each frame's command buffer.
    void BeginFrame(VkCommandBuffer cmd, uint64_t frame) const
    {
        (void)frame;
        timer_.Reset(cmd);   // every frame: a query must be reset before each time it is written
    }

    void BeginPass(VkCommandBuffer cmd, uint32_t pass) const { timer_.Begin(cmd, pass); }
    void EndPass(VkCommandBuffer cmd, uint32_t pass) const { timer_.End(cmd, pass); }

private:
    const FRG::Profiling::GpuTimer& timer_;
};
