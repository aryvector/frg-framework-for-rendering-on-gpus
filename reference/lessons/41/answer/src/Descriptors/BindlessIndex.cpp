#include "Pch.hpp"   // the standard library, for this module (frg/src/Descriptors/Pch.hpp)
#include <Descriptors/BindlessIndex.hpp>



namespace FRG::Descriptors
{

//@@ step 8
BindlessIndexAllocator::BindlessIndexAllocator(uint32_t capacity, uint32_t framesInFlight)
    : capacity_{capacity}, framesInFlight_{framesInFlight}, held_(capacity, false)   // no slot handed out yet
{
}

uint32_t BindlessIndexAllocator::Capacity() const noexcept
{
    return capacity_;
}

uint32_t BindlessIndexAllocator::InUse() const noexcept
{
    return inUse_;
}

uint32_t BindlessIndexAllocator::Pending() const noexcept
{
    return static_cast<uint32_t>(pending_.size());
}
//@@ end

//@@ step 9
std::optional<uint32_t> BindlessIndexAllocator::Acquire()
{
    uint32_t index = 0u;
    if (!free_.empty())                         // a reclaimed slot first: the table stays as small as it can
    {
        index = free_.back();
        free_.pop_back();
    }
    else if (nextUnused_ < capacity_)           // then one never handed out
    {
        index = nextUnused_++;
    }
    else
    {
        return std::nullopt;                    // full: an ordinary answer the caller must handle
    }
    held_[index] = true;
    ++inUse_;
    return index;
}
//@@ end

//@@ step 10
bool BindlessIndexAllocator::Release(uint32_t index)
{
    if (index >= capacity_ || !held_[index])    // outside the table, never handed out, or released already
        return false;
    held_[index] = false;
    --inUse_;
    if (frame_ >= frame_ + framesInFlight_)     // EndFrame's rule, released on frame_: true only with 0 in flight
        free_.push_back(index);
    else
        pending_.push_back(PendingSlot{index, frame_});
    return true;
}
//@@ end

//@@ step 11
void BindlessIndexAllocator::EndFrame()
{
    ++frame_;                                   // the next frame starts
    std::vector<PendingSlot> still;
    for (const PendingSlot& slot : pending_)
    {
        if (frame_ >= slot.releasedOnFrame + framesInFlight_)   // every frame that could hold it has finished
            free_.push_back(slot.index);
        else
            still.push_back(slot);
    }
    pending_.swap(still);
}
//@@ end

} // namespace FRG::Descriptors
