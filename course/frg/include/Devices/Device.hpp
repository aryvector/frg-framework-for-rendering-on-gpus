/**
 * @file    Device.hpp
 * @brief   The logical device and its queues.
 * @details Design discussion: lessons/06-device-and-features.html
 */
#pragma once

#include <Core/Log.hpp>
#include <Devices/PhysicalDevice.hpp>
#include <Core/Result.hpp>
#include <Core/UniqueHandle.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace FRG::Devices
{

class Instance;

/// @brief Optional device features, requested by name rather than by struct.
struct DeviceFeatures final
{
    bool dynamicRendering{true};   ///< Vulkan 1.3. FRG assumes this everywhere.
    bool synchronization2{true};   ///< Vulkan 1.3.
    /// Vulkan 1.3, which every 1.3 device has. glslang 15.4 and later compile discard to OpDemoteToHelperInvocation
    /// for SPIR-V 1.6 (Vulkan 1.3), and a shader module with that instruction needs this feature. No setter: SetFeatures.
    bool shaderDemoteToHelperInvocation{true};
    bool timelineSemaphores{false};///< Vulkan 1.2.
    bool bufferDeviceAddress{false};
    bool descriptorIndexing{false};  ///< BindlessTable: update-after-bind, partially bound, variable-count runtime arrays, non-uniform indexing.
    bool shaderFloat16{false};
    bool viewportIndexFromVertex{false}; ///< shaderOutputViewportIndex + Layer.
    bool multiview{false};
    // Vulkan 1.0's own features (VkPhysicalDeviceFeatures): Lesson 23's,
    bool fillModeNonSolid{false};  ///< polygon modes LINE and POINT
    bool wideLines{false};         ///< a line width other than 1
    bool largePoints{false};       ///< a point size other than 1
    // Lesson 24's,
    bool depthClamp{false};          ///< depth clamp instead of near and far clipping
    bool shaderClipDistance{false};  ///< gl_ClipDistance in shaders
    bool shaderCullDistance{false};  ///< gl_CullDistance in shaders
    // Lesson 25's,
    bool depthBiasClamp{false};      ///< a depth bias clamp other than 0
    // Lesson 26's,
    bool samplerAnisotropy{false};   ///< samplers with anisotropic filtering
    bool imageCubeArray{false};      ///< image views of type CUBE_ARRAY
    // and Lesson 45's.
    bool sampleRateShading{false};   ///< sample shading in a pipeline, and gl_SampleID or gl_SamplePosition in a shader
    bool alphaToOne{false};          ///< alpha replaced by 1 after alpha to coverage
};

struct DeviceDesc final
{
    VkPhysicalDevice   physicalDevice{VK_NULL_HANDLE};
    uint32_t           queueFamilyIndex{0u};
    DeviceFeatures     features;
    std::vector<std::string> requiredExtensions;
    std::vector<std::string> optionalExtensions;
    /// The queue's priority, from 0 to 1.
    float              queuePriority{1.0f};
    /// Structures of your own that extend VkDeviceCreateInfo — a feature structure the engine has no
    /// setter for, say VkPhysicalDeviceRayQueryFeaturesKHR — chained in this order, in front of the
    /// engine's own feature structures. A VkPhysicalDeviceFeatures2 (Lesson 23), VkPhysicalDeviceVulkan11Features,
    /// 12Features or 13Features of yours is not chained: its requests are merged into the engine's structure of that
    /// type, so it must not point at more structures (pNext null: give each to AddExtensionStruct). Not a
    /// structure whose features a Vulkan version took in (VkPhysicalDeviceMaintenance4Features, say):
    /// with the engine's VkPhysicalDeviceVulkan13Features in the chain, Vulkan forbids it
    /// (VUID-VkDeviceCreateInfo-pNext-06532); set the field in a Vulkan13Features of yours instead.
    /// Each must live until Create returns.
    std::vector<void*> extensionStructs;
    /**
     * @brief   Lesson 59: a second queue, for compute, of a family other than @c queueFamilyIndex's, where the GPU has
     *          one (FindSeparateComputeFamily). Off by default.
     * @par What must hold
     * Create makes the second queue only when this is true and such a family exists. A GPU without one is not an
     * error: the device has one queue, and Device::ComputeQueue gives the graphics queue.
     */
    bool               asyncCompute{false};
};

/**
 * @brief   Lesson 59: the queue create-infos Device::Create gives vkCreateDevice: one for @p desc's family, and a
 *          second for @p computeFamily when there is one.
 * @param   computeFamily  The family of the compute queue of its own (FindSeparateComputeFamily's answer), or none.
 * @return  One or two VkDeviceQueueCreateInfo, the graphics family's first.
 *
 * @par What must hold
 * The first asks for one queue of @c desc.queueFamilyIndex; the second, only when @p computeFamily has a value other
 * than @c desc.queueFamilyIndex, for one queue of @p computeFamily: a family once for each set of flags, and these have none
 * (VUID-VkDeviceCreateInfo-queueFamilyIndex-02802), so a compute family equal to the graphics one adds nothing. Each
 * has its sType, no pNext, no flags, a queue count of 1, and points its priorities at @c desc.queuePriority: the one
 * priority both queues share, which lives as long as @p desc (until Create returns).
 * @details A pure function, so the two-family case is tested here, on made-up families, though the course's GPU has
 *          one family and Create never takes that path on it.
 */
[[nodiscard]] std::vector<VkDeviceQueueCreateInfo> MakeQueueCreateInfos(const DeviceDesc& desc,
                                                                       std::optional<uint32_t> computeFamily);

/// @brief A queue plus the family it came from.
class Queue final
{
public:
    Queue() = default;
    Queue(VkQueue handle, uint32_t familyIndex) noexcept
        : handle_{handle}, familyIndex_{familyIndex} {}

    [[nodiscard]] VkQueue  Handle() const noexcept { return handle_; }
    /// the queue family this queue belongs to: command pools for it are made for this family
    [[nodiscard]] uint32_t FamilyIndex() const noexcept { return familyIndex_; }

    /**
     * @brief   Submits work and optionally signals a fence.
     * @par What must hold
     * One vkQueueSubmit2 of @p submit, signalling @p fence when there is one. Its result is returned, not ignored,
     * which is the point: a lost device shows up here first. As FRG_CHECK returns them, and without logging: a negative
     * VkResult is VulkanCallFailed (so is a submission the validation layer stopped: under a messenger that returns
     * VK_TRUE, as the tests' does, vkQueueSubmit2 returns VK_ERROR_VALIDATION_FAILED_EXT); an error the layer
     * reported during a call it let through (FRG's own messenger returns VK_FALSE) is ValidationFailed, though the
     * driver took the submission.
     */
    [[nodiscard]] Core::Result<void> Submit(const VkSubmitInfo2& submit,
                                      VkFence fence = VK_NULL_HANDLE) const;

    /// @brief Blocks until every submission to this queue has completed.
    [[nodiscard]] Core::Result<void> WaitIdle() const;

private:
    VkQueue  handle_{VK_NULL_HANDLE};
    uint32_t familyIndex_{0u};
};

/**
 * @brief   Owns a VkDevice.
 * @warning Must outlive every object created from it. Destruction order is the
 *          reverse of creation, which C++ scope rules give you for free if you
 *          declare things in the order you create them.
 */
class Device final
{
public:
    /**
     * @brief Creates the logical device and retrieves its queue.
     * @par What must hold
     * The device has the features @c desc.features asks for and the ones your structures in @c desc.extensionStructs
     * ask for, and no others: only what was asked for is chained, since enabling a feature you do not use can cost
     * performance. The engine's feature structures go in a FeatureChain, each only where the device's API version knows
     * it (CanChainVulkan11Features and the others). @c desc.extensionStructs reach vkCreateDevice in front of that
     * chain, in order (LinkExtensionStructs, with the chain's head as the tail), and not through the FeatureChain,
     * which takes each type once, while Vulkan lets a few repeat (VkDevicePrivateDataCreateInfo).
     * A Vulkan 1.1, 1.2 or 1.3 feature structure of yours is the exception: its requests are merged into the engine's
     * own structure of that type, and checked like the rest. Chained twice, it would be invalid usage (layer 1.4.357
     * reports VUID-VkDeviceCreateInfo-sType-unique; under FRG's messenger lavapipe still made the device, but what a
     * driver does with it is undefined; under the tests' messenger the layer stops the call and no device is made);
     * refused, no one could ask for vulkanMemoryModel or maintenance4.
     * Vulkan 1.0's features (Lesson 23) are checked against what the device reports and enabled through a
     * VkPhysicalDeviceFeatures2 in the chain, with a VkPhysicalDeviceFeatures2 of yours merged into it the same way
     * (pEnabledFeatures stays null: Vulkan forbids it beside a VkPhysicalDeviceFeatures2,
     * VUID-VkDeviceCreateInfo-pNext-00373).
     * A feature of @c desc.features, or of a merged structure, that the device lacks is FeatureUnsupported. A merged
     * structure (that one, or Vulkan 1.1, 1.2 or 1.3 features) whose pNext is not null is InvalidArgument: its chain
     * would be lost. A type twice in @c desc.extensionStructs that MayRepeatInChain says no to is InvalidArgument (a
     * DeviceDesc filled by hand never met AppendExtensionStruct). A required extension the device lacks is
     * ExtensionMissing. The device has one queue, of @c desc.queuePriority: GraphicsQueue, queue 0 of
     * @c desc.queueFamilyIndex. With @c desc.asyncCompute (Lesson 59) it has a second when FindSeparateComputeFamily,
     * given the GPU's families and @c desc.queueFamilyIndex, finds a family: queue 0 of that family, of the same
     * priority, asked for in a VkDeviceQueueCreateInfo of its own (MakeQueueCreateInfos; a family once for each set of flags,
     * VUID-VkDeviceCreateInfo-queueFamilyIndex-02802); ComputeQueue gives it. When none is found, the device has one
     * queue, as without @c desc.asyncCompute. A negative VkResult from vkCreateDevice is VulkanCallFailed, logged and
     * returned: checked by hand, because FRG_CHECK would return it from Create before Create could log it.
     *
     * @par What to log
     * On success, one Info line: "Device created: NVIDIA GeForce RTX 3060, 3 extensions,
     * queue family 0", followed by ", compute queue family 1" when the device has a compute queue of its own (Lesson
     * 59), and by nothing more when it has not. On failure, the error, once, then return it.
     */
    [[nodiscard]] static Core::Result<Device> Create(const Instance& instance,
                                               const DeviceDesc& desc);

    ~Device() = default;
    Device(const Device&)            = delete;
    Device& operator=(const Device&) = delete;
    Device(Device&&) noexcept        = default;
    Device& operator=(Device&&) noexcept = default;

    [[nodiscard]] VkDevice         Handle() const noexcept;
    [[nodiscard]] VkPhysicalDevice PhysicalHandle() const noexcept;
    [[nodiscard]] const Queue&     GraphicsQueue() const noexcept;

    /**
     * @brief   Lesson 59: the queue for compute work beside the frame's. The compute queue Create made, when
     *          DeviceDesc::asyncCompute asked for one and the GPU has a family for it; otherwise GraphicsQueue.
     * @par What must hold
     * Always a queue of this device, never one with a null handle: an app gives its compute work to ComputeQueue() and
     * runs on every GPU, on a queue of its own where there is one and on the graphics queue where there is not. Its
     * FamilyIndex() is the family to make that work's command pools for.
     */
    [[nodiscard]] const Queue&     ComputeQueue() const noexcept;

    /**
     * @brief   Lesson 59: whether ComputeQueue is a queue of its own, of a family other than GraphicsQueue's.
     * @par What must hold
     * True exactly when Create made the second queue. Then the two families differ: a resource made with
     * VK_SHARING_MODE_EXCLUSIVE that moves between the two queues needs a queue family ownership transfer, a release
     * on the queue it leaves and an acquire on the queue it goes to (NeedsOwnershipTransfer, given the two
     * FamilyIndex() values, says the same); and work on the two queues may run at the same time, if the GPU so chooses.
     * False: ComputeQueue is GraphicsQueue, and nothing moves between families.
     */
    [[nodiscard]] bool             HasAsyncComputeQueue() const noexcept;
    [[nodiscard]] const DeviceFeatures& EnabledFeatures() const noexcept;
    /// @brief The Vulkan 1.2 features the device was made with, however they were asked for: DeviceBuilder's setters, or
    ///        a VkPhysicalDeviceVulkan12Features of yours merged in (as DeviceFeatureSet's are). pNext is null. Every
    ///        feature VK_FALSE on a device below Vulkan 1.2. BindlessTable::Create reads it (Lesson 42).
    [[nodiscard]] const VkPhysicalDeviceVulkan12Features& EnabledVulkan12Features() const noexcept { return enabledVulkan12_; }

    /// @brief Blocks until the device is completely idle: at shutdown, and before destroying what a frame in flight
    ///        may still use (Swapchain::Recreate). Never once a frame: it stops the CPU and GPU overlapping.
    [[nodiscard]] Core::Result<void> WaitIdle() const;

    /**
     * @brief   Names @p handle, an object of @p type made from this device, for debuggers such as RenderDoc and for the
     *          validation layer: a message that names the object then shows the name beside its handle
     *          ("VkBuffer 0x120000000012[counts]" with layer 1.4.357), and a message's list of the objects it is
     *          about carries it too (pObjects[i].pObjectName), even when the message's text names no object.
     * @details Does nothing when @p name is empty (an empty name would remove the object's name), when @p handle is 0
     *          (naming it breaks VUID-vkSetDebugUtilsObjectNameEXT-pNameInfo-02588), or when the instance was made
     *          without VK_EXT_debug_utils (no validation): vkGetDeviceProcAddr then gives no
     *          vkSetDebugUtilsObjectNameEXT. A name is a convenience, never a reason to fail, so nothing is returned.
     * @par What must hold
     * Otherwise vkSetDebugUtilsObjectNameEXT, found with vkGetDeviceProcAddr, names the object of @p type and @p handle
     * with @p name as a null-terminated string: a string_view need not end in a zero byte.
     */
    void SetObjectName(VkObjectType type, uint64_t handle, std::string_view name) const noexcept;

    /**
     * @brief   Finds a memory type satisfying @p properties.
     * @param   typeBits    The bitmask from a VkMemoryRequirements.
     * @param   properties  Flags the type must have, e.g. HOST_VISIBLE.
     * @return  The index, or an error naming what could not be satisfied.
     *
     * @par What must hold
     * The index is that of the first entry of VkPhysicalDeviceMemoryProperties::memoryTypes whose bit is set in
     * @p typeBits and that has every requested property: Vulkan orders types so earlier ones are preferable. When none
     * qualifies, NotSupported, naming @p typeBits and @p properties.
     */
    [[nodiscard]] Core::Result<uint32_t> FindMemoryType(uint32_t typeBits,
                                                  VkMemoryPropertyFlags properties) const;

    /**
     * @brief   First format in @p candidates supporting @p features.
     * @param   tiling  Optimal for render targets, Linear for CPU-readable images.
     * @return  The format, or an error listing what was tried.
     * @details Format support varies by device, so a hardcoded format is a
     *          portability bug waiting for different hardware.
     */
    [[nodiscard]] Core::Result<VkFormat> FindSupportedFormat(
        const std::vector<VkFormat>& candidates,
        VkImageTiling tiling,
        VkFormatFeatureFlags features) const;

    /**
     * @brief   A depth format this device can use as a depth attachment, with optimal tiling: the first of D32_SFLOAT,
     *          D32_SFLOAT_S8_UINT and D24_UNORM_S8_UINT that it supports.
     * @details The answer may carry stencil: D32_SFLOAT has none, the other two do. Resources::AspectFromFormat
     *          (Lesson 26) says which: DEPTH, or DEPTH | STENCIL. An attachment may be both aspects, but an image
     *          sampled in a shader (a shadow map) needs a view of one aspect only (VUID-VkDescriptorImageInfo-imageView-01976):
     *          ImageBuilder's SetFormat gives a combined format both, so call SetAspect(VK_IMAGE_ASPECT_DEPTH_BIT) after it.
     */
    [[nodiscard]] Core::Result<VkFormat> FindSupportedDepthFormat() const;

    /// @brief Raw properties, for limits not surfaced elsewhere.
    [[nodiscard]] const VkPhysicalDeviceProperties& Properties() const noexcept;

    /// @brief Highest sample count both colour and depth support.
    [[nodiscard]] VkSampleCountFlagBits MaxUsableSampleCount() const noexcept;

private:
    Device() = default;

    struct DeviceDeleter final
    {
        void operator()(VkDevice handle) const noexcept;
    };

    Core::UniqueHandle<VkDevice, DeviceDeleter> device_;
    VkPhysicalDevice physical_{VK_NULL_HANDLE};
    Queue            graphicsQueue_;
    Queue            computeQueue_;   ///< Lesson 59: queue 0 of another family, for compute; a null handle when there is none
    DeviceFeatures   enabledFeatures_;
    VkPhysicalDeviceVulkan12Features enabledVulkan12_{};   ///< kept by Create (it assigns the whole structure); only its features are read
    VkPhysicalDeviceProperties properties_{};   ///< Read once at creation; Properties() returns a reference to it.
};

/**
 * @brief   Declares what a device must have and should enable, then chooses a GPU and creates it.
 * @details Every field of DeviceDesc, and every requirement selection checks, has a setter. A
 *          required extension is added to both — selection only picks a GPU that has it, creation
 *          enables it — so the two can never disagree.
 *
 *          Build: unless SetPhysicalDevice named one, describe every GPU (DescribePhysicalDevice), pick
 *          the best that meets Requirements() (SelectBestDevice) and use the queue family its verdict
 *          found (ScoreDevice), unless SetQueueFamily named one; then Device::Create with them.
 *
 *          Logging — whoever produces an error logs it, once. Build logs, at Info, the GPU it chose
 *          and why ("Selected NVIDIA GeForce RTX 3060: discrete, Vulkan 1.3, queue family 0"); if none
 *          qualifies, it logs and returns an error carrying DescribeRejections — every GPU and what
 *          it lacked. Device::Create logs its own success or failure; Build does not repeat it.
 */
class DeviceBuilder final
{
public:
    /// The class's log category: every member function's LogCategory() says "Device".
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory() noexcept { return {"Device"}; }
    /// Another category, named on the spot.
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory(std::string_view other) noexcept { return {other}; }
    DeviceBuilder& SetPhysicalDevice(VkPhysicalDevice device);   ///< yours: selection is skipped
    DeviceBuilder& SetSurface(VkSurfaceKHR surface);             ///< presentation is checked against it
    DeviceBuilder& SetQueueFamily(uint32_t index);               ///< yours: selection's choice is not used
    DeviceBuilder& SetQueuePriority(float priority);             ///< 0 to 1; outside it, FRG_ASSERT
    DeviceBuilder& SetMinimumApiVersion(ApiVersion version);   ///< devices that support less than this Vulkan version are rejected
    DeviceBuilder& SetPresentRequired(bool required);   ///< require a queue family that can present to the surface; false for work with no window
    DeviceBuilder& SetComputeRequired(bool required);   ///< require a queue family with compute; ray tracing and compute apps set it
    /**
     * @brief   Lesson 59: asks for a second queue, for compute, of another family where the GPU has one
     *          (DeviceDesc::asyncCompute). Given: it sets the field.
     * @par What must hold
     * Selection is not changed by it: a GPU without such a family is chosen as before, and its device has one queue.
     */
    DeviceBuilder& SetAsyncCompute(bool wanted) noexcept { desc_.asyncCompute = wanted; return *this; }
    DeviceBuilder& AddRequiredSubgroupOps(SubgroupOps ops);      ///< ORed into what is there
    DeviceBuilder& AddRequiredExtension(std::string name);       ///< required by selection, enabled by creation
    DeviceBuilder& AddOptionalExtension(std::string name);       ///< enabled if the chosen GPU has it

    DeviceBuilder& SetDynamicRendering(bool enabled);   ///< Vulkan 1.3's rendering without render passes; on by default, and FRG assumes it everywhere
    DeviceBuilder& SetSynchronization2(bool enabled);   ///< Vulkan 1.3's barriers and submits (vkQueueSubmit2); on by default
    DeviceBuilder& SetTimelineSemaphores(bool enabled);   ///< Vulkan 1.2's counting semaphores (Lesson 59); off by default
    DeviceBuilder& SetBufferDeviceAddress(bool enabled);
    DeviceBuilder& SetDescriptorIndexing(bool enabled);   ///< BindlessTable needs it; it lives in the same Vulkan 1.2 structure as device addresses
    DeviceBuilder& SetShaderFloat16(bool enabled);   ///< 16-bit floats in shaders (Lesson 153); off by default
    DeviceBuilder& SetViewportIndexFromVertex(bool enabled);   ///< gl_ViewportIndex and gl_Layer written by vertex shaders; off by default
    DeviceBuilder& SetMultiview(bool enabled);   ///< one draw into several views, as for stereo; off by default
    DeviceBuilder& SetFillModeNonSolid(bool enabled);   ///< polygon modes LINE and POINT (Lesson 23); off by default
    DeviceBuilder& SetWideLines(bool enabled);          ///< line widths other than 1 (Lesson 23); off by default
    DeviceBuilder& SetLargePoints(bool enabled);        ///< point sizes other than 1 (Lesson 23); off by default
    DeviceBuilder& SetDepthClamp(bool enabled);         ///< the depthClamp feature, which GraphicsPipelineBuilder::SetDepthClamp needs (Lesson 24); off by default
    DeviceBuilder& SetShaderClipDistance(bool enabled); ///< gl_ClipDistance (Lesson 24); off by default
    DeviceBuilder& SetShaderCullDistance(bool enabled); ///< gl_CullDistance (Lesson 24); off by default
    DeviceBuilder& SetDepthBiasClamp(bool enabled);     ///< a depth bias clamp other than 0 (Lesson 25); off by default
    DeviceBuilder& SetSamplerAnisotropy(bool enabled);  ///< anisotropic filtering in samplers (Lesson 26); off by default
    DeviceBuilder& SetImageCubeArray(bool enabled);     ///< views of type CUBE_ARRAY, which ImageBuilder::Build needs (Lesson 26); off by default
    DeviceBuilder& SetSampleRateShading(bool enabled);  ///< sample shading, and gl_SampleID or gl_SamplePosition (Lesson 45); off by default
    DeviceBuilder& SetAlphaToOne(bool enabled);         ///< alpha replaced by 1 after alpha to coverage (Lesson 45); off by default
    DeviceBuilder& SetFeatures(const DeviceFeatures& features);  ///< all of them at once

    /// A structure of yours chained into VkDeviceCreateInfo::pNext (see DeviceDesc::extensionStructs for
    /// which kinds). Null, the same structure twice, or a type Vulkan allows only once twice: FRG_ASSERT
    /// (AppendExtensionStruct).
    DeviceBuilder& AddExtensionStruct(void* structure);

    /// What the setters built — by reference from a builder you keep, by value from a temporary.
    [[nodiscard]] const DeviceDesc& Desc() const & noexcept { return desc_; }
    [[nodiscard]] DeviceDesc Desc() && { return std::move(desc_); }
    /// everything Build will select a physical device against
    [[nodiscard]] const DeviceRequirements& Requirements() const & noexcept { return requirements_; }
    [[nodiscard]] DeviceRequirements Requirements() && { return std::move(requirements_); }
    /// Whether SetPhysicalDevice or SetQueueFamily chose, so Build must not.
    [[nodiscard]] bool PhysicalDeviceChosen() const noexcept { return physicalChosen_; }
    /// whether the queue family was fixed by hand rather than chosen by Build
    [[nodiscard]] bool QueueFamilyChosen() const noexcept { return queueChosen_; }

    [[nodiscard]] Core::Result<Device> Build(const Instance& instance) const;

private:
    DeviceDesc         desc_;
    DeviceRequirements requirements_;
    VkSurfaceKHR       surface_{VK_NULL_HANDLE};
    bool               physicalChosen_{false};
    bool               queueChosen_{false};
};

} // namespace FRG::Devices