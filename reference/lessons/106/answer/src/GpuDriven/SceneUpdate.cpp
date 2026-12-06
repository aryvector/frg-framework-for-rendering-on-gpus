#include "Pch.hpp"   // the standard library, for this module (frg/src/GpuDriven/Pch.hpp)
#include <GpuDriven/SceneUpdate.hpp>



namespace FRG::GpuDriven
{

//@@ step 7
DirtyTracker::DirtyTracker(uint32_t objectCount, uint32_t framesInFlight)
    : objectCount_{objectCount}, framesInFlight_{std::clamp(framesInFlight, 1u, 32u)}, staleSlots_(objectCount, 0u)
{
}

bool DirtyTracker::MarkDirty(uint32_t object)
{
    if (object >= objectCount_) return false;
    // Every slot's copy is missing it now: one bit for each slot, all of them set.
    staleSlots_[object] = framesInFlight_ == 32u ? ~0u : (1u << framesInFlight_) - 1u;
    return true;
}

bool DirtyTracker::IsStale(uint32_t object, uint32_t slot) const
{
    return object < objectCount_ && slot < framesInFlight_ && ((staleSlots_[object] >> slot) & 1u) != 0u;
}
//@@ end

//@@ step 8
std::vector<CopyRange> DirtyTracker::TakeUploads(uint32_t slot, VkDeviceSize objectSize, uint32_t maxGap)
{
    std::vector<CopyRange> ranges;
    if (slot >= framesInFlight_) return ranges;
    int64_t lastStale = -1;                                  // the last stale object taken, for the gap
    for (uint32_t o = 0; o < objectCount_; ++o)
    {
        if (((staleSlots_[o] >> slot) & 1u) == 0u) continue;
        if (lastStale >= 0 && int64_t(o) - lastStale - 1 <= int64_t(maxGap))
            ranges.back().size = (VkDeviceSize(o) + 1u) * objectSize - ranges.back().offset;   // to this object's end
        else
            ranges.push_back({VkDeviceSize(o) * objectSize, objectSize});
        lastStale = o;
        staleSlots_[o] &= ~(1u << slot);                     // this slot's copy has it now; the others still do not
    }
    return ranges;
}
//@@ end

//@@ step 9
VkDeviceSize UploadBytes(const std::vector<CopyRange>& ranges) noexcept
{
    VkDeviceSize bytes = 0u;
    for (const CopyRange& r : ranges) bytes += r.size;
    return bytes;
}

namespace
{
// offset + size as text. The sum can pass 2^64 - 1, and wrap; the true end is then 2^64 plus the wrapped sum, and 2^64 is
// 1844674407370955161 x 10 + 6, so the end is written as its tens, which fit in 64 bits, and then its last digit.
std::string RangeEnd(VkDeviceSize offset, VkDeviceSize size)
{
    const VkDeviceSize sum = offset + size;
    if (sum >= offset) return std::to_string(sum);                  // no wrap
    const VkDeviceSize last = 6u + sum % 10u;                       // 6 to 15: 2^64's last digit plus the sum's
    return std::to_string(1844674407370955161u + sum / 10u + last / 10u) + char('0' + last % 10u);
}
} // namespace

std::vector<std::string> ValidateRanges(const std::vector<CopyRange>& ranges, VkDeviceSize bufferSize)
{
    std::vector<std::string> problems;
    for (size_t i = 0; i < ranges.size(); ++i)
    {
        const CopyRange& r = ranges[i];
        if (r.size == 0u) problems.push_back("range " + std::to_string(i) + " is empty");
        if (r.size > bufferSize || r.offset > bufferSize - r.size)   // offset + size > bufferSize, without the sum: it can wrap
            problems.push_back("range " + std::to_string(i) + ", bytes " + std::to_string(r.offset) + " to " +
                               RangeEnd(r.offset, r.size) + ", runs past the buffer's " + std::to_string(bufferSize));
    }
    for (size_t i = 0; i < ranges.size(); ++i)
        for (size_t j = i + 1; j < ranges.size(); ++j)
        {
            const CopyRange& a = ranges[i];
            const CopyRange& b = ranges[j];
            const VkDeviceSize from = std::max(a.offset, b.offset);
            // Both still run at `from`: from < offset + size for each, asked as from - offset < size, which cannot wrap.
            if (from - a.offset < a.size && from - b.offset < b.size)
            {
                // The shared bytes stop where the first of the two ends: `from` plus the smaller of what each has left.
                const VkDeviceSize shared = std::min(a.size - (from - a.offset), b.size - (from - b.offset));
                problems.push_back("ranges " + std::to_string(i) + " and " + std::to_string(j) + " both write bytes " +
                                   std::to_string(from) + " to " + RangeEnd(from, shared));
            }
        }
    return problems;
}
//@@ end

} // namespace FRG::GpuDriven
