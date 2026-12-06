/**
 * @file    Sync.hpp
 * @brief   Fences, semaphores and the per-frame synchronisation they compose into.
 * @details Design discussion: lessons/15-buffers-and-staging.html (fences), lessons/36-the-swapchain.html (semaphores),
 *          lessons/59-multi-queue-submission.html (timelines, the create-info helpers)
 */
#pragma once

#include <Core/Log.hpp>

#include <Core/Result.hpp>
#include <Core/UniqueHandle.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <string>
#include <vector>

namespace FRG::Devices
{
class Device;
class Queue;
} // namespace FRG::Devices

namespace FRG::Sync
{



/// Everything a fence is made of.
struct FenceDesc final
{
    bool               signalled{false};      ///< created signalled, so the first wait on it returns at once
    std::vector<void*> extensionStructs;      ///< VkExportFenceCreateInfo, to share it with another API, say
    std::string        debugName;
};

/// @brief   The VkFenceCreateInfo @p desc describes: the SIGNALED flag when asked, your structures in pNext.
[[nodiscard]] VkFenceCreateInfo MakeFenceCreateInfo(const FenceDesc& desc) noexcept;

/// Everything a semaphore is made of: binary, or a timeline with a starting value.
struct SemaphoreDesc final
{
    bool               timeline{false};
    uint64_t           initialValue{0u};      ///< a timeline's starting value
    std::vector<void*> extensionStructs;      ///< VkExportSemaphoreCreateInfo, say
    std::string        debugName;
};

/**
 * @brief   The VkSemaphoreCreateInfo @p desc describes. For a timeline, @p typeStorage is filled — TIMELINE and the
 *          initial value — and chained first, your structures after it. The storage is yours to keep alive, for the
 *          reason Lesson 11 gave: a structure pointing at its own member dangles once copied.
 */
[[nodiscard]] VkSemaphoreCreateInfo MakeSemaphoreCreateInfo(const SemaphoreDesc& desc, VkSemaphoreTypeCreateInfo& typeStorage) noexcept;

/// @brief GPU-to-CPU signal. The CPU waits on it.
class Fence final
{
public:
    /// @brief vkCreateFence with the create info @p desc describes, named with Device::SetObjectName. Lesson 15 fills the
    ///        create info in place; Lesson 59 moves it into MakeFenceCreateInfo(desc).
    [[nodiscard]] static Core::Result<Fence> Create(const Devices::Device& device, const FenceDesc& desc = {});

    ~Fence() = default;
    Fence(const Fence&)            = delete;
    Fence& operator=(const Fence&) = delete;
    Fence(Fence&&) noexcept        = default;
    Fence& operator=(Fence&&) noexcept = default;

    [[nodiscard]] VkFence Handle() const noexcept;

    /// @param timeoutNanoseconds UINT64_MAX to wait indefinitely.
    /**
     * @brief   Blocks until the fence is signalled.
     * @par What must hold
     * Success only when the fence is signalled. The three other outcomes are told apart, not lumped together by testing
     * for @c VK_SUCCESS alone: @c VK_TIMEOUT is not an error and must not be reported as one, so it is
     * ErrorCode::Timeout, not logged; @c VK_ERROR_DEVICE_LOST is unrecoverable and the caller needs to know
     * immediately, so it is DeviceLostDuringWait, logged once; any other failure is VulkanCallFailed, logged once.
     */
    [[nodiscard]] Core::Result<void> Wait(uint64_t timeoutNanoseconds = UINT64_MAX) const;
    [[nodiscard]] Core::Result<void> Reset() const;
    [[nodiscard]] bool IsSignalled() const noexcept;

private:
    Fence() = default;

    struct FenceDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkFence handle) const noexcept;
    };

    Core::UniqueHandle<VkFence, FenceDeleter> fence_;
    VkDevice device_{VK_NULL_HANDLE};   ///< Wait and Reset need it; the deleter's copy is private to UniqueHandle.
};

/// @brief GPU-to-GPU signal. The CPU never waits on a binary semaphore.
class Semaphore final
{
public:
    [[nodiscard]] static Core::Result<Semaphore> Create(const Devices::Device& device);
    /// @brief vkCreateSemaphore with a VkSemaphoreCreateInfo carrying desc.extensionStructs and, for a timeline, a
    ///        VkSemaphoreTypeCreateInfo (TIMELINE, desc.initialValue) in front of them; a failure is logged and
    ///        returned as Error{VulkanCallFailed}; named if desc.debugName is set. Lesson 36 fills the create-info in
    ///        place; Lesson 59 moves it into MakeSemaphoreCreateInfo.
    [[nodiscard]] static Core::Result<Semaphore> Create(const Devices::Device& device, const SemaphoreDesc& desc);

    /// @brief A timeline semaphore, which carries a counter and can be waited on by the CPU: Create with a
    ///        SemaphoreDesc of timeline true and @p initialValue. The device needs SetTimelineSemaphores(true); an
    ///        app asks in its DeviceFeatureSet: `.Require(&VkPhysicalDeviceVulkan12Features::timelineSemaphore)`.
    [[nodiscard]] static Core::Result<Semaphore> CreateTimeline(const Devices::Device& device,
                                                          uint64_t initialValue = 0u);

    ~Semaphore() = default;
    Semaphore(const Semaphore&)            = delete;
    Semaphore& operator=(const Semaphore&) = delete;
    Semaphore(Semaphore&&) noexcept        = default;
    Semaphore& operator=(Semaphore&&) noexcept = default;

    [[nodiscard]] VkSemaphore Handle() const noexcept;
    [[nodiscard]] bool        IsTimeline() const noexcept;   ///< whether it was made as a timeline semaphore

    /// @brief Timeline only: waits for the counter to reach @p value, as TimelineSemaphore::WaitFor does. On a binary
    ///        semaphore, InvalidArgument, with no call: only a timeline has a value to wait for.
    [[nodiscard]] Core::Result<void> WaitValue(uint64_t value,
                                         uint64_t timeoutNanoseconds = UINT64_MAX) const;

private:
    Semaphore() = default;

    struct SemaphoreDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkSemaphore handle) const noexcept;
    };

    Core::UniqueHandle<VkSemaphore, SemaphoreDeleter> semaphore_;
    bool timeline_{false};
    VkDevice device_{VK_NULL_HANDLE};   ///< WaitValue needs it; the deleter's copy is private to UniqueHandle.
};


/**
 * @brief   A semaphore carrying a monotonically increasing counter.
 *
 * @details A binary semaphore is signalled or not, and one signal is waited on once. A timeline semaphore holds a
 *          64-bit value that only rises: any number of waits, on the GPU or the CPU, for any value, past or to come.
 *          The device needs SetTimelineSemaphores(true); an app made with App::CreateDevice asks in its
 *          DeviceFeatureSet instead: `.Require(&VkPhysicalDeviceVulkan12Features::timelineSemaphore)`.
 *
 * @warning A timeline's wait may be submitted before the signal it waits for; a binary semaphore's may not (the
 *          specification requires its signal to be submitted first, and the validation layer checks). So only a
 *          timeline lets a wait for a value that nothing will ever signal be submitted at all, and that wait never
 *          ends: TimelineWaitIsSatisfiable asks first.
 */
class TimelineSemaphore final
{
public:
    /// @param initialValue The counter's starting value, usually 0.
    [[nodiscard]] static Core::Result<TimelineSemaphore> Create(const Devices::Device& device,
                                                          uint64_t initialValue = 0u);

    [[nodiscard]] VkSemaphore Handle() const noexcept;

    /// @brief The counter's current value, read from the device.
    [[nodiscard]] Core::Result<uint64_t> Value() const;

    /**
     * @brief   Blocks until the counter reaches @p value.
     * @par What must hold
     * As in @ref Fence::Wait, @c VK_TIMEOUT is not an error and is reported apart from a real failure: Timeout, not
     * logged. @c VK_ERROR_DEVICE_LOST is DeviceLostDuringWait, and any other failure VulkanCallFailed, each logged
     * once.
     */
    [[nodiscard]] Core::Result<void> WaitFor(uint64_t value,
                                       uint64_t timeoutNanoseconds = UINT64_MAX) const;

    /**
     * @brief   Raises the counter from the host, with vkSignalSemaphore.
     * @par What must hold
     * The counter is read before the signal: a @p value not above it is refused, InvalidArgument, and vkSignalSemaphore
     * is not called. Vulkan requires the new value to be greater than the current one, and the course's driver, given 5
     * or 7 for a timeline at 7 when the layer let the call through (a messenger answering VK_FALSE), returned
     * VK_ERROR_DEVICE_LOST (Lesson 59). The check cannot see a GPU signal that lands
     * between the read and the call, nor a GPU signal already submitted: Vulkan also requires the value to be less than
     * every pending one.
     */
    [[nodiscard]] Core::Result<void> Signal(uint64_t value);

private:
    struct SemaphoreDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkSemaphore handle) const noexcept;
    };

    Core::UniqueHandle<VkSemaphore, SemaphoreDeleter> semaphore_;
    VkDevice device_{VK_NULL_HANDLE};   ///< Value, WaitFor and Signal need it; the deleter's copy is private to UniqueHandle.
};

/**
 * @brief   Decides whether a wait on a timeline can ever be satisfied.
 *
 * @details Pure logic over three numbers, so it is testable without a device
 *          and worth doing before every wait in a debug build. A wait for a
 *          value below the current one returns immediately; a wait for one
 *          above what anybody has been asked to signal hangs for ever, and a
 *          hang names nothing.
 *
 * @param   current       The counter's value now.
 * @param   waitingFor    The value the caller wants.
 * @param   highestQueued The largest value any submitted signal will reach.
 * @return  True when the wait will complete.
 */
[[nodiscard]] constexpr bool TimelineWaitIsSatisfiable(uint64_t current,
                                                       uint64_t waitingFor,
                                                       uint64_t highestQueued) noexcept
{
    return waitingFor <= current || waitingFor <= highestQueued;
}

/// @brief   Declares a fence. Build calls Fence::Create.
class FenceBuilder final
{
public:
    FenceBuilder& SetSignalled(bool signalled);   ///< starts signalled, so the first wait returns at once - the frame loop's fences; off by default
    FenceBuilder& AddExtensionStruct(void* structure);
    FenceBuilder& SetDebugName(std::string name);
    [[nodiscard]] const FenceDesc& Desc() const & noexcept { return desc_; }
    [[nodiscard]] FenceDesc Desc() && { return std::move(desc_); }
    [[nodiscard]] Core::Result<Fence> Build(const Devices::Device& device) const;
private:
    FenceDesc desc_;
};

/// @brief   Declares a semaphore — binary unless SetTimeline. Build calls Semaphore::Create.
class SemaphoreBuilder final
{
public:
    SemaphoreBuilder& SetTimeline(uint64_t initialValue = 0u);   ///< a timeline semaphore starting at initialValue; binary if not called
    SemaphoreBuilder& AddExtensionStruct(void* structure);
    SemaphoreBuilder& SetDebugName(std::string name);
    [[nodiscard]] const SemaphoreDesc& Desc() const & noexcept { return desc_; }
    [[nodiscard]] SemaphoreDesc Desc() && { return std::move(desc_); }
    [[nodiscard]] Core::Result<Semaphore> Build(const Devices::Device& device) const;
private:
    SemaphoreDesc desc_;
};

/// One queue submission: what it waits for, what it runs, what it signals.
struct SubmitDesc final
{
    std::vector<VkSemaphoreSubmitInfo>     waits;
    std::vector<VkCommandBufferSubmitInfo> commandBuffers;
    std::vector<VkSemaphoreSubmitInfo>     signals;
    VkSubmitFlags                          flags{0u};
    std::vector<void*>                     extensionStructs;   ///< extend VkSubmitInfo2
};

/// @brief   The VkSubmitInfo2 @p desc describes, pointing at its three lists. Points into @p desc: keep it alive.
[[nodiscard]] VkSubmitInfo2 MakeSubmitInfo(const SubmitDesc& desc) noexcept;

/**
 * @brief   Builds one submission: waits, command buffers and signals, in the order added, with the pipeline stage
 *          each wait blocks and each signal follows, and a value for timeline semaphores (ignored for binary ones).
 * @code
 * SubmitBuilder()
 *     .AddWait(imageAvailable, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT)
 *     .AddCommandBuffer(frame.commandBuffer)
 *     .AddSignal(renderFinished, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT)
 *     .Submit(device.GraphicsQueue(), frameFence);
 * @endcode
 */
class SubmitBuilder final
{
public:
    /// A second wait on the same semaphore is refused (FRG_ASSERT) and not added: for a binary semaphore one signal
    /// satisfies one wait, and for a timeline the higher value alone says the same.
    SubmitBuilder& AddWait(VkSemaphore semaphore, VkPipelineStageFlags2 stages, uint64_t value = 0u);
    SubmitBuilder& AddCommandBuffer(VkCommandBuffer commandBuffer);
    SubmitBuilder& AddSignal(VkSemaphore semaphore, VkPipelineStageFlags2 stages, uint64_t value = 0u);
    SubmitBuilder& AddFlags(VkSubmitFlags flags);
    SubmitBuilder& AddExtensionStruct(void* structure);
    [[nodiscard]] const SubmitDesc& Desc() const & noexcept { return desc_; }
    [[nodiscard]] SubmitDesc Desc() && { return std::move(desc_); }
    /// @brief queue.Submit(MakeSubmitInfo(Desc()), fence). A failure (a lost device, or the validation layer's error:
    ///        ValidationFailed when the call went through, VulkanCallFailed with VK_ERROR_VALIDATION_FAILED_EXT when
    ///        a messenger stopped it) is logged once, at Error.
    [[nodiscard]] Core::Result<void> Submit(const Devices::Queue& queue, VkFence fence = VK_NULL_HANDLE) const;
private:
    SubmitDesc desc_;
};

/**
 * @brief   Records one memory barrier, with vkCmdPipelineBarrier2: work at @p srcStage that made @p srcAccess must be
 *          done, and its writes visible, before work at @p dstStage makes @p dstAccess. No image layout changes: for
 *          those, TransitionImage (Lesson 26).
 * @details Named Record..., not MemoryBarrier: Windows' <windows.h> defines a macro MemoryBarrier, which would replace
 *          the name wherever it is included.
 * @par What must hold
 * One VkMemoryBarrier2, with exactly these four masks, in a VkDependencyInfo with no other barrier and no dependency
 * flags.
 */
void RecordMemoryBarrier(VkCommandBuffer commandBuffer, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
                         VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess);

/**
 * @brief   The barrier on @p size bytes of @p buffer from @p offset (VK_WHOLE_SIZE: to its end): work at @p dstStage that
 *          makes @p dstAccess on those bytes waits for work at @p srcStage, and sees its @p srcAccess writes. No
 *          queue-family transfer: VK_QUEUE_FAMILY_IGNORED on both sides.
 * @details RecordMemoryBarrier covers every write, in any memory; this one names one buffer's bytes, as between a
 *          compute pass that writes an indirect-draw buffer and the draw that reads it.
 * @par What must hold
 * sType VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2; the four masks, the buffer, the offset and the size exactly as given;
 * both queue families VK_QUEUE_FAMILY_IGNORED.
 */
[[nodiscard]] VkBufferMemoryBarrier2 MakeBufferBarrier(VkBuffer buffer, VkDeviceSize offset, VkDeviceSize size,
                                                       VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
                                                       VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess) noexcept;

/// @brief Records the barrier MakeBufferBarrier describes, with vkCmdPipelineBarrier2: that one buffer barrier in a
///        VkDependencyInfo, with no other barrier and no dependency flags.
void RecordBufferBarrier(VkCommandBuffer commandBuffer, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize size,
                         VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
                         VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess);

} // namespace FRG::Sync