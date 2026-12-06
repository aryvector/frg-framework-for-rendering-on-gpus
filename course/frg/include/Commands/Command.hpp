/**
 * @file    Command.hpp
 * @brief   Command pools, command buffers, and one-off submissions.
 * @details Design discussion: lessons/15-buffers-and-staging.html (pools, ImmediateSubmit),
 *          lessons/60-command-pools-per-thread.html (pools per thread)
 */
#pragma once

#include <Core/Log.hpp>

#include <Core/Result.hpp>
#include <Core/UniqueHandle.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::Commands
{


/// Everything a command pool is made of.
struct CommandPoolDesc final
{
    uint32_t                 queueFamily{0u};
    /// RESET_COMMAND_BUFFER lets each buffer be reset on its own; TRANSIENT says buffers live briefly; PROTECTED.
    VkCommandPoolCreateFlags flags{VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT};
    std::vector<void*>       extensionStructs;
    std::string              debugName;
};

/// @brief   The VkCommandPoolCreateInfo @p desc describes.
[[nodiscard]] VkCommandPoolCreateInfo MakeCommandPoolCreateInfo(const CommandPoolDesc& desc) noexcept;

/// @brief   The allocate-info for @p count buffers of @p level from @p pool.
[[nodiscard]] VkCommandBufferAllocateInfo MakeCommandBufferAllocateInfo(VkCommandPool pool, VkCommandBufferLevel level,
                                                                        uint32_t count) noexcept;

/// @brief   The begin-info for @p usage — ONE_TIME_SUBMIT, SIMULTANEOUS_USE, RENDER_PASS_CONTINUE — and, for a
///          secondary buffer, @p inheritance.
[[nodiscard]] VkCommandBufferBeginInfo MakeCommandBufferBeginInfo(VkCommandBufferUsageFlags usage,
                                                                  const VkCommandBufferInheritanceInfo* inheritance = nullptr) noexcept;

/**
 * @brief   Allocates command buffers.
 * @warning A pool and the buffers from it belong to one thread at a time: Vulkan requires the host's access to a pool,
 *          and recording into a buffer from it, to be externally synchronized. Lesson 60 gives each thread its own.
 */
class CommandPool final
{
public:
    /**
     * @brief   Creates the pool @p desc describes.
     * @par What must hold
     * The pool has the flags, the queue family and the extension structures (in its pNext) that @p desc gives, and is
     * named desc.debugName with Device::SetObjectName. Lesson 15 fills the create info in place; Lesson 59 moves it
     * into MakeCommandPoolCreateInfo(desc), with the same result. A failure of vkCreateCommandPool is VulkanCallFailed,
     * logged once.
     */
    [[nodiscard]] static Core::Result<CommandPool> Create(const Devices::Device& device, const CommandPoolDesc& desc);

    ~CommandPool() = default;
    CommandPool(const CommandPool&)            = delete;
    CommandPool& operator=(const CommandPool&) = delete;
    CommandPool(CommandPool&&) noexcept        = default;
    CommandPool& operator=(CommandPool&&) noexcept = default;

    [[nodiscard]] VkCommandPool Handle() const noexcept;

    [[nodiscard]] Core::Result<VkCommandBuffer> AllocatePrimary();
    [[nodiscard]] Core::Result<std::vector<VkCommandBuffer>> AllocatePrimary(uint32_t count);
    /// @brief Secondary buffers: recorded on other threads, executed from a primary one.
    [[nodiscard]] Core::Result<std::vector<VkCommandBuffer>> AllocateSecondary(uint32_t count);

    /**
     * @brief   Resets every buffer from this pool at once: each is initial again, whatever state it was in but
     *          pending (no buffer of the pool may be pending), and whatever the pool's flags.
     * @details One call a frame for a pool used only that frame (Lesson 60), and a pool needs no
     *          RESET_COMMAND_BUFFER for it. Not always faster than resetting the buffers one by one: on the course's
     *          GPU, measured in Lesson 60 (the medians of one run's five), 1000 buffers took longer reset this way.
     */
    [[nodiscard]] Core::Result<void> Reset(VkCommandPoolResetFlags flags = 0u);   ///< RELEASE_RESOURCES to return its memory to the system

private:
    CommandPool() = default;

    struct PoolDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkCommandPool handle) const noexcept;
    };

    Core::UniqueHandle<VkCommandPool, PoolDeleter> pool_;
    const Devices::Device* device_{nullptr};
};

/**
 * @brief   Runs a short command sequence and waits for it.
 * @param   record  Callback that records into the supplied buffer.
 * @details For staging uploads, layout transitions at load time, and anything
 *          else that happens once outside the frame loop.
 * @warning Blocks until the GPU finishes. Never call it inside a frame.
 */
/**
 * @par What must hold
 * @p record is called at most once (not at all when the buffer cannot be allocated or begun), with a primary buffer
 * from @p pool begun with @c ONE_TIME_SUBMIT. On success the function returns only once the GPU has finished what it
 * recorded (a submission to the graphics queue, waited for with a fence). The buffer goes back to @p pool on every way
 * out, failures included: a failed submit still leaves the command buffer yours, and returning early without freeing it
 * leaks one per attempt. A submission the validation layer objected to (ValidationFailed) was still taken by the
 * driver, so it is waited for before the buffer is freed, and then that error is returned.
 */
[[nodiscard]] Core::Result<void> ImmediateSubmit(const Devices::Device& device,
                                           CommandPool& pool,
                                           const std::function<void(VkCommandBuffer)>& record);


/// @brief Where a command buffer is in its lifecycle: the specification's five states.
enum class RecordingState
{
    Initial,      ///< Allocated or reset; nothing recorded.
    Recording,    ///< Between Begin and End.
    Executable,   ///< Ended: ready to submit, and where a buffer returns when its execution completes.
    Pending,      ///< Submitted, and its execution not yet complete.
    Invalid,      ///< A ONE_TIME_SUBMIT buffer that completed, or one whose recorded resources changed: only a reset helps.
};

/**
 * @brief   Whether the specification allows a command buffer to go from @p from to @p to.
 *
 * @details Most misuse of a command buffer is a step its lifecycle does not have: beginning it twice, submitting one
 *          that was never ended, resetting one the GPU has not finished with. The validation layer reports each one
 *          when it happens, if it is on; the course's driver, measured in Lesson 59 when the layer let the call
 *          through (a messenger answering VK_FALSE), returns VK_SUCCESS to each. Pure logic over two
 *          states, so the rule is tested without a device.
 *
 * @par What must hold
 * The edges every command buffer has, and no others: Initial to Recording (begin); Recording to Executable (end);
 * Executable to Pending (submit); Pending to Executable (its execution completes) or to Invalid (it completes, begun
 * with ONE_TIME_SUBMIT); Recording or Executable to Invalid (something it may access was destroyed or freed); any state but Pending to
 * Initial (a reset). Two more edges exist only for some buffers, so they are not here: Begin from Executable or
 * Invalid, an implicit reset that only a pool made with RESET_COMMAND_BUFFER allows, and Pending to Pending, a
 * submission of a buffer begun with SIMULTANEOUS_USE that is still pending.
 */
[[nodiscard]] bool IsLegalTransition(RecordingState from, RecordingState to) noexcept;

/**
 * @brief   A command buffer that knows what state it is in.
 *
 * @details Vulkan never says which state a command buffer is in, so the engine keeps it, and checks every step
 *          against the lifecycle (IsLegalTransition's edges) before taking it. It does not own the handle: the pool frees it. It follows only what goes through it,
 *          so a CommandPool::Reset leaves it saying what it said; and it does not take Begin's implicit reset, or a
 *          second submission of a pending SIMULTANEOUS_USE buffer (IsLegalTransition says why).
 */
class CommandBuffer final
{
public:
    CommandBuffer() noexcept = default;
    /// @param handle A buffer allocated from a pool that outlives this object.
    explicit CommandBuffer(VkCommandBuffer handle) noexcept;

    [[nodiscard]] VkCommandBuffer Handle() const noexcept;
    [[nodiscard]] RecordingState State() const noexcept;

    /**
     * @brief   Begins recording, with vkBeginCommandBuffer(MakeCommandBufferBeginInfo(usage, inheritance)), from Initial
     *          only. Refused, with InvalidArgument, in every other state: for Executable and Invalid the message says
     *          to Reset first (Begin never resets); for Recording and Pending, that only an initial one can begin.
     * @param   usage        ONE_TIME_SUBMIT (the default) when the buffer is submitted once and reset — the driver
     *                       may then discard it after execution rather than keep it replayable; SIMULTANEOUS_USE;
     *                       RENDER_PASS_CONTINUE for a secondary buffer.
     * @param   inheritance  What a secondary buffer inherits — with dynamic rendering, a
     *                       VkCommandBufferInheritanceRenderingInfo chained onto it. Null for a primary buffer.
     */
    [[nodiscard]] Core::Result<void> Begin(VkCommandBufferUsageFlags usage = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
                                     const VkCommandBufferInheritanceInfo* inheritance = nullptr);

    /// @brief Ends recording, leaving the buffer executable. Refused, with InvalidArgument, unless recording.
    [[nodiscard]] Core::Result<void> End();

    /// @brief vkResetCommandBuffer, back to Initial, from any state but Pending (refused, with InvalidArgument). The
    ///        buffer's pool must have been made with RESET_COMMAND_BUFFER, as CommandPoolDesc's default is.
    /// @param flags RELEASE_RESOURCES to give the buffer's memory back to its pool.
    [[nodiscard]] Core::Result<void> Reset(VkCommandBufferResetFlags flags = 0u);

    /// @brief Marks the buffer submitted, Executable to Pending. Call after the submission succeeds; from any other
    ///        state it is a bug: FRG_ASSERT, and the state stays.
    void MarkSubmitted() noexcept;

    /// @brief Marks its execution complete, once a fence or semaphore says so: Pending to Executable, or to Invalid
    ///        when it was begun with ONE_TIME_SUBMIT. From any other state it is a bug: FRG_ASSERT, and the state stays.
    void MarkComplete() noexcept;

private:
    VkCommandBuffer           handle_{VK_NULL_HANDLE};
    RecordingState            state_{RecordingState::Initial};
    VkCommandBufferUsageFlags usage_{0u};   ///< what Begin was given: MarkComplete needs ONE_TIME_SUBMIT
};

/// @brief   Declares a command pool setting by setting. Build calls CommandPool::Create.
class CommandPoolBuilder final
{
public:
    /// The class's log category: every member function's LogCategory() says "CommandPool".
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory() noexcept { return {"CommandPool"}; }
    /// Another category, named on the spot.
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory(std::string_view other) noexcept { return {other}; }
    CommandPoolBuilder& SetQueueFamily(uint32_t index);
    CommandPoolBuilder& SetResettable(bool resettable);   ///< each buffer reset on its own: RESET_COMMAND_BUFFER
    CommandPoolBuilder& SetTransient(bool transient);     ///< buffers live briefly: TRANSIENT
    CommandPoolBuilder& SetProtected(bool isProtected);   ///< PROTECTED
    CommandPoolBuilder& AddFlags(VkCommandPoolCreateFlags flags);
    CommandPoolBuilder& AddExtensionStruct(void* structure);
    CommandPoolBuilder& SetDebugName(std::string name);

    [[nodiscard]] const CommandPoolDesc& Desc() const & noexcept { return desc_; }
    [[nodiscard]] CommandPoolDesc Desc() && { return std::move(desc_); }
    [[nodiscard]] Core::Result<CommandPool> Build(const Devices::Device& device) const;

private:
    CommandPoolDesc desc_;
};

} // namespace FRG::Commands