/**
 * @file    Image.hpp
 * @brief   A VkImage, its memory and a default view; the barriers that move an image from layout to layout, and the one
 *          that makes the GPU's writes readable by the CPU.
 * @details Design discussion: lessons/26-images-and-layouts.html
 *
 *          The barriers are synchronization2's (VkImageMemoryBarrier2, vkCmdPipelineBarrier2), which the engine's
 *          devices enable (DeviceFeatures::synchronization2, on by default).
 *
 *          Uploading pixels into an image: Resources/ImageView.hpp has MakeBufferImageCopy (the region of a
 *          buffer-to-image copy), and RecordBufferToImage and RecordMipChain (a whole upload, and a mip chain).
 */
#pragma once

#include <Core/Log.hpp>

#include <GpuMemory/MemoryAllocator.hpp>
#include <Core/Result.hpp>
#include <Core/UniqueHandle.hpp>

#include <vulkan/vulkan.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::Commands
{
class CommandPool;
} // namespace FRG::Commands

namespace FRG::Resources
{


struct ImageDesc final
{
    VkImageType           type{VK_IMAGE_TYPE_2D};
    VkExtent2D            extent{};               ///< width and height
    uint32_t              depth{1u};              ///< a 3D image's depth; 1 otherwise
    VkFormat              format{VK_FORMAT_R8G8B8A8_UNORM};
    VkImageUsageFlags     usage{0u};
    VkImageAspectFlags    aspect{VK_IMAGE_ASPECT_COLOR_BIT};   ///< of the view created with the image
    uint32_t              mipLevels{1u};
    uint32_t              arrayLayers{1u};
    VkSampleCountFlagBits samples{VK_SAMPLE_COUNT_1_BIT};
    VkImageTiling         tiling{VK_IMAGE_TILING_OPTIMAL};
    /// VkImageCreateInfo::flags — CUBE_COMPATIBLE for a cube map, say. Raw, so later bits work.
    VkImageCreateFlags    flags{0u};
    VkImageLayout         initialLayout{VK_IMAGE_LAYOUT_UNDEFINED};
    GpuMemory::MemoryUsage           memory{GpuMemory::MemoryUsage::DeviceLocal};
    std::vector<uint32_t> queueFamilies;          ///< two or more: CONCURRENT sharing, as for buffers
    std::vector<void*>    extensionStructs;       ///< extend VkImageCreateInfo
    /// The view's type. VK_IMAGE_VIEW_TYPE_MAX_ENUM — the default — follows from the image: its type,
    /// an array when it has several layers, a cube (array) when CUBE_COMPATIBLE and layers are a
    /// multiple of 6.
    VkImageViewType       viewType{VK_IMAGE_VIEW_TYPE_MAX_ENUM};
    VkComponentMapping    components{};           ///< identity: each channel reads itself
    std::string           debugName;              ///< shows up in RenderDoc captures and the log
};

/// @brief   The VkImageCreateInfo @p desc describes. Points into @p desc: keep it alive.
[[nodiscard]] VkImageCreateInfo MakeImageCreateInfo(const ImageDesc& desc) noexcept;

/// @brief   The view type @p desc asks for, or — for VK_IMAGE_VIEW_TYPE_MAX_ENUM — the one its image implies.
///          CUBE_ARRAY, for a cube-compatible image of 12, 18 ... layers, needs the device's imageCubeArray feature
///          (VUID-VkImageViewCreateInfo-viewType-01004): ImageBuilder::Build refuses it without.
[[nodiscard]] VkImageViewType ViewTypeFor(const ImageDesc& desc) noexcept;

/// @brief   The VkImageViewCreateInfo for the view of @p image that Image::Create makes: every mip level
///          and layer, the aspect, the components, ViewTypeFor(desc).
[[nodiscard]] VkImageViewCreateInfo MakeImageViewCreateInfo(const ImageDesc& desc, VkImage image) noexcept;

/**
 * @brief Owns an image, its memory and one view covering all of it.
 * @note  Images carry a layout that changes as they are used. This class does
 *        not track it: layout is a property of a point in a command stream, not
 *        of the object, and pretending otherwise produces a cache that is wrong
 *        whenever two command buffers touch the same image.
 */
class Image final
{
public:
    /**
     * @brief   Creates the image @p desc describes, binds memory from @p allocator, and makes its view - when its usage
     *          allows one: an image made only for copies (TRANSFER_SRC, TRANSFER_DST) can have no view, and View() is null.
     * @par What must hold
     * The image is made from MakeImageCreateInfo(desc), with memory from @p allocator of desc.memory that meets its
     * memory requirements shaped by ImageMemoryShape for the device's bufferImageGranularity, bound at the allocation's
     * offset. When the usage allows a view, the view is made from MakeImageViewCreateInfo(desc, image). Both are named
     * for the debugger when desc.debugName is set. A negative result from vkCreateImage, vkBindImageMemory or
     * vkCreateImageView is VulkanCallFailed, naming the call, logged once at Error by Create, and returned: checked by
     * hand, because FRG_CHECK would return it from Create before Create could log it. An allocation that fails has
     * been logged by the allocator (Lesson 11): Create returns its error with a frame added (Error::Context), and does
     * not log it again. A failure after vkCreateImage leaves nothing behind: the image is destroyed and its memory
     * given back.
     * @par What to log
     * One Debug line: "Image 'shadow map': 2048 x 2048, VK_FORMAT_D32_SFLOAT, 1 mip level".
     * Failure: each once, where it is found: a failed call by Create, a failed allocation by the allocator alone
     * (above).
     */
    [[nodiscard]] static Core::Result<Image> Create(const Devices::Device& device,
                                              GpuMemory::MemoryAllocator& allocator,
                                              const ImageDesc& desc);

    /// @brief Wraps an image FRG does not own, such as a swapchain image, with the description's format, extent, usage
    ///        and samples; its view made as Create's is, usage permitting.
    [[nodiscard]] static Core::Result<Image> Wrap(const Devices::Device& device,
                                            VkImage existing,
                                            const ImageDesc& desc);

    /// Destroys the view and the image, then returns the image's memory to its allocator. A borrowed image owns neither.
    ~Image();
    Image(const Image&)            = delete;
    Image& operator=(const Image&) = delete;
    /// Moving leaves the source owning nothing, as Buffer's does.
    Image(Image&& other) noexcept;
    Image& operator=(Image&& other) noexcept;

    [[nodiscard]] VkImage     Handle() const noexcept;
    [[nodiscard]] VkImageView View() const noexcept;
    [[nodiscard]] VkFormat    Format() const noexcept;
    [[nodiscard]] VkExtent2D  Extent() const noexcept;
    /// @brief The usage it was made with, the description's: what it may be used for. A copy out of it needs
    ///        TRANSFER_SRC (VUID-vkCmdCopyImageToBuffer-srcImage-00186); a capture of one without it fails the run.
    [[nodiscard]] VkImageUsageFlags     Usage() const noexcept;
    /// @brief The samples per pixel it was made with, the description's: 1 unless it is multisampled.
    [[nodiscard]] VkSampleCountFlagBits Samples() const noexcept;

    /// @brief True when this wraps an image owned by somebody else.
    [[nodiscard]] bool IsBorrowed() const noexcept;

private:
    Image() = default;

    struct ImageDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        bool     borrowed{false};   ///< Borrowed images are not destroyed.
        void operator()(VkImage handle) const noexcept;
    };
    struct ViewDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkImageView handle) const noexcept;
    };

    Core::UniqueHandle<VkImage, ImageDeleter>     image_;
    Core::UniqueHandle<VkImageView, ViewDeleter>  view_;
    GpuMemory::MemoryAllocator* allocator_{nullptr};
    GpuMemory::Allocation       allocation_;
    VkFormat         format_{VK_FORMAT_UNDEFINED};
    VkExtent2D       extent_{};
    VkImageUsageFlags     usage_{0u};
    VkSampleCountFlagBits samples_{VK_SAMPLE_COUNT_1_BIT};
    bool             borrowed_{false};   ///< IsBorrowed reads it; the deleter's copy is private to UniqueHandle.
};

/// The size and alignment to allocate for an image.
struct MemoryShape final
{
    VkDeviceSize size{0u};
    VkDeviceSize alignment{1u};
};

/**
 * @brief   What to ask the allocator for, for an image with memory requirements @p requirements: for an image of
 *          OPTIMAL tiling, the alignment raised to @p bufferImageGranularity and the size rounded up to a multiple of it,
 *          so that the image has whole granularity pages to itself and no buffer (a linear resource) can share one;
 *          for LINEAR tiling, the requirements as they are.
 * @details Vulkan requires a linear and a non-linear resource bound to one VkDeviceMemory to sit on different
 *          "pages" of bufferImageGranularity bytes (VkPhysicalDeviceLimits). The allocator (Lesson 11) knows nothing of
 *          tiling; giving every optimal image whole pages keeps the rule without it.
 */
[[nodiscard]] MemoryShape ImageMemoryShape(const VkMemoryRequirements& requirements, VkDeviceSize bufferImageGranularity,
                                           VkImageTiling tiling) noexcept;

/**
 * @brief   Declares an image setting by setting. Build calls Image::Create, which logs.
 * @details SetFormat also sets the view's aspect from the format (AspectFromFormat): depth for a depth-only format,
 *          depth and stencil for a combined one (D24_UNORM_S8_UINT, D32_SFLOAT_S8_UINT), so an attachment needs no
 *          second call. SetAspect afterwards overrides it: an image sampled in a shader needs one aspect only
 *          (VUID-VkDescriptorImageInfo-imageView-01976), so a combined depth image to sample takes SetAspect(DEPTH).
 */
class ImageBuilder final
{
public:
    /// The class's log category: every member function's LogCategory() says "Image".
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory() noexcept { return {"Image"}; }
    /// Another category, named on the spot.
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory(std::string_view other) noexcept { return {other}; }
    ImageBuilder& SetType(VkImageType type);   ///< 1D, 2D or 3D; 2D by default
    ImageBuilder& SetExtent(uint32_t width, uint32_t height, uint32_t depth = 1u);  ///< 0 anywhere is a bug
    ImageBuilder& SetFormat(VkFormat format);                ///< and the aspect that follows from it
    ImageBuilder& AddUsage(VkImageUsageFlags usage);         ///< ORed into what is there
    ImageBuilder& SetAspect(VkImageAspectFlags aspect);   ///< the aspect of the view made with the image; colour by default, and a depth format's view takes its aspect from the format
    ImageBuilder& SetMipLevels(uint32_t levels);             ///< 0 is a bug
    ImageBuilder& SetFullMipChain();                         ///< MipLevelCount of the extent set so far
    ImageBuilder& SetArrayLayers(uint32_t layers);           ///< 0 is a bug
    ImageBuilder& SetSamples(VkSampleCountFlagBits samples);   ///< samples per pixel, for a multisampled render target; 1 by default
    ImageBuilder& SetTiling(VkImageTiling tiling);   ///< optimal by default; linear only for images the CPU reads or writes directly
    ImageBuilder& AddFlags(VkImageCreateFlags flags);        ///< ORed into what is there
    ImageBuilder& SetInitialLayout(VkImageLayout layout);   ///< undefined by default; preinitialized only for a linear image the CPU fills before first use
    ImageBuilder& SetMemory(GpuMemory::MemoryUsage memory);
    ImageBuilder& AddQueueFamily(uint32_t index);            ///< the same family twice is a bug
    ImageBuilder& SetViewType(VkImageViewType type);   ///< the view made with the image; unset, it follows the image's type - set CUBE for a cube map
    ImageBuilder& SetComponents(VkComponentMapping components);   ///< which channel each view channel reads; identity by default
    ImageBuilder& SetDebugName(std::string name);
    ImageBuilder& AddExtensionStruct(void* structure);       ///< AppendExtensionStruct (Lesson 06)

    [[nodiscard]] const ImageDesc& Desc() const & noexcept { return desc_; }
    [[nodiscard]] ImageDesc Desc() && { return std::move(desc_); }
    /// @brief Image::Create with the description; first refuses (FeatureUnsupported, naming
    ///        DeviceBuilder::SetImageCubeArray) a CUBE_ARRAY view on a device without imageCubeArray. An app made with
    ///        App::CreateDevice asks for the feature in its DeviceFeatureSet instead:
    ///        `.Require(&VkPhysicalDeviceFeatures::imageCubeArray)`.
    [[nodiscard]] Core::Result<Image> Build(const Devices::Device& device, GpuMemory::MemoryAllocator& allocator) const;

private:
    ImageDesc desc_;
};

/// @brief The four masks a layout transition needs, derived from the layouts (synchronization2's stage and access flags).
struct BarrierMasks final
{
    VkPipelineStageFlags2 srcStage{VK_PIPELINE_STAGE_2_NONE};
    VkPipelineStageFlags2 dstStage{VK_PIPELINE_STAGE_2_NONE};
    VkAccessFlags2        srcAccess{VK_ACCESS_2_NONE};
    VkAccessFlags2        dstAccess{VK_ACCESS_2_NONE};
    bool                  valid{false};   ///< false when the transition makes no sense: a new layout of UNDEFINED or PREINITIALIZED
};

/**
 * @brief   The stages and accesses a barrier between @p oldLayout and @p newLayout must name: the source half is what
 *          an image in the old layout was last used for, the destination half what an image in the new layout is used
 *          for next.
 * @details Source half, by the old layout: UNDEFINED and PREINITIALIZED, nothing (NONE, NONE: there is nothing to wait
 *          for); COLOR_ATTACHMENT_OPTIMAL, COLOR_ATTACHMENT_OUTPUT and COLOR_ATTACHMENT_WRITE; DEPTH_ATTACHMENT_OPTIMAL
 *          and DEPTH_STENCIL_ATTACHMENT_OPTIMAL, EARLY_ and LATE_FRAGMENT_TESTS and DEPTH_STENCIL_ATTACHMENT_WRITE;
 *          SHADER_READ_ONLY_OPTIMAL, the VERTEX, FRAGMENT and COMPUTE shader stages and no access (a read leaves
 *          nothing to make available); DEPTH_READ_ONLY_OPTIMAL and DEPTH_STENCIL_READ_ONLY_OPTIMAL, the fragment tests
 *          and the three shader stages and DEPTH_STENCIL_ATTACHMENT_WRITE (a depth image tested against, or sampled,
 *          and a render pass's STORE is a write even in a read-only layout); TRANSFER_SRC_OPTIMAL, TRANSFER and no access; TRANSFER_DST_OPTIMAL, TRANSFER and
 *          TRANSFER_WRITE; PRESENT_SRC_KHR, COLOR_ATTACHMENT_OUTPUT and no access (the stage a frame's acquire semaphore
 *          is waited at, Lesson 36); any other layout (GENERAL among them), ALL_COMMANDS and MEMORY_WRITE.
 *
 *          Destination half, by the new layout: COLOR_ATTACHMENT_OPTIMAL, COLOR_ATTACHMENT_OUTPUT and
 *          COLOR_ATTACHMENT_READ | WRITE (a load or a blend reads); the depth layouts, EARLY_ and LATE_FRAGMENT_TESTS and
 *          DEPTH_STENCIL_ATTACHMENT_READ | WRITE; SHADER_READ_ONLY_OPTIMAL, the three shader stages and SHADER_READ;
 *          the two depth read-only layouts, the fragment tests and the three shader stages, DEPTH_STENCIL_ATTACHMENT_READ
 *          | SHADER_READ (a shadow map, sampled while a later pass may still test against it); TRANSFER_SRC_OPTIMAL, TRANSFER and TRANSFER_READ; TRANSFER_DST_OPTIMAL, TRANSFER and TRANSFER_WRITE;
 *          PRESENT_SRC_KHR, COLOR_ATTACHMENT_OUTPUT and no access (presentation waits on the frame's render-finished
 *          semaphore, not on a barrier, so the layout change must be in that semaphore's scope; this stage keeps it
 *          there with a signal at COLOR_ATTACHMENT_OUTPUT or ALL_COMMANDS, and with FRG's ALL_COMMANDS signal NONE
 *          would do too: layer 1.4.357 reports nothing then, Lesson 36, Step 7); any other layout, ALL_COMMANDS and
 *          MEMORY_READ | MEMORY_WRITE.
 * @warning A new layout of UNDEFINED or PREINITIALIZED is not a layout an image can be moved into
 *          (VUID-VkImageMemoryBarrier2-newLayout-01198): valid is false, and every mask NONE.
 * @note    The stages are those of a graphics queue: VERTEX_SHADER and the fragment tests do not exist on a queue
 *          without graphics.
 */
[[nodiscard]] BarrierMasks ComputeBarrierMasks(VkImageLayout oldLayout,
                                               VkImageLayout newLayout) noexcept;

/**
 * @brief   Full mip chain length for an image of this size.
 * @details floor(log2(max(width, height))) + 1. A 1x1 image has one level, and
 *          a 1024x768 image has eleven, not ten.
 */
[[nodiscard]] uint32_t MipLevelCount(VkExtent2D extent) noexcept;

/// @brief The aspect mask a format implies: colour, depth, stencil, or depth and stencil.
[[nodiscard]] VkImageAspectFlags AspectFromFormat(VkFormat format) noexcept;

/**
 * @brief   The barrier that moves every mip level and array layer of @p image, through @p aspect, from @p oldLayout
 *          to @p newLayout, with the masks ComputeBarrierMasks gives; no queue-family transfer
 *          (VK_QUEUE_FAMILY_IGNORED on both sides).
 * @return  For a transition ComputeBarrierMasks calls invalid, the layouts as given and every mask NONE.
 */
[[nodiscard]] VkImageMemoryBarrier2 MakeImageBarrier(VkImage image, VkImageAspectFlags aspect, VkImageLayout oldLayout,
                                                     VkImageLayout newLayout) noexcept;

/**
 * @brief   The same barrier for part of @p image: the mip levels and array layers of @p range, through its aspect. The
 *          whole-image MakeImageBarrier above is this one with {aspect, 0, VK_REMAINING_MIP_LEVELS, 0,
 *          VK_REMAINING_ARRAY_LAYERS}. A mip chain moves level by level this way (RecordMipChain).
 * @return  For a transition ComputeBarrierMasks calls invalid, the layouts and the range as given, and every mask NONE.
 */
[[nodiscard]] VkImageMemoryBarrier2 MakeImageBarrier(VkImage image, const VkImageSubresourceRange& range,
                                                     VkImageLayout oldLayout, VkImageLayout newLayout) noexcept;

/// @brief Records the layout transition MakeImageBarrier describes, with vkCmdPipelineBarrier2. A free function because a
///        barrier is an event in a command stream, not something an image owns. An invalid transition is a bug:
///        AssertionFailed, and nothing is recorded.
void TransitionImage(VkCommandBuffer commandBuffer,
                     VkImage image,
                     VkImageAspectFlags aspect,
                     VkImageLayout oldLayout,
                     VkImageLayout newLayout);

/// @brief TransitionImage for the mip levels and array layers of @p range only. An invalid transition is a bug, as above:
///        AssertionFailed, and nothing is recorded.
void TransitionImage(VkCommandBuffer commandBuffer, VkImage image, const VkImageSubresourceRange& range,
                     VkImageLayout oldLayout, VkImageLayout newLayout);

/**
 * @brief   The memory barrier that makes writes the GPU made at @p writeStage with @p writeAccess (a copy into a buffer:
 *          TRANSFER and TRANSFER_WRITE) available to the CPU: destination HOST and HOST_READ. Recorded after the writes;
 *          then the fence, the CPU's wait on it, and, for memory that is not coherent, an invalidate (Lesson 16).
 */
[[nodiscard]] VkMemoryBarrier2 MakeHostReadBarrier(VkPipelineStageFlags2 writeStage, VkAccessFlags2 writeAccess) noexcept;

/// @brief Records MakeHostReadBarrier's barrier with vkCmdPipelineBarrier2.
void RecordHostReadBarrier(VkCommandBuffer commandBuffer, VkPipelineStageFlags2 writeStage, VkAccessFlags2 writeAccess);

/**
 * @brief   The bytes of @p image's first mip level and layer (colour aspect), as the CPU can read them: rows of
 *          extent.width texels of @p bytesPerTexel bytes, tightly packed, top row first.
 * @details One ImmediateSubmit through @p pool: the image from @p layout to TRANSFER_SRC_OPTIMAL, a copy into a
 *          host-visible buffer (MemoryUsage::HostCached), the image back to @p layout, and the host-read barrier
 *          (RecordHostReadBarrier); then, after the wait, Invalidate and a copy out.
 * @par What must hold
 * The image ends in @p layout, as it began. If @p layout is TRANSFER_SRC_OPTIMAL already, no transition is recorded.
 * A failure (the buffer, the submit, the invalidate) comes back as it was.
 */
[[nodiscard]] Core::Result<std::vector<std::byte>> ReadBack(const Devices::Device& device,
                                                            GpuMemory::MemoryAllocator& allocator,
                                                            Commands::CommandPool& pool, VkImage image,
                                                            VkImageLayout layout, VkExtent2D extent,
                                                            uint32_t bytesPerTexel = 4u);


/// @brief The two halves of a queue-family ownership transfer.
struct OwnershipTransfer final
{
    BarrierMasks release;   ///< Recorded on the source queue.
    BarrierMasks acquire;   ///< Recorded on the destination queue.
    uint32_t     srcFamily{0u};
    uint32_t     dstFamily{0u};
};

/**
 * @brief   Builds both halves of an ownership transfer between queue families.
 *
 * @details Optional (a TestEngine bonus test). It is two barriers rather than one
 *          because the queues execute independently: each records its own half,
 *          and a semaphore orders the submissions between them.
 *
 * @warning The release half has no destination stage or access — nothing on
 *          that queue follows it. The acquire half has no source stage or
 *          access, for the mirror reason. Filling all four on both halves is
 *          the usual mistake, and it is not merely redundant: it asks for
 *          ordering the queue cannot provide. With synchronization2 a stage
 *          mask may be NONE, as these are.
 *
 * @par What must hold
 * Both halves have the same layouts, and the masks ComputeBarrierMasks gives for them. Across two families, the release
 * half keeps only the source masks and the acquire half only the destination masks, the others NONE. When the families
 * are equal, both halves are the same single ordinary barrier, not a transfer.
 */
[[nodiscard]] OwnershipTransfer BuildOwnershipTransfer(
    VkImageLayout oldLayout, VkImageLayout newLayout,
    uint32_t srcFamily, uint32_t dstFamily) noexcept;

} // namespace FRG::Resources