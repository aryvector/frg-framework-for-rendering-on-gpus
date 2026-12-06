#include "Pch.hpp"   // the standard library, for this module (frg/src/Resources/Pch.hpp)
#include <Resources/Image.hpp>

#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
#include <Core/Log.hpp>
#include <Core/VkNames.hpp>
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Commands;

namespace FRG::Resources
{
//@@ step 12
uint32_t MipLevelCount(VkExtent2D extent) noexcept
{
    uint32_t side = std::max(extent.width, extent.height);     // the longer side sets the length of the chain
    uint32_t levels = 1u;                                       // level 0, the image itself
    while (side > 1u)
    {
        side /= 2u;                                             // each level half the one before, rounded down
        ++levels;
    }
    return levels;
}

VkImageAspectFlags AspectFromFormat(VkFormat format) noexcept
{
    switch (format)
    {
    case VK_FORMAT_D16_UNORM:
    case VK_FORMAT_X8_D24_UNORM_PACK32:
    case VK_FORMAT_D32_SFLOAT:
        return VK_IMAGE_ASPECT_DEPTH_BIT;
    case VK_FORMAT_D16_UNORM_S8_UINT:
    case VK_FORMAT_D24_UNORM_S8_UINT:
    case VK_FORMAT_D32_SFLOAT_S8_UINT:
        return VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
    case VK_FORMAT_S8_UINT:
        return VK_IMAGE_ASPECT_STENCIL_BIT;
    default:
        return VK_IMAGE_ASPECT_COLOR_BIT;
    }
}
//@@ end
//@@ step 13

BarrierMasks ComputeBarrierMasks(VkImageLayout oldLayout, VkImageLayout newLayout) noexcept
{
    BarrierMasks m;                                             // valid false, every mask NONE
    if (newLayout == VK_IMAGE_LAYOUT_UNDEFINED || newLayout == VK_IMAGE_LAYOUT_PREINITIALIZED)
        return m;
    constexpr VkPipelineStageFlags2 kShaders = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT |
                                               VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    constexpr VkPipelineStageFlags2 kTests = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;

    // The source half: what an image in the old layout was last used for. Reads leave nothing to make available.
    switch (oldLayout)
    {
    case VK_IMAGE_LAYOUT_UNDEFINED:
    case VK_IMAGE_LAYOUT_PREINITIALIZED:
        m.srcStage = VK_PIPELINE_STAGE_2_NONE;
        m.srcAccess = VK_ACCESS_2_NONE;
        break;
    case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:
        m.srcStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        m.srcAccess = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        break;
    case VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL:
    case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:
        m.srcStage = kTests;
        m.srcAccess = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        break;
    case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:
        m.srcStage = kShaders;
        m.srcAccess = VK_ACCESS_2_NONE;
        break;
    case VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL:               // a depth image read by the tests, or sampled
    case VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL:
        m.srcStage = kTests | kShaders;
        m.srcAccess = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;   // a render pass's STORE writes, even here
        break;
    case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:
        m.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        m.srcAccess = VK_ACCESS_2_NONE;
        break;
    case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
        m.srcStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        m.srcAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        break;
    case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:
        m.srcStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;    // where a frame waits for its acquire semaphore
        m.srcAccess = VK_ACCESS_2_NONE;
        break;
    default:                                                    // GENERAL, and anything else: everything, to be safe
        m.srcStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        m.srcAccess = VK_ACCESS_2_MEMORY_WRITE_BIT;
        break;
    }

    // The destination half: what an image in the new layout is used for next.
    switch (newLayout)
    {
    case VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL:
        m.dstStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        m.dstAccess = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;   // a load or a blend reads
        break;
    case VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL:
    case VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL:
        m.dstStage = kTests;
        m.dstAccess = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        break;
    case VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL:
        m.dstStage = kShaders;
        m.dstAccess = VK_ACCESS_2_SHADER_READ_BIT;
        break;
    case VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL:               // read next by the tests, or sampled
    case VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL:
        m.dstStage = kTests | kShaders;
        m.dstAccess = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_SHADER_READ_BIT;
        break;
    case VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL:
        m.dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        m.dstAccess = VK_ACCESS_2_TRANSFER_READ_BIT;
        break;
    case VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:
        m.dstStage = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        m.dstAccess = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        break;
    case VK_IMAGE_LAYOUT_PRESENT_SRC_KHR:
        m.dstStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;   // in the render-finished semaphore's scope
        m.dstAccess = VK_ACCESS_2_NONE;                         // presentation waits on that semaphore, not on a barrier
        break;
    default:
        m.dstStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        m.dstAccess = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
        break;
    }
    m.valid = true;
    return m;
}
//@@ end
//@@ step 14

VkImageMemoryBarrier2 MakeImageBarrier(VkImage image, const VkImageSubresourceRange& range, VkImageLayout oldLayout,
                                       VkImageLayout newLayout) noexcept
{
    const BarrierMasks masks = ComputeBarrierMasks(oldLayout, newLayout);
    VkImageMemoryBarrier2 barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
    barrier.srcStageMask = masks.srcStage;
    barrier.srcAccessMask = masks.srcAccess;
    barrier.dstStageMask = masks.dstStage;
    barrier.dstAccessMask = masks.dstAccess;
    barrier.oldLayout = oldLayout;
    barrier.newLayout = newLayout;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;      // no ownership transfer
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange = range;                           // the levels and layers asked for, as given
    return barrier;
}

VkImageMemoryBarrier2 MakeImageBarrier(VkImage image, VkImageAspectFlags aspect, VkImageLayout oldLayout,
                                       VkImageLayout newLayout) noexcept
{
    const VkImageSubresourceRange whole{aspect, 0u, VK_REMAINING_MIP_LEVELS, 0u, VK_REMAINING_ARRAY_LAYERS};
    return MakeImageBarrier(image, whole, oldLayout, newLayout);
}

void TransitionImage(VkCommandBuffer commandBuffer, VkImage image, const VkImageSubresourceRange& range,
                     VkImageLayout oldLayout, VkImageLayout newLayout)
{
    if (!ComputeBarrierMasks(oldLayout, newLayout).valid)
    {
        AssertionFailed("a layout an image can move into", "a transition to UNDEFINED or PREINITIALIZED");
        return;                                                 // nothing recorded
    }
    const VkImageMemoryBarrier2 barrier = MakeImageBarrier(image, range, oldLayout, newLayout);
    VkDependencyInfo dependency{};
    dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependency.imageMemoryBarrierCount = 1u;
    dependency.pImageMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(commandBuffer, &dependency);
}

void TransitionImage(VkCommandBuffer commandBuffer, VkImage image, VkImageAspectFlags aspect, VkImageLayout oldLayout,
                     VkImageLayout newLayout)
{
    const VkImageSubresourceRange whole{aspect, 0u, VK_REMAINING_MIP_LEVELS, 0u, VK_REMAINING_ARRAY_LAYERS};
    TransitionImage(commandBuffer, image, whole, oldLayout, newLayout);
}
//@@ end
//@@ step 15

VkMemoryBarrier2 MakeHostReadBarrier(VkPipelineStageFlags2 writeStage, VkAccessFlags2 writeAccess) noexcept
{
    VkMemoryBarrier2 barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
    barrier.srcStageMask = writeStage;                          // the writes the CPU is to read
    barrier.srcAccessMask = writeAccess;
    barrier.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;        // ... made available to the CPU
    barrier.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
    return barrier;
}

void RecordHostReadBarrier(VkCommandBuffer commandBuffer, VkPipelineStageFlags2 writeStage, VkAccessFlags2 writeAccess)
{
    const VkMemoryBarrier2 barrier = MakeHostReadBarrier(writeStage, writeAccess);
    VkDependencyInfo dependency{};
    dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependency.memoryBarrierCount = 1u;
    dependency.pMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(commandBuffer, &dependency);
}
//@@ end
//@@ step 16

VkImageCreateInfo MakeImageCreateInfo(const ImageDesc& desc) noexcept
{
    VkImageCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    info.pNext = LinkExtensionStructs(desc.extensionStructs);
    info.flags = desc.flags;
    info.imageType = desc.type;
    info.format = desc.format;
    info.extent = {desc.extent.width, desc.extent.height, desc.depth};
    info.mipLevels = desc.mipLevels;
    info.arrayLayers = desc.arrayLayers;
    info.samples = desc.samples;
    info.tiling = desc.tiling;
    info.usage = desc.usage;
    if (desc.queueFamilies.size() >= 2u)
    {
        info.sharingMode = VK_SHARING_MODE_CONCURRENT;          // as for buffers (Lesson 15)
        info.queueFamilyIndexCount = static_cast<uint32_t>(desc.queueFamilies.size());
        info.pQueueFamilyIndices = desc.queueFamilies.data();
    }
    else
    {
        info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }
    info.initialLayout = desc.initialLayout;
    return info;
}

ImageBuilder& ImageBuilder::SetType(VkImageType type)
{
    desc_.type = type;
    return *this;
}

ImageBuilder& ImageBuilder::SetExtent(uint32_t width, uint32_t height, uint32_t depth)
{
    if (width == 0u || height == 0u || depth == 0u)
    {
        AssertionFailed("extent > 0", "an image extent of " + std::to_string(width) + " x " + std::to_string(height) + " x " +
                                          std::to_string(depth));
        return *this;
    }
    desc_.extent = {width, height};
    desc_.depth = depth;
    return *this;
}

ImageBuilder& ImageBuilder::SetFormat(VkFormat format)
{
    desc_.format = format;
    desc_.aspect = AspectFromFormat(format);                    // a depth image is viewed as depth without a second call
    return *this;
}

ImageBuilder& ImageBuilder::AddUsage(VkImageUsageFlags usage)
{
    desc_.usage |= usage;
    return *this;
}

ImageBuilder& ImageBuilder::SetAspect(VkImageAspectFlags aspect)
{
    desc_.aspect = aspect;
    return *this;
}

ImageBuilder& ImageBuilder::SetMipLevels(uint32_t levels)
{
    if (levels == 0u)
    {
        AssertionFailed("levels > 0", "an image with 0 mip levels");
        return *this;
    }
    desc_.mipLevels = levels;
    return *this;
}

ImageBuilder& ImageBuilder::SetFullMipChain()
{
    desc_.mipLevels = MipLevelCount(desc_.extent);
    return *this;
}

ImageBuilder& ImageBuilder::SetArrayLayers(uint32_t layers)
{
    if (layers == 0u)
    {
        AssertionFailed("layers > 0", "an image with 0 array layers");
        return *this;
    }
    desc_.arrayLayers = layers;
    return *this;
}

ImageBuilder& ImageBuilder::SetSamples(VkSampleCountFlagBits samples)
{
    desc_.samples = samples;
    return *this;
}

ImageBuilder& ImageBuilder::SetTiling(VkImageTiling tiling)
{
    desc_.tiling = tiling;
    return *this;
}

ImageBuilder& ImageBuilder::AddFlags(VkImageCreateFlags flags)
{
    desc_.flags |= flags;
    return *this;
}

ImageBuilder& ImageBuilder::SetInitialLayout(VkImageLayout layout)
{
    desc_.initialLayout = layout;
    return *this;
}

ImageBuilder& ImageBuilder::SetMemory(MemoryUsage memory)
{
    desc_.memory = memory;
    return *this;
}

ImageBuilder& ImageBuilder::AddQueueFamily(uint32_t index)
{
    if (std::find(desc_.queueFamilies.begin(), desc_.queueFamilies.end(), index) != desc_.queueFamilies.end())
    {
        AssertionFailed("unique queue family", "queue family " + std::to_string(index) + " named twice");
        return *this;
    }
    desc_.queueFamilies.push_back(index);
    return *this;
}

ImageBuilder& ImageBuilder::SetViewType(VkImageViewType type)
{
    desc_.viewType = type;
    return *this;
}

ImageBuilder& ImageBuilder::SetComponents(VkComponentMapping components)
{
    desc_.components = components;
    return *this;
}

ImageBuilder& ImageBuilder::SetDebugName(std::string name)
{
    desc_.debugName = std::move(name);
    return *this;
}

ImageBuilder& ImageBuilder::AddExtensionStruct(void* structure)
{
    AppendExtensionStruct(desc_.extensionStructs, structure);
    return *this;
}
//@@ end
//@@ step 17

VkImageViewType ViewTypeFor(const ImageDesc& desc) noexcept
{
    if (desc.viewType != VK_IMAGE_VIEW_TYPE_MAX_ENUM)
        return desc.viewType;                                   // asked for: it wins
    if (desc.type == VK_IMAGE_TYPE_3D)
        return VK_IMAGE_VIEW_TYPE_3D;
    if (desc.type == VK_IMAGE_TYPE_1D)
        return desc.arrayLayers > 1u ? VK_IMAGE_VIEW_TYPE_1D_ARRAY : VK_IMAGE_VIEW_TYPE_1D;
    if ((desc.flags & VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT) != 0u && desc.arrayLayers >= 6u && desc.arrayLayers % 6u == 0u)
        return desc.arrayLayers == 6u ? VK_IMAGE_VIEW_TYPE_CUBE : VK_IMAGE_VIEW_TYPE_CUBE_ARRAY;   // whole cubes only
    return desc.arrayLayers > 1u ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D;
}

VkImageViewCreateInfo MakeImageViewCreateInfo(const ImageDesc& desc, VkImage image) noexcept
{
    VkImageViewCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    info.image = image;
    info.viewType = ViewTypeFor(desc);
    info.format = desc.format;
    info.components = desc.components;
    info.subresourceRange = {desc.aspect, 0u, desc.mipLevels, 0u, desc.arrayLayers};   // every level and layer
    return info;
}
//@@ end
//@@ step 18

MemoryShape ImageMemoryShape(const VkMemoryRequirements& requirements, VkDeviceSize bufferImageGranularity,
                             VkImageTiling tiling) noexcept
{
    if (tiling == VK_IMAGE_TILING_LINEAR || bufferImageGranularity <= 1u)
        return MemoryShape{requirements.size, requirements.alignment};    // linear, like a buffer: no page of its own needed
    const VkDeviceSize page = bufferImageGranularity;
    const VkDeviceSize size = (requirements.size + page - 1u) / page * page;    // up to whole pages
    return MemoryShape{size, std::max(requirements.alignment, page)};          // starting on a page
}
//@@ end
//@@ step 19

FRG_LOG_CATEGORY_FILE(Image)

namespace
{
// The usages a view can serve (the specification's "valid image usage" for image views, those the engine uses): an
// image with none of them can have no view (VUID-VkImageViewCreateInfo-image-04441).
bool UsageAllowsView(VkImageUsageFlags usage) noexcept
{
    constexpr VkImageUsageFlags kViewable = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                                            VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT |
                                            VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT;
    return (usage & kViewable) != 0u;
}
} // namespace

void Image::ImageDeleter::operator()(VkImage handle) const noexcept
{
    if (handle && owner && !borrowed)                           // a borrowed image is its owner's to destroy
        vkDestroyImage(owner, handle, nullptr);
}

void Image::ViewDeleter::operator()(VkImageView handle) const noexcept
{
    if (handle && owner)
        vkDestroyImageView(owner, handle, nullptr);
}

Result<Image> Image::Create(const Device& device, MemoryAllocator& allocator, const ImageDesc& desc)
{
    const auto fail = [](Error error) {
        LogError() << LogCategory() << error << End();
        return error;
    };
    const VkImageCreateInfo info = MakeImageCreateInfo(desc);
    VkImage handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateImage(device.Handle(), &info, nullptr, &handle); result < 0)
        return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateImage", result));

    Image image;                                                // owns the handle from here: every return below frees it
    image.image_ = UniqueHandle<VkImage, ImageDeleter>(handle, ImageDeleter{device.Handle(), false});
    image.format_ = desc.format;
    image.extent_ = desc.extent;
    image.usage_ = desc.usage;
    image.samples_ = desc.samples;

    VkMemoryRequirements requirements{};
    vkGetImageMemoryRequirements(device.Handle(), handle, &requirements);
    const MemoryShape shape = ImageMemoryShape(requirements, device.Properties().limits.bufferImageGranularity, desc.tiling);
    Result<Allocation> allocation = allocator.Allocate(shape.size, shape.alignment, requirements.memoryTypeBits, desc.memory);
    if (!allocation)                                            // logged by Allocate: a frame added, not logged again
        return std::move(allocation).GetError().Context("allocating the image's memory");
    image.allocator_ = &allocator;                              // owns the range too: the destructor gives it back
    image.allocation_ = *allocation;
    if (const VkResult result = vkBindImageMemory(device.Handle(), handle, allocation->memory, allocation->offset); result < 0)
        return fail(Error(ErrorCode::VulkanCallFailed, "vkBindImageMemory", result));

    if (UsageAllowsView(desc.usage))
    {
        const VkImageViewCreateInfo viewInfo = MakeImageViewCreateInfo(desc, handle);
        VkImageView view = VK_NULL_HANDLE;
        if (const VkResult result = vkCreateImageView(device.Handle(), &viewInfo, nullptr, &view); result < 0)
            return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateImageView", result));
        image.view_ = UniqueHandle<VkImageView, ViewDeleter>(view, ViewDeleter{device.Handle()});
        device.SetObjectName(VK_OBJECT_TYPE_IMAGE_VIEW, reinterpret_cast<uint64_t>(view), desc.debugName);
    }
    device.SetObjectName(VK_OBJECT_TYPE_IMAGE, reinterpret_cast<uint64_t>(handle), desc.debugName);
    LogDebug() << LogCategory() << "Image '" << desc.debugName << "': " << static_cast<uint64_t>(desc.extent.width) << " x "
               << static_cast<uint64_t>(desc.extent.height) << ", " << NameOf(desc.format) << ", "
               << static_cast<uint64_t>(desc.mipLevels) << (desc.mipLevels == 1u ? " mip level" : " mip levels") << End();
    return image;
}

Result<Image> ImageBuilder::Build(const Device& device, MemoryAllocator& allocator) const
{
    // A CUBE_ARRAY view needs a feature: refused here, with the setter that turns it on, rather than by the layer later.
    if (UsageAllowsView(desc_.usage) && ViewTypeFor(desc_) == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && !device.EnabledFeatures().imageCubeArray)
    {
        Error error(ErrorCode::FeatureUnsupported, "a CUBE_ARRAY view needs the imageCubeArray feature: "
                                                   "DeviceBuilder::SetImageCubeArray(true) (VUID-VkImageViewCreateInfo-viewType-01004)");
        LogError() << LogCategory() << error << End();
        return error;
    }
    return Image::Create(device, allocator, desc_);
}

Image::~Image()
{
    view_.Reset();                                              // the view, then the image, then its memory
    image_.Reset();
    if (allocator_)
        allocator_->Free(allocation_);
}

Image::Image(Image&& other) noexcept
    : image_{std::move(other.image_)}, view_{std::move(other.view_)}, allocator_{other.allocator_}, allocation_{other.allocation_},
      format_{other.format_}, extent_{other.extent_}, usage_{other.usage_}, samples_{other.samples_},
      borrowed_{other.borrowed_}
{
    other.allocator_ = nullptr;                                 // the source returns nothing when it is destroyed
    other.allocation_ = {};
}

Image& Image::operator=(Image&& other) noexcept
{
    if (this != &other)
    {
        view_.Reset();                                          // what this image held goes first, as in the destructor
        image_.Reset();
        if (allocator_)
            allocator_->Free(allocation_);
        image_ = std::move(other.image_);
        view_ = std::move(other.view_);
        allocator_ = other.allocator_;
        allocation_ = other.allocation_;
        format_ = other.format_;
        extent_ = other.extent_;
        usage_ = other.usage_;
        samples_ = other.samples_;
        borrowed_ = other.borrowed_;
        other.allocator_ = nullptr;
        other.allocation_ = {};
    }
    return *this;
}

VkImage Image::Handle() const noexcept
{
    return image_.Get();
}

VkImageView Image::View() const noexcept
{
    return view_.Get();
}

VkFormat Image::Format() const noexcept
{
    return format_;
}

VkExtent2D Image::Extent() const noexcept
{
    return extent_;
}

VkImageUsageFlags Image::Usage() const noexcept
{
    return usage_;
}

VkSampleCountFlagBits Image::Samples() const noexcept
{
    return samples_;
}

bool Image::IsBorrowed() const noexcept
{
    return borrowed_;
}
//@@ end
//@@ step 20

Result<Image> Image::Wrap(const Device& device, VkImage existing, const ImageDesc& desc)
{
    Image image;
    image.image_ = UniqueHandle<VkImage, ImageDeleter>(existing, ImageDeleter{device.Handle(), true});   // never destroyed
    image.format_ = desc.format;
    image.extent_ = desc.extent;
    image.usage_ = desc.usage;
    image.samples_ = desc.samples;
    image.borrowed_ = true;                                     // no memory: allocator_ stays null
    if (UsageAllowsView(desc.usage))
    {
        const VkImageViewCreateInfo viewInfo = MakeImageViewCreateInfo(desc, existing);
        VkImageView view = VK_NULL_HANDLE;
        if (const VkResult result = vkCreateImageView(device.Handle(), &viewInfo, nullptr, &view); result < 0)
        {
            Error error(ErrorCode::VulkanCallFailed, "vkCreateImageView", result);
            LogError() << LogCategory() << error << End();
            return error;
        }
        image.view_ = UniqueHandle<VkImageView, ViewDeleter>(view, ViewDeleter{device.Handle()});
    }
    return image;
}
//@@ end

//@@ step 26
Result<std::vector<std::byte>> ReadBack(const Device& device, MemoryAllocator& allocator, CommandPool& pool, VkImage image,
                                        VkImageLayout layout, VkExtent2D extent, uint32_t bytesPerTexel)
{
    const VkDeviceSize size = VkDeviceSize{extent.width} * extent.height * bytesPerTexel;
    auto staging = BufferBuilder()
                       .SetSize(size)
                       .AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                       .SetMemory(MemoryUsage::HostCached)     // the CPU reads it: cached memory reads fast
                       .SetDebugName("ReadBack")
                       .Build(device, allocator);
    if (!staging)
        return staging.GetError();
    const bool move = layout != VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    auto ran = ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        if (move)
            TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, layout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy region{};                       // bufferRowLength 0: rows tightly packed
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        region.imageExtent = {extent.width, extent.height, 1u};
        vkCmdCopyImageToBuffer(cb, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, staging->Handle(), 1u, &region);
        if (move)
            TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, layout);
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
    if (!ran)
        return ran.GetError();
    if (auto fresh = staging->Invalidate(); !fresh)       // memory that is not coherent: see what the GPU wrote
        return fresh.GetError();
    std::vector<std::byte> bytes(size);
    std::memcpy(bytes.data(), staging->MappedData(), size);
    return bytes;
}
//@@ end
} // namespace FRG::Resources
