/**
 * @file    Swapchain.hpp
 * @brief   Surface, swapchain and the per-frame acquire-render-present cycle.
 * @details Design discussion: lessons/36-the-swapchain.html
 */
#pragma once

#include <Core/Log.hpp>

#include <Commands/Command.hpp>
#include <Resources/Image.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Core/Result.hpp>
#include <Sync/Sync.hpp>
#include <Core/UniqueHandle.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace FRG::Devices
{
class Device;
class Instance;
} // namespace FRG::Devices

namespace FRG::Presentation
{


/// @brief What the surface reported it can do. Filled from Vulkan; built by
///        hand in tests, which is what makes the choices below testable.
struct SurfaceCapabilities final
{
    uint32_t   minImageCount{0u};
    uint32_t   maxImageCount{0u};   ///< 0 means no limit.
    VkExtent2D currentExtent{};
    VkExtent2D minImageExtent{};
    VkExtent2D maxImageExtent{};
    std::vector<VkSurfaceFormatKHR> formats;
    std::vector<VkPresentModeKHR>   presentModes;
    VkSurfaceTransformFlagsKHR      supportedTransforms{VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR};
    VkSurfaceTransformFlagBitsKHR   currentTransform{VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR};
    VkCompositeAlphaFlagsKHR        supportedCompositeAlpha{VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR};
    VkImageUsageFlags               supportedUsage{VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT};
    uint32_t                        maxImageArrayLayers{1u};
};

/**
 * @brief   Picks a surface format, preferring @p wanted.
 * @details In this order: @p wanted in SRGB_NONLINEAR; @p wanted in any colour space; B8G8R8A8_SRGB or
 *          R8G8B8A8_SRGB; the first the surface lists. Never an error: every surface offers at least one format,
 *          and rendering in the wrong colour space beats not rendering. An empty list gives VK_FORMAT_UNDEFINED.
 * @warning An @c _SRGB format is the third choice because the hardware then encodes on write, which is Lesson 46
 *          done for free and correctly.
 */
[[nodiscard]] VkSurfaceFormatKHR ChooseSurfaceFormat(
    const std::vector<VkSurfaceFormatKHR>& available,
    VkFormat wanted) noexcept;

/**
 * @brief   Picks a present mode, preferring @p wanted.
 * @details @c FIFO is the only mode guaranteed to exist, so it is the
 *          fallback. Asking for @c MAILBOX and silently getting @c FIFO is
 *          correct behaviour, not a failure.
 */
[[nodiscard]] VkPresentModeKHR ChoosePresentMode(
    const std::vector<VkPresentModeKHR>& available,
    VkPresentModeKHR wanted) noexcept;

/**
 * @brief   Clamps a requested image count into what the surface allows.
 * @par What must hold
 * At least @c minImageCount, and no more than @c maxImageCount — except that
 * a maximum of zero means no limit, which a naive clamp turns into "at most
 * zero images" and a swapchain that cannot be created.
 */
[[nodiscard]] uint32_t ChooseImageCount(const SurfaceCapabilities& capabilities,
                                        uint32_t wanted) noexcept;

/**
 * @brief   Resolves the extent, honouring the surface when it dictates one.
 * @details A @c currentExtent of 0xFFFFFFFF means the surface has no opinion
 *          and you choose, clamped to the min and max. Any other value must be
 *          used exactly; ignoring it produces a swapchain the platform rejects
 *          or stretches.
 */
[[nodiscard]] VkExtent2D ChooseExtent(const SurfaceCapabilities& capabilities,
                                      VkExtent2D wanted) noexcept;

/// @brief   The surface format with exactly @p format and @p colorSpace if offered — HDR10 needs its own colour
///          space — and otherwise as ChooseSurfaceFormat(available, format) chooses.
[[nodiscard]] VkSurfaceFormatKHR ChooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& available,
                                                     VkFormat wanted, VkColorSpaceKHR colorSpace) noexcept;

/// @brief   The first of @p preferences the surface offers; FIFO — which every surface must offer — if none is.
[[nodiscard]] VkPresentModeKHR ChoosePresentMode(const std::vector<VkPresentModeKHR>& available,
                                                 std::span<const VkPresentModeKHR> preferences) noexcept;

/// @brief   @p wanted if supported, else the first supported of OPAQUE, PRE_MULTIPLIED, POST_MULTIPLIED, INHERIT.
[[nodiscard]] VkCompositeAlphaFlagBitsKHR ChooseCompositeAlpha(VkCompositeAlphaFlagsKHR supported,
                                                               VkCompositeAlphaFlagBitsKHR wanted) noexcept;

/**
 * @brief   Owns a VkSurfaceKHR.
 * @note    FRG never links a windowing library. You create the surface with
 *          GLFW, SDL or platform calls and hand the handle in. VkSurfaceKHR is
 *          the portability boundary Vulkan already gave us.
 */
class Surface final
{
public:
    /// @brief Adopts a surface created elsewhere; Error{InvalidArgument} for a null one. Destroys it, with
    ///        vkDestroySurfaceKHR on @p instance, when this dies: before the instance goes.
    [[nodiscard]] static Core::Result<Surface> Adopt(const Devices::Instance& instance, VkSurfaceKHR surface);

    ~Surface() = default;
    Surface(const Surface&)            = delete;
    Surface& operator=(const Surface&) = delete;
    Surface(Surface&&) noexcept        = default;
    Surface& operator=(Surface&&) noexcept = default;

    [[nodiscard]] VkSurfaceKHR Handle() const noexcept;

private:
    Surface() = default;

    struct SurfaceDeleter final
    {
        VkInstance owner{VK_NULL_HANDLE};
        void operator()(VkSurfaceKHR handle) const noexcept;
    };

    Core::UniqueHandle<VkSurfaceKHR, SurfaceDeleter> surface_;
};

struct SwapchainDesc final
{
    VkExtent2D                    preferredExtent{};     ///< used when the surface does not dictate one
    VkFormat                      preferredFormat{VK_FORMAT_B8G8R8A8_UNORM};
    VkColorSpaceKHR               preferredColorSpace{VK_COLOR_SPACE_SRGB_NONLINEAR_KHR};
    /// In order of preference. FIFO is always offered, so it is the fallback whatever this says.
    std::vector<VkPresentModeKHR> presentModes{VK_PRESENT_MODE_FIFO_KHR};
    uint32_t                      preferredImageCount{3u};  ///< raised or lowered to the surface's limits
    uint32_t                      framesInFlight{2u};
    bool                          enableDepth{true};
    /// Depth formats to try, in order: the first the device supports as a depth attachment is used.
    std::vector<VkFormat>         depthFormats{VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT};
    /// COLOR_ATTACHMENT, plus TRANSFER_SRC for screenshots, TRANSFER_DST or STORAGE to write it another way.
    VkImageUsageFlags             imageUsage{VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT};
    VkCompositeAlphaFlagBitsKHR   compositeAlpha{VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR};  ///< falls back if unsupported
    /// VK_SURFACE_TRANSFORM_FLAG_BITS_MAX_ENUM_KHR — the default — means the surface's current transform.
    VkSurfaceTransformFlagBitsKHR preTransform{VK_SURFACE_TRANSFORM_FLAG_BITS_MAX_ENUM_KHR};
    bool                          clipped{true};         ///< pixels hidden by other windows need not be drawn
    uint32_t                      arrayLayers{1u};       ///< 2 for stereo
    VkSwapchainCreateFlagsKHR     flags{0u};
    std::vector<uint32_t>         queueFamilies;         ///< graphics and present families, when they differ
    std::vector<void*>            extensionStructs;      ///< extend VkSwapchainCreateInfoKHR
    std::string                   debugName;             ///< the swapchain's name for debuggers and the validation layer
};

/// Every choice a swapchain needs, made against what the surface offers.
struct SwapchainPlan final
{
    VkSurfaceFormatKHR            format{};
    VkPresentModeKHR              presentMode{VK_PRESENT_MODE_FIFO_KHR};
    uint32_t                      imageCount{0u};
    VkExtent2D                    extent{};
    VkCompositeAlphaFlagBitsKHR   compositeAlpha{VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR};
    VkSurfaceTransformFlagBitsKHR transform{VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR};
    bool                          presentModeFellBack{false};  ///< the first preference was not offered
    bool                          formatFellBack{false};       ///< the exact format and colour space were not offered
};

/**
 * @brief   Makes every choice for @p desc against @p capabilities: format and colour space, present mode, image
 *          count, extent, composite alpha, transform.
 * @return  The plan; Error{WindowMinimized} if the extent comes out 0 x 0 — the window is minimised, so wait and
 *          try again; Error{NotSupported} if the surface offers no format or no composite alpha mode, cannot be
 *          used as desc.imageUsage asks (naming the usage it lacks), does not support the transform asked for, or
 *          has too few array layers.
 */
[[nodiscard]] Core::Result<SwapchainPlan> PlanSwapchain(const SurfaceCapabilities& capabilities, const SwapchainDesc& desc);

/// @brief   The VkSwapchainCreateInfoKHR for @p plan on @p surface, replacing @p oldSwapchain if there is one;
///          sharing as for buffers; your structures in pNext. Points into @p desc: keep it alive.
[[nodiscard]] VkSwapchainCreateInfoKHR MakeSwapchainCreateInfo(const SwapchainDesc& desc, const SwapchainPlan& plan,
                                                               VkSurfaceKHR surface, VkSwapchainKHR oldSwapchain) noexcept;

/// @brief   What the log says a swapchain is: "1920 x 1080, VK_FORMAT_B8G8R8A8_SRGB, VK_PRESENT_MODE_MAILBOX_KHR, 3 images".
[[nodiscard]] std::string DescribeSwapchain(const SwapchainPlan& plan);

/**
 * @brief   What a frame needs to record and submit.
 * @details BeginFrame leaves colorImage in COLOR_ATTACHMENT_OPTIMAL and the depth image in DEPTH_ATTACHMENT_OPTIMAL
 *          (DEPTH_STENCIL_ATTACHMENT_OPTIMAL for a format with stencil), both with undefined contents: clear them
 *          or draw over every pixel. EndFrame moves colorImage to PRESENT_SRC_KHR, so leave it in
 *          COLOR_ATTACHMENT_OPTIMAL; a frame that moves it elsewhere (to copy from it, say) moves it back.
 */
struct FrameContext final
{
    VkCommandBuffer commandBuffer{VK_NULL_HANDLE};
    VkImage         colorImage{VK_NULL_HANDLE};
    VkImageView     colorView{VK_NULL_HANDLE};
    VkImage         depthImage{VK_NULL_HANDLE};   ///< VK_NULL_HANDLE without depth, as depthView
    VkImageView     depthView{VK_NULL_HANDLE};
    VkExtent2D      extent{};
    uint32_t        imageIndex{0u};
    uint32_t        frameIndex{0u};
};

/**
 * @brief   Manages the swapchain and paces frames.
 *
 * @warning The synchronisation detail that catches everyone: the
 *          image-available semaphore belongs to the frame in flight, but the
 *          render-finished semaphore must belong to the swapchain *image*.
 *          Core Vulkan never says when a present has finished waiting on its
 *          semaphore (VK_EXT_swapchain_maintenance1, and its KHR version, add a
 *          fence for it), except that once the image it presented is acquired
 *          again, and that acquire's
 *          semaphore waited on, the present is done. So a semaphore per image is
 *          signalled again only after that. One per frame slot is safe only once
 *          the image it was last presented with has been acquired again and waited
 *          on; it can be signalled while a present still waits on it when its slot
 *          comes round before that, which is common when the image count differs
 *          from the frame count. The validation layer reports it from Vulkan SDK
 *          1.4.313 on, as VUID-vkQueueSubmit-pSignalSemaphores-00067 (vkQueueSubmit's
 *          VUID; vkQueueSubmit2 may report its own), or with the message "your
 *          VkSemaphore is being signaled by VkQueue, but it may still be in use by
 *          VkSwapchainKHR". The course's measurements (layer 1.4.357) ran on a
 *          window's surface that returned image 0 to every acquire while each
 *          frame was presented before the next, where the case never arises:
 *          Lesson 36, Step 4 (Lesson 37, Step 5 works the case out by numbers).
 */
class Swapchain final
{
public:
    /**
     * @brief   Creates the swapchain @p desc describes on @p surface, its image views, a depth image if asked, and
     *          the per-frame resources.
     * @par What must hold
     * The swapchain follows PlanSwapchain's plan for the surface's capabilities as they are now, made from
     * MakeSwapchainCreateInfo with no old swapchain, and is named desc.debugName; a negative result from
     * vkCreateSwapchainKHR is VulkanCallFailed, logged and returned. Each of its images is wrapped with a view
     * (Image::Wrap) and has a render-finished semaphore of its own. With depth, the depth image is in the first of
     * desc.depthFormats the device supports as a depth attachment. The frame slots (a command pool and buffer, an
     * image-available semaphore, a fence made signalled) are made once. Recreate does the same with the current
     * swapchain as the old one, and keeps the slots.
     * Each failure is logged once, where it is found. An error from Image::Wrap, Semaphore::Create, Image::Create,
     * CommandPool::Create or Fence::Create has been logged by that function (a failed allocation, by the allocator):
     * it is returned with a frame added (Error::Context), and not logged again. What nothing below logs is logged at
     * Error here, and returned: a plan's refusal, a negative vkCreateSwapchainKHR, FindSupportedFormat's NotSupported
     * and AllocatePrimary's error. A plan's WindowMinimized is not a failure: returned, and not logged.
     * @par What to log
     * Info: "Swapchain created: " + DescribeSwapchain of the plan with the image count Vulkan made; on Recreate, "Swapchain recreated: ...". A Warning for
     * each fallback: "Present mode VK_PRESENT_MODE_MAILBOX_KHR is not offered: using VK_PRESENT_MODE_FIFO_KHR".
     * Failure: each once, where it is found (above); WindowMinimized is not logged.
     */
    [[nodiscard]] static Core::Result<Swapchain> Create(const Devices::Device& device,
                                                  GpuMemory::MemoryAllocator& allocator,   ///< holds the depth image, as for any image
                                                  const Surface& surface,
                                                  const SwapchainDesc& desc);

    /// Waits for the device first: destroying a fence or semaphore a frame in flight still uses is an error. The
    /// usual way, not a guaranteed one: a present signals no fence, so no wait covers its semaphore (Lesson 36, Step 18).
    ~Swapchain();
    Swapchain(const Swapchain&)            = delete;
    Swapchain& operator=(const Swapchain&) = delete;
    Swapchain(Swapchain&&) noexcept        = default;
    Swapchain& operator=(Swapchain&&) noexcept = default;

    [[nodiscard]] VkFormat   ColorFormat() const noexcept;
    [[nodiscard]] VkFormat   DepthFormat() const noexcept;
    [[nodiscard]] VkExtent2D Extent() const noexcept;
    [[nodiscard]] uint32_t   ImageCount() const noexcept;

    /**
     * @brief   Waits for a free frame slot, acquires an image, begins recording.
     * @return  The frame's context, or an error. @c ErrorCode::NotSupported is
     *          returned when the swapchain is out of date and you should call
     *          @ref Recreate and skip this frame.
     * @par What must hold
     * This slot's fence is waited on before the slot is used, and reset only after an image is acquired: reset first,
     * an acquire that fails leaves it unsignalled for good, so the next BeginFrame waits on it for ever, the first time
     * a window resizes. The slot's command pool is then reset, and the frame's command buffer is recording, with the
     * two barriers FrameContext promises already in it. The colour image from UNDEFINED to COLOR_ATTACHMENT_OPTIMAL,
     * its source half COLOR_ATTACHMENT_OUTPUT with no access: the stage EndFrame's submit waits on the acquire
     * semaphore at, so the layout change waits until the presentation engine has finished reading the image
     * (TransitionImage's UNDEFINED row names no stage: a hazard). With depth, the depth image from UNDEFINED to its
     * attachment layout, its source half EARLY_ and LATE_FRAGMENT_TESTS with DEPTH_STENCIL_ATTACHMENT_WRITE: one depth
     * image serves every frame in flight, and the frame before may still be writing it. Destination halves as
     * ComputeBarrierMasks gives them.
     * Two results of @c vkAcquireNextImageKHR need separating: @c VK_ERROR_OUT_OF_DATE_KHR is Error{NotSupported},
     * recreate and skip the frame, while @c VK_SUBOPTIMAL_KHR gives the frame: the image is usable, and you should
     * recreate afterwards. Treating both as fatal produces a renderer that dies when the window is resized.
     */
    [[nodiscard]] Core::Result<FrameContext> BeginFrame();

    /// @brief Ends recording, submits, and presents.
    /**
     * @par What must hold
     * The recording ends with the colour image moved from COLOR_ATTACHMENT_OPTIMAL to PRESENT_SRC_KHR
     * (TransitionImage). The submission waits on this frame's image-available semaphore at COLOR_ATTACHMENT_OUTPUT,
     * signals the image's render-finished semaphore at ALL_COMMANDS, and signals the slot's fence; the present waits on
     * that semaphore. Once presented, the next frame is the next slot's, whatever the present returns.
     * @c VK_ERROR_OUT_OF_DATE_KHR or @c VK_SUBOPTIMAL_KHR from the present: Error{NotSupported}, so the caller
     * recreates.
     * @warning Note which semaphore is indexed by what. The wait is per frame
     * slot; the signal is per swapchain image. Using the frame index for both
     * is the bug Lesson 37 takes apart; it appears when a slot acquires an image other than the one it last
     * presented.
     */
    [[nodiscard]] Core::Result<void> EndFrame(const FrameContext& frame);

    /// @brief Rebuilds for a new size. Waits for the device to go idle first.
    [[nodiscard]] Core::Result<void> Recreate(VkExtent2D newExtent);

    /// @brief  The VkSwapchainKHR itself, for code that acquires and presents on its own (the framework, Lesson 37).
    [[nodiscard]] VkSwapchainKHR Handle() const noexcept;

    /// @brief  The swapchain's images, wrapped (Image::Wrap): image i is the one vkAcquireNextImageKHR's index i names.
    ///         Recreate replaces them: a span from before it dangles.
    [[nodiscard]] std::span<const Resources::Image> Images() const noexcept;

private:
    Swapchain() = default;

    struct SwapchainDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkSwapchainKHR handle) const noexcept;
    };

    /// Per frame in flight: a slot the CPU can be working in.
    struct FrameResources final
    {
        Commands::CommandPool     commandPool;     ///< the engine's, so it is destroyed; a raw handle here never was
        VkCommandBuffer commandBuffer{VK_NULL_HANDLE};
        Sync::Semaphore       imageAvailable;
        Sync::Fence     inFlight;
    };

    /// What Create and Recreate share: plan, create (replacing @p old), wrap the images, make the depth image and frames.
    [[nodiscard]] Core::Result<void> Build(VkExtent2D extent, VkSwapchainKHR old);

    const Devices::Device* device_{nullptr};
    GpuMemory::MemoryAllocator* allocator_{nullptr};           ///< Recreate makes a new depth image
    VkSurfaceKHR  surface_{VK_NULL_HANDLE};         ///< Recreate reads its capabilities again
    SwapchainDesc desc_;                            ///< Recreate plans again from it
    Core::UniqueHandle<VkSwapchainKHR, SwapchainDeleter> swapchain_;
    std::vector<Resources::Image>       images_;
    std::optional<Resources::Image>     depthImage_;           ///< Image has no public default: optional, as depth itself is
    std::vector<Sync::Semaphore>   renderFinished_;   ///< One per image, not per frame.
    std::vector<FrameResources> frames_;
    uint32_t                 frameIndex_{0u};
    VkExtent2D               extent_{};
    VkFormat                 colorFormat_{VK_FORMAT_UNDEFINED};
    VkFormat                 depthFormat_{VK_FORMAT_UNDEFINED};
};

/// @brief   Declares a swapchain setting by setting. Build calls Swapchain::Create, which logs.
class SwapchainBuilder final
{
public:
    /// The class's log category: every member function's LogCategory() says "Swapchain".
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory() noexcept { return {"Swapchain"}; }
    /// Another category, named on the spot.
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory(std::string_view other) noexcept { return {other}; }
    SwapchainBuilder& SetExtent(uint32_t width, uint32_t height);
    SwapchainBuilder& SetFormat(VkFormat format, VkColorSpaceKHR colorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR);
    /// In order of preference; the first call replaces the default (FIFO), which stays the fallback regardless.
    SwapchainBuilder& AddPresentMode(VkPresentModeKHR mode);
    SwapchainBuilder& SetImageCount(uint32_t count);                        ///< 0 is a bug
    SwapchainBuilder& SetFramesInFlight(uint32_t frames);                   ///< 0 is a bug
    SwapchainBuilder& SetDepth(bool enabled);   ///< a depth image the size of the swapchain, remade with it; on by default
    /// Depth formats to try, in order; the first call replaces the defaults.
    SwapchainBuilder& AddDepthFormat(VkFormat format);
    SwapchainBuilder& AddUsage(VkImageUsageFlags usage);                    ///< ORed with COLOR_ATTACHMENT
    SwapchainBuilder& SetCompositeAlpha(VkCompositeAlphaFlagBitsKHR alpha);   ///< how the window's alpha blends with what is behind it; opaque by default, and a fallback if unsupported
    SwapchainBuilder& SetPreTransform(VkSurfaceTransformFlagBitsKHR transform);   ///< the rotation applied at present; unset, the surface's current one
    SwapchainBuilder& SetClipped(bool clipped);   ///< pixels hidden by other windows need not be drawn; on by default
    SwapchainBuilder& SetArrayLayers(uint32_t layers);                      ///< 0 is a bug
    SwapchainBuilder& AddFlags(VkSwapchainCreateFlagsKHR flags);
    SwapchainBuilder& AddQueueFamily(uint32_t index);                       ///< the same family twice is a bug
    SwapchainBuilder& AddExtensionStruct(void* structure);
    SwapchainBuilder& SetDebugName(std::string name);

    [[nodiscard]] const SwapchainDesc& Desc() const & noexcept { return desc_; }
    [[nodiscard]] SwapchainDesc Desc() && { return std::move(desc_); }
    [[nodiscard]] Core::Result<Swapchain> Build(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator, const Surface& surface) const;

private:
    SwapchainDesc desc_;
    bool          presentModesSet_{false};
    bool          depthFormatsSet_{false};
};

} // namespace FRG::Presentation