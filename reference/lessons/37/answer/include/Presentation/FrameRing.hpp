/**
 * @file    FrameRing.hpp
 * @brief   Which per-frame resources a frame may use, and when they are free.
 * @details Design discussion: lessons/37-frame-pacing.html
 */
#pragma once

#include <cstdint>

namespace FRG::Presentation
{

/**
 * @brief   Maps a frame number onto a slot, and records how long you waited.
 *
 * @warning The slot count is your choice; the swapchain image count is the
 *          driver's. They are frequently different numbers, and indexing one
 *          kind of resource by the other is the bug this class exists to make
 *          hard: Lesson 36, Step 4, and Lesson 37.
 */
class FrameRing final
{
public:
    constexpr FrameRing() noexcept = default;

    /// @param slots Frames in flight; 0 is taken as 1. Two is the usual choice; Lesson 37 measures what a third
    ///              trades.
    constexpr explicit FrameRing(uint32_t slots) noexcept : slots_{slots == 0u ? 1u : slots} {}

    /**
     * @brief   The slot a given frame number uses.
     * @par What must hold
     * @p frame modulo Slots(). This is the only place the mapping lives, so every per-frame resource agrees by
     * construction.
     */
    [[nodiscard]] constexpr uint32_t SlotFor(uint64_t frame) const noexcept;

    /**
     * @brief   True when this frame is the first to use its slot.
     * @details The first @c Slots() frames have no predecessor, so there is no
     *          fence to wait on. Waiting on one that was never submitted hangs.
     * @par What must hold
     * True exactly for a @p frame below the slot count, one slot included: it needs no special case.
     */
    [[nodiscard]] constexpr bool IsFirstUseOfSlot(uint64_t frame) const noexcept;

    /**
     * @brief   The frame whose work must finish before this one may start.
     * @param   hasPrevious  Set false when this frame is the first to use its
     *                       slot, in which case the return value is 0, and names no frame.
     * @details Frame N reuses the slot that frame N - Slots() last used, so
     *          that is the frame whose fence you wait on.
     * @par What must hold
     * @p frame minus the slot count, when there is a predecessor. The no-predecessor case is reported through
     * @p hasPrevious, set false, rather than by returning a sentinel.
     */
    [[nodiscard]] constexpr uint64_t FrameToWaitFor(uint64_t frame,
                                                    bool& hasPrevious) const noexcept;

    /// @brief How many frames may be in flight at once.
    [[nodiscard]] constexpr uint32_t Slots() const noexcept { return slots_; }

    /**
     * @brief   Records how long the CPU waited on this slot's fence.
     *
     * @par What must hold
     * Each wait adds to the total and to the count, and becomes the largest seen if it is larger. All three are
     * needed: a mean alone hides the single stall that caused the hitch somebody reported.
     */
    constexpr void RecordWait(uint64_t nanoseconds) noexcept;

    /// @brief Mean wait across every recorded sample, or 0 when none.
    [[nodiscard]] constexpr uint64_t MeanWaitNs() const noexcept;

    /// @brief The single longest wait seen. A mean hides the stall that matters.
    [[nodiscard]] constexpr uint64_t WorstWaitNs() const noexcept;

    /// @brief How many waits have been recorded.
    [[nodiscard]] constexpr uint32_t WaitSamples() const noexcept;

private:
    uint32_t slots_{2u};
    uint64_t totalWaitNs_{0u};
    uint64_t worstWaitNs_{0u};
    uint32_t waitSamples_{0u};
};

//----------------------------------------------------------------------------
// Definitions go below. A constexpr function's body must be seen wherever it
// is called, so these live in the header, as UniqueHandle's did (Lesson 01).
// Write each as `constexpr uint32_t FrameRing::SlotFor(uint64_t frame) const
// noexcept { ... }`, outside the class.
//----------------------------------------------------------------------------

//@@ step 8
constexpr uint32_t FrameRing::SlotFor(uint64_t frame) const noexcept
{
    return static_cast<uint32_t>(frame % slots_);                     // the one place frame -> slot is decided
}
//@@ end

//@@ step 9
constexpr bool FrameRing::IsFirstUseOfSlot(uint64_t frame) const noexcept
{
    return frame < slots_;                                            // frames 0 to Slots() - 1 each open a slot
}

constexpr uint64_t FrameRing::FrameToWaitFor(uint64_t frame, bool& hasPrevious) const noexcept
{
    hasPrevious = !IsFirstUseOfSlot(frame);
    return hasPrevious ? frame - slots_ : 0u;                         // one full ring back; 0 means nothing then
}
//@@ end

//@@ step 10
constexpr void FrameRing::RecordWait(uint64_t nanoseconds) noexcept
{
    totalWaitNs_ += nanoseconds;
    ++waitSamples_;
    if (nanoseconds > worstWaitNs_)
        worstWaitNs_ = nanoseconds;
}

constexpr uint64_t FrameRing::MeanWaitNs() const noexcept
{
    return waitSamples_ == 0u ? 0u : totalWaitNs_ / waitSamples_;    // no samples: 0, not a division by 0
}

constexpr uint64_t FrameRing::WorstWaitNs() const noexcept
{
    return worstWaitNs_;
}

constexpr uint32_t FrameRing::WaitSamples() const noexcept
{
    return waitSamples_;
}
//@@ end

} // namespace FRG::Presentation