/**
 * @file    CommandPoolSet.hpp
 * @brief   One command pool per thread, per frame.
 * @details Design discussion: lessons/60-command-pools-per-thread.html
 */
#pragma once

#include <Commands/Command.hpp>
#include <Core/Result.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::Commands
{


/**
 * @brief   Whether two recordings may share a pool. Given: the rule, written out.
 *
 * @details Vulkan requires the host's access to a command pool to be externally synchronized, and recording into a
 *          buffer counts as access to the pool it came from. So two threads recording at once into two buffers of one
 *          pool break the rule, though the code looks as if it touches two separate objects; and a pool must not be
 *          reset while a buffer from it is pending. Lesson 60 measures what the validation layer says of both.
 *
 * @param   poolA,poolB  Pool indices the two recordings would use.
 * @param   threadA,threadB  Which thread each recording happens on.
 * @return  True for different pools, or one pool used on one thread, where the recordings cannot overlap in time.
 */
[[nodiscard]] constexpr bool RecordingIsSafe(uint32_t poolA, uint32_t threadA,
                                             uint32_t poolB, uint32_t threadB) noexcept
{
    return poolA != poolB || threadA == threadB;
}

/**
 * @brief   How many pools a renderer needs, and which one a recording uses.
 *
 * @details The count is the product of threads and frames in flight, not the
 *          sum. Four worker threads at two frames in flight need eight pools:
 *          thread 2's frame 0 recording and thread 2's frame 1 recording must
 *          not share, because frame 0 may still be executing when frame 1 is
 *          recorded.
 */
class CommandPoolSet final
{
public:
    CommandPoolSet() noexcept = default;
    constexpr CommandPoolSet(uint32_t threads, uint32_t framesInFlight) noexcept
        : threads_{threads == 0u ? 1u : threads}
        , frames_{framesInFlight == 0u ? 1u : framesInFlight} {}

    /// @brief Total pools to create. Threads times frames, never the sum.
    [[nodiscard]] constexpr uint32_t Count() const noexcept { return threads_ * frames_; }

    /**
     * @brief   The pool index for a given thread and frame.
     * @par Given
     * A flat index into a two-dimensional space, frame slot first, then thread:
     * (frame % Frames()) * Threads() + thread % Threads(). Distinct (thread,
     * frame slot) pairs map to distinct pools, and the same pair always to the
     * same one. CreateCommandPools makes the pools in this order, and
     * ResetFramePools resets one frame slot's row of them.
     */
    [[nodiscard]] constexpr uint32_t IndexFor(uint32_t thread, uint32_t frame) const noexcept
    {
        return (frame % frames_) * threads_ + (thread % threads_);
    }

    [[nodiscard]] constexpr uint32_t Threads() const noexcept { return threads_; }
    [[nodiscard]] constexpr uint32_t Frames() const noexcept { return frames_; }

private:
    uint32_t threads_{1u};
    uint32_t frames_{2u};
};

/// One recording a renderer plans: which thread records it, for which frame slot, from which pool.
struct PlannedRecording final
{
    uint32_t thread{0u};
    uint32_t frame{0u};   ///< the frame-in-flight slot, 0 to framesInFlight - 1, as FrameRing numbers them (Lesson 37)
    uint32_t pool{0u};
};

/**
 * @brief   Reports every way a planned set of recordings breaks the rules.
 *
 * @param   plan  One entry per recording: {thread, frame slot, pool}.
 * @return  One message per conflicting pair, so a caller sees all of them at once; none for a correct plan.
 *
 * @par What to check
 * Every pair of entries that share a pool. Different threads: "pool P is recorded from two threads; a command pool is
 * not internally synchronised". Same thread, different frame slots: "pool P is reused across frames; the earlier
 * frame may still be executing", since two slots are in flight together. Same thread and slot: no conflict, the
 * recordings follow one another on one thread.
 */
[[nodiscard]] std::vector<std::string> ValidateRecordingPlan(
    const std::vector<PlannedRecording>& plan);

/**
 * @brief   The set.Count() pools of @p set, for @p queueFamily, in IndexFor's order.
 *
 * @par What must hold
 * Each pool is for @p queueFamily; TRANSIENT, as buffers recorded each frame are; and not RESET_COMMAND_BUFFER,
 * because ResetFramePools resets a pool whole and no buffer of it is reset alone. The first failure is returned, and
 * no pool is made after it; the pools made before it are destroyed with the vector. No test can see TRANSIENT (Vulkan
 * gives no way to read a pool's flags back), nor, on a GPU with one queue family, a @p queueFamily left unused.
 */
[[nodiscard]] Core::Result<std::vector<CommandPool>> CreateCommandPools(const Devices::Device& device, const CommandPoolSet& set,
                                                                  uint32_t queueFamily);

/**
 * @brief   Resets the pools of one frame slot, frame % set.Frames(), one for each thread, with CommandPool::Reset:
 *          every buffer allocated from them is initial again, ready to be begun.
 *
 * @par What must hold
 * pools.size() other than set.Count() is InvalidArgument, and no pool is reset: the pools were made for another set.
 * Otherwise the pool IndexFor(thread, frame) of every thread is reset; the first failure is returned, and the pools
 * after it are not reset. Call it once that frame's fence has signalled, and before its threads record: a pool with a
 * pending buffer must not be reset.
 */
[[nodiscard]] Core::Result<void> ResetFramePools(std::vector<CommandPool>& pools, const CommandPoolSet& set, uint32_t frame);

} // namespace FRG::Commands