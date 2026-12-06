/**
 * @file    Timestamps.hpp
 * @brief   GPU time from timestamp queries: the device's timer, a pool of timed regions written into command buffers
 *          and read back, and the arithmetic that makes the numbers mean something.
 * @details Design discussion: lessons/80-timestamp-queries.html
 *
 *          A timestamp query records the GPU's clock once the commands before it have finished a pipeline stage, or
 *          later ("Implementations may write the timestamp at any stage that is logically later than stage"). Two
 *          of them around some work give its time on the GPU, in ticks: the device says how many nanoseconds a tick is
 *          (timestampPeriod) and how many of the counter's bits are valid (timestampValidBits, per queue family). A
 *          query must be reset before it is written, and its result exists only once the work has run.
 */
#pragma once

#include <Core/Result.hpp>
#include <Core/UniqueHandle.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::Profiling
{


/// @brief What the device reported about its timer.
struct TimestampProperties final
{
    /// @brief Nanoseconds per tick (VkPhysicalDeviceLimits::timestampPeriod). Multiply a difference of ticks by it.
    float    period{1.0f};
    /// @brief Bits of the counter that are valid (VkQueueFamilyProperties::timestampValidBits): "If an overflow occurs,
    ///        the timestamp value must wrap back to zero."
    uint32_t validBits{64u};
};

/**
 * @brief   The timer of @p queueFamily on @p physical: the device's period and the family's valid bits.
 * @return  InvalidArgument for a family the device does not have; FeatureUnsupported when the family's
 *          timestampValidBits is 0: its queues write no timestamps.
 */
[[nodiscard]] Core::Result<TimestampProperties> QueryTimestampProperties(VkPhysicalDevice physical, uint32_t queueFamily);

/**
 * @brief   Nanoseconds from @p begin to @p end, two raw timestamps: both masked to @p props' validBits, the difference
 *          taken modulo 2^validBits, so an end that wrapped past the top of the counter still gives the time between,
 *          then multiplied by the period.
 */
[[nodiscard]] double ElapsedNanoseconds(uint64_t begin, uint64_t end, const TimestampProperties& props) noexcept;

/**
 * @brief   A pool of timed regions: region r is the time between query 2r, written by Begin, and query 2r + 1, written
 *          by End. Reset the regions in a command buffer before they are written in it again.
 * @details The commands it records: Reset, vkCmdResetQueryPool of all 2 * Regions() queries; Begin, vkCmdWriteTimestamp2
 *          at VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT; End, vkCmdWriteTimestamp2 at VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT.
 *          vkCmdWriteTimestamp2 is Vulkan 1.3's and needs synchronization2, which DeviceBuilder turns on (Lesson 80).
 *          This is the course's one timestamp helper: an app that times work wraps it in Begin and End. A timestamp at
 *          another stage is the app's own vkCmdWriteTimestamp2 into Handle(). Occlusion and statistics queries are
 *          Profiling/Queries.hpp's (Lesson 81).
 */
class GpuTimer final
{
public:
    /**
     * @brief   A timestamp query pool of 2 * @p regions queries on @p device, its times read with @p props.
     * @return  InvalidArgument for 0 regions; VulkanCallFailed with vkCreateQueryPool's VkResult.
     */
    [[nodiscard]] static Core::Result<GpuTimer> Create(const Devices::Device& device, uint32_t regions, const TimestampProperties& props);

    ~GpuTimer() = default;
    GpuTimer(const GpuTimer&)            = delete;
    GpuTimer& operator=(const GpuTimer&) = delete;
    GpuTimer(GpuTimer&&) noexcept        = default;
    GpuTimer& operator=(GpuTimer&&) noexcept = default;

    [[nodiscard]] VkQueryPool Handle() const noexcept;
    [[nodiscard]] uint32_t Regions() const noexcept;

    /// @brief Records the reset of every query, in @p cmd, before any of them is written in it.
    void Reset(VkCommandBuffer cmd) const;
    /// @brief Records region @p region's first timestamp, at TOP_OF_PIPE. A region past the last: FRG_ASSERT, and
    ///        nothing recorded (under a handler that lets the program go on, as a test's does).
    void Begin(VkCommandBuffer cmd, uint32_t region) const;
    /// @brief Records region @p region's second timestamp, at BOTTOM_OF_PIPE. A region past the last: FRG_ASSERT, and
    ///        nothing recorded.
    void End(VkCommandBuffer cmd, uint32_t region) const;

    /**
     * @brief   Each region's nanoseconds, or nullopt for a region either of whose two queries is not available: reset
     *          and never written, or written by work not yet run. Call it only after a submission that reset the timer
     *          has run: before the first, the queries are uninitialized (VUID-vkGetQueryPoolResults-None-09401), and
     *          until a later one runs, a region still reads its last time (the specification's note on stale values:
     *          read after the frame's fence). Read with VK_QUERY_RESULT_WITH_AVAILABILITY_BIT and without
     *          VK_QUERY_RESULT_WAIT_BIT, so it never asks to wait for a query that may never be written (the course's
     *          GPU waited all the same for work already submitted: Lesson 80, Step 3).
     * @return  VulkanCallFailed with vkGetQueryPoolResults' VkResult when it is an error (VK_NOT_READY is not one).
     */
    [[nodiscard]] Core::Result<std::vector<std::optional<double>>> Read() const;

private:
    GpuTimer() = default;

    struct PoolDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkQueryPool handle) const noexcept;
    };

    Core::UniqueHandle<VkQueryPool, PoolDeleter> pool_;
    VkDevice            device_{VK_NULL_HANDLE};
    uint32_t            regions_{0u};
    TimestampProperties props_;
};

/// @brief One measured region, named.
struct TimedRegion final
{
    std::string name;
    double      nanoseconds{0.0};
};

/**
 * @brief   What cannot be a real time in @p regions, each region of a frame of @p frameNanoseconds; empty when nothing.
 *          A region at or below 0 ns: "<name>: not a duration; the query was probably never written". A region longer
 *          than the frame: "<name>: longer than the frame containing it; suspect a counter wrap".
 */
[[nodiscard]] std::vector<std::string> ValidateTimings(const std::vector<TimedRegion>& regions, double frameNanoseconds);

/**
 * @brief   An exponential moving average: @p sample itself when there is no @p previous, otherwise
 *          previous + alpha * (sample - previous). Lesson 80, Step 2 measured one dispatch's time varying from run
 *          to run.
 */
[[nodiscard]] double SmoothedEstimate(std::optional<double> previous, double sample, double alpha) noexcept;

/**
 * @brief   Whether two regions, from raw timestamps already masked, did not overlap: one ended at or before the other
 *          began. Only times of regions that did not overlap can be added up as the GPU's time.
 */
[[nodiscard]] constexpr bool RegionsAreDisjoint(uint64_t aStart, uint64_t aEnd, uint64_t bStart, uint64_t bEnd) noexcept
{
    return aEnd <= bStart || bEnd <= aStart;
}

} // namespace FRG::Profiling