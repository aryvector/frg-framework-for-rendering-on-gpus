// A colleague's streamer: Draw makes a texture resident for this frame, loading it if it is not, and making room with
// ChooseEvictions. A texture's lastUsedFrame is the last frame that drew it, loaded or already resident.
#pragma once

#include <GpuMemory/Streaming.hpp>

#include <algorithm>
#include <cstdint>
#include <vector>

namespace colleague
{

struct Streamer
{
    uint64_t budget{0u};
    uint32_t framesInFlight{0u};
    std::vector<FRG::GpuMemory::Streamable> resident;
    std::vector<uint32_t> evicted;   // this frame's evictions, for the caller to see

    /// Makes texture @p id of @p bytes resident for @p frame. False when there is no room for it.
    bool Draw(uint32_t id, uint64_t bytes, uint64_t frame)
    {
        for (FRG::GpuMemory::Streamable& s : resident)
            if (s.id == id)
            {
                s.lastUsedFrame = frame;   // used by this frame: in flight until this frame is done
                return true;
            }
        const FRG::GpuMemory::EvictionPlan plan = FRG::GpuMemory::ChooseEvictions(resident, budget, bytes, frame, framesInFlight);
        if (!plan.fits) return false;
        for (uint32_t e : plan.evict)
        {
            std::erase_if(resident, [e](const FRG::GpuMemory::Streamable& s) { return s.id == e; });
            evicted.push_back(e);
        }
        resident.push_back({id, bytes, 1.0f, frame});
        return true;
    }
};

} // namespace colleague
