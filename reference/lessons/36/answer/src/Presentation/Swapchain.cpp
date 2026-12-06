#include "Pch.hpp"   // the standard library, for this module (frg/src/Presentation/Pch.hpp)
#include <Presentation/Swapchain.hpp>

#include <Devices/Device.hpp>
#include <Devices/FeatureChain.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <Core/VkNames.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Sync;

namespace FRG::Presentation
{
//@@ step 10
FRG_LOG_CATEGORY_FILE(Swapchain)

VkSurfaceFormatKHR ChooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& available, VkFormat wanted) noexcept
{
    if (available.empty())
        return VkSurfaceFormatKHR{VK_FORMAT_UNDEFINED, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR};
    for (const VkSurfaceFormatKHR& f : available)                     // 1: the format, in the ordinary colour space
        if (f.format == wanted && f.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
            return f;
    for (const VkSurfaceFormatKHR& f : available)                     // 2: the format, in any colour space
        if (f.format == wanted)
            return f;
    for (const VkSurfaceFormatKHR& f : available)                     // 3: an _SRGB format: the GPU encodes on write
        if (f.format == VK_FORMAT_B8G8R8A8_SRGB || f.format == VK_FORMAT_R8G8B8A8_SRGB)
            return f;
    return available.front();                                         // 4: whatever the surface lists first
}

VkSurfaceFormatKHR ChooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& available, VkFormat wanted,
                                       VkColorSpaceKHR colorSpace) noexcept
{
    for (const VkSurfaceFormatKHR& f : available)
        if (f.format == wanted && f.colorSpace == colorSpace)
            return f;
    return ChooseSurfaceFormat(available, wanted);
}

VkPresentModeKHR ChoosePresentMode(const std::vector<VkPresentModeKHR>& available, VkPresentModeKHR wanted) noexcept
{
    for (VkPresentModeKHR m : available)
        if (m == wanted)
            return m;
    return VK_PRESENT_MODE_FIFO_KHR;                                  // the one mode every surface must offer
}

VkPresentModeKHR ChoosePresentMode(const std::vector<VkPresentModeKHR>& available,
                                   std::span<const VkPresentModeKHR> preferences) noexcept
{
    for (VkPresentModeKHR wanted : preferences)                       // your order, not the surface's
        for (VkPresentModeKHR m : available)
            if (m == wanted)
                return m;
    return VK_PRESENT_MODE_FIFO_KHR;
}

uint32_t ChooseImageCount(const SurfaceCapabilities& capabilities, uint32_t wanted) noexcept
{
    uint32_t count = std::max(wanted, capabilities.minImageCount);
    if (capabilities.maxImageCount != 0u)                             // 0 means no limit, not "at most 0"
        count = std::min(count, capabilities.maxImageCount);
    return count;
}

VkExtent2D ChooseExtent(const SurfaceCapabilities& capabilities, VkExtent2D wanted) noexcept
{
    if (capabilities.currentExtent.width != 0xFFFFFFFFu)              // the surface has decided: use it exactly
        return capabilities.currentExtent;
    VkExtent2D extent = wanted;                                       // it has not: yours, within its limits
    extent.width = std::clamp(extent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
    extent.height = std::clamp(extent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
    return extent;
}

VkCompositeAlphaFlagBitsKHR ChooseCompositeAlpha(VkCompositeAlphaFlagsKHR supported,
                                                 VkCompositeAlphaFlagBitsKHR wanted) noexcept
{
    if (supported & wanted)
        return wanted;
    for (VkCompositeAlphaFlagBitsKHR a : {VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR,
                                          VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR, VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR})
        if (supported & a)
            return a;
    return VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;                         // supported is 0: PlanSwapchain refuses first
}
//@@ end

//@@ step 11
SwapchainBuilder& SwapchainBuilder::SetExtent(uint32_t width, uint32_t height)
{
    desc_.preferredExtent = VkExtent2D{width, height};
    return *this;
}

SwapchainBuilder& SwapchainBuilder::SetFormat(VkFormat format, VkColorSpaceKHR colorSpace)
{
    desc_.preferredFormat = format;
    desc_.preferredColorSpace = colorSpace;
    return *this;
}

SwapchainBuilder& SwapchainBuilder::AddPresentMode(VkPresentModeKHR mode)
{
    if (!presentModesSet_)                                            // your first mode replaces the default FIFO
    {
        desc_.presentModes.clear();
        presentModesSet_ = true;
    }
    desc_.presentModes.push_back(mode);
    return *this;
}

SwapchainBuilder& SwapchainBuilder::SetImageCount(uint32_t count)
{
    if (count == 0u)
    {
        AssertionFailed("count > 0", "a swapchain of 0 images");
        return *this;
    }
    desc_.preferredImageCount = count;
    return *this;
}

SwapchainBuilder& SwapchainBuilder::SetFramesInFlight(uint32_t frames)
{
    if (frames == 0u)
    {
        AssertionFailed("frames > 0", "0 frames in flight");
        return *this;
    }
    desc_.framesInFlight = frames;
    return *this;
}

SwapchainBuilder& SwapchainBuilder::SetDepth(bool enabled)
{
    desc_.enableDepth = enabled;
    return *this;
}

SwapchainBuilder& SwapchainBuilder::AddDepthFormat(VkFormat format)
{
    if (!depthFormatsSet_)                                            // your first format replaces the three defaults
    {
        desc_.depthFormats.clear();
        depthFormatsSet_ = true;
    }
    desc_.depthFormats.push_back(format);
    return *this;
}

SwapchainBuilder& SwapchainBuilder::AddUsage(VkImageUsageFlags usage)
{
    desc_.imageUsage |= usage;                                        // added to COLOR_ATTACHMENT, never replacing it
    return *this;
}

SwapchainBuilder& SwapchainBuilder::SetCompositeAlpha(VkCompositeAlphaFlagBitsKHR alpha)
{
    desc_.compositeAlpha = alpha;
    return *this;
}

SwapchainBuilder& SwapchainBuilder::SetPreTransform(VkSurfaceTransformFlagBitsKHR transform)
{
    desc_.preTransform = transform;
    return *this;
}

SwapchainBuilder& SwapchainBuilder::SetClipped(bool clipped)
{
    desc_.clipped = clipped;
    return *this;
}

SwapchainBuilder& SwapchainBuilder::SetArrayLayers(uint32_t layers)
{
    if (layers == 0u)
    {
        AssertionFailed("layers > 0", "a swapchain of 0 array layers");
        return *this;
    }
    desc_.arrayLayers = layers;
    return *this;
}

SwapchainBuilder& SwapchainBuilder::AddFlags(VkSwapchainCreateFlagsKHR flags)
{
    desc_.flags |= flags;
    return *this;
}

SwapchainBuilder& SwapchainBuilder::AddQueueFamily(uint32_t index)
{
    if (std::find(desc_.queueFamilies.begin(), desc_.queueFamilies.end(), index) != desc_.queueFamilies.end())
    {
        AssertionFailed("unique queue family", "queue family " + std::to_string(index) + " named twice");
        return *this;
    }
    desc_.queueFamilies.push_back(index);
    return *this;
}

SwapchainBuilder& SwapchainBuilder::AddExtensionStruct(void* structure)
{
    AppendExtensionStruct(desc_.extensionStructs, structure);
    return *this;
}

SwapchainBuilder& SwapchainBuilder::SetDebugName(std::string name)
{
    desc_.debugName = std::move(name);
    return *this;
}
//@@ end

//@@ step 12
namespace
{
// The usage bits in @p usage by name, "TRANSFER_SRC | STORAGE", and any bit without a name in hexadecimal.
std::string UsageNames(VkImageUsageFlags usage)
{
    static const std::pair<VkImageUsageFlagBits, const char*> kNames[] = {
        {VK_IMAGE_USAGE_TRANSFER_SRC_BIT, "TRANSFER_SRC"}, {VK_IMAGE_USAGE_TRANSFER_DST_BIT, "TRANSFER_DST"},
        {VK_IMAGE_USAGE_SAMPLED_BIT, "SAMPLED"},           {VK_IMAGE_USAGE_STORAGE_BIT, "STORAGE"},
        {VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, "COLOR_ATTACHMENT"}, {VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT, "INPUT_ATTACHMENT"}};
    std::string out;
    for (const auto& [bit, name] : kNames)
        if (usage & bit)
        {
            out += (out.empty() ? "" : " | ") + std::string(name);
            usage &= ~VkImageUsageFlags(bit);
        }
    if (usage != 0u)
    {
        char hex[24];
        std::snprintf(hex, sizeof hex, "0x%X", usage);
        out += (out.empty() ? "" : " | ") + std::string(hex);
    }
    return out;
}
} // namespace

Result<SwapchainPlan> PlanSwapchain(const SurfaceCapabilities& capabilities, const SwapchainDesc& desc)
{
    if (capabilities.formats.empty())
        return Error(ErrorCode::NotSupported, "the surface offers no formats");
    SwapchainPlan plan;
    plan.format = ChooseSurfaceFormat(capabilities.formats, desc.preferredFormat, desc.preferredColorSpace);
    plan.formatFellBack = plan.format.format != desc.preferredFormat || plan.format.colorSpace != desc.preferredColorSpace;
    plan.presentMode = ChoosePresentMode(capabilities.presentModes, desc.presentModes);
    plan.presentModeFellBack = !desc.presentModes.empty() && plan.presentMode != desc.presentModes.front();
    plan.imageCount = ChooseImageCount(capabilities, desc.preferredImageCount);
    plan.extent = ChooseExtent(capabilities, desc.preferredExtent);
    if (plan.extent.width == 0u || plan.extent.height == 0u)
        return Error(ErrorCode::WindowMinimized, "the window is minimised (" + std::to_string(plan.extent.width) + " x " +
                                                     std::to_string(plan.extent.height) + "): wait until it has a size");
    if (const VkImageUsageFlags missing = desc.imageUsage & ~capabilities.supportedUsage)
        return Error(ErrorCode::NotSupported, "the surface cannot be used as " + UsageNames(missing));
    plan.transform = desc.preTransform == VK_SURFACE_TRANSFORM_FLAG_BITS_MAX_ENUM_KHR ? capabilities.currentTransform
                                                                                      : desc.preTransform;
    if (!(capabilities.supportedTransforms & plan.transform))
    {
        char hex[24];
        std::snprintf(hex, sizeof hex, "0x%X", unsigned(plan.transform));
        return Error(ErrorCode::NotSupported, std::string("the surface does not support the transform ") + hex);
    }
    if (capabilities.supportedCompositeAlpha == 0u)
        return Error(ErrorCode::NotSupported, "the surface supports no composite alpha mode");
    plan.compositeAlpha = ChooseCompositeAlpha(capabilities.supportedCompositeAlpha, desc.compositeAlpha);
    if (desc.arrayLayers > capabilities.maxImageArrayLayers)
        return Error(ErrorCode::NotSupported, std::to_string(desc.arrayLayers) + " array layers asked for; the surface allows " +
                                                  std::to_string(capabilities.maxImageArrayLayers));
    return plan;
}

std::string DescribeSwapchain(const SwapchainPlan& plan)
{
    const std::string_view format = NameOf(plan.format.format);
    const std::string_view mode = NameOf(plan.presentMode);
    return std::to_string(plan.extent.width) + " x " + std::to_string(plan.extent.height) + ", " +
           (format.empty() ? "VkFormat(" + std::to_string(int(plan.format.format)) + ")" : std::string(format)) + ", " +
           (mode.empty() ? "VkPresentModeKHR(" + std::to_string(int(plan.presentMode)) + ")" : std::string(mode)) + ", " +
           std::to_string(plan.imageCount) + (plan.imageCount == 1u ? " image" : " images");
}
//@@ end

//@@ step 13
VkSwapchainCreateInfoKHR MakeSwapchainCreateInfo(const SwapchainDesc& desc, const SwapchainPlan& plan, VkSurfaceKHR surface,
                                                 VkSwapchainKHR oldSwapchain) noexcept
{
    VkSwapchainCreateInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    info.pNext = LinkExtensionStructs(desc.extensionStructs);
    info.flags = desc.flags;
    info.surface = surface;
    info.minImageCount = plan.imageCount;                             // a minimum: the driver may make more
    info.imageFormat = plan.format.format;
    info.imageColorSpace = plan.format.colorSpace;
    info.imageExtent = plan.extent;
    info.imageArrayLayers = desc.arrayLayers;
    info.imageUsage = desc.imageUsage;
    if (desc.queueFamilies.size() >= 2u)                              // graphics and present in different families
    {
        info.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        info.queueFamilyIndexCount = static_cast<uint32_t>(desc.queueFamilies.size());
        info.pQueueFamilyIndices = desc.queueFamilies.data();
    }
    else
        info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.preTransform = plan.transform;
    info.compositeAlpha = plan.compositeAlpha;
    info.presentMode = plan.presentMode;
    info.clipped = desc.clipped ? VK_TRUE : VK_FALSE;
    info.oldSwapchain = oldSwapchain;
    return info;
}
//@@ end

//@@ step 14
void Surface::SurfaceDeleter::operator()(VkSurfaceKHR handle) const noexcept
{
    if (handle && owner)
        vkDestroySurfaceKHR(owner, handle, nullptr);                  // a surface belongs to the instance, not a device
}

Result<Surface> Surface::Adopt(const Instance& instance, VkSurfaceKHR surface)
{
    if (surface == VK_NULL_HANDLE)
        return Error(ErrorCode::InvalidArgument, "Surface::Adopt was given a null surface");
    Surface out;
    out.surface_ = UniqueHandle<VkSurfaceKHR, SurfaceDeleter>(surface, SurfaceDeleter{instance.Handle()});
    return out;
}

VkSurfaceKHR Surface::Handle() const noexcept
{
    return surface_.Get();
}
//@@ end

//@@ step 15
namespace
{
// What the surface offers this GPU, in the engine's own structure: what PlanSwapchain reads.
SurfaceCapabilities ReadCapabilities(VkPhysicalDevice gpu, VkSurfaceKHR surface)
{
    VkSurfaceCapabilitiesKHR c{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu, surface, &c);
    SurfaceCapabilities out;
    out.minImageCount = c.minImageCount;
    out.maxImageCount = c.maxImageCount;
    out.currentExtent = c.currentExtent;
    out.minImageExtent = c.minImageExtent;
    out.maxImageExtent = c.maxImageExtent;
    out.supportedTransforms = c.supportedTransforms;
    out.currentTransform = c.currentTransform;
    out.supportedCompositeAlpha = c.supportedCompositeAlpha;
    out.supportedUsage = c.supportedUsageFlags;
    out.maxImageArrayLayers = c.maxImageArrayLayers;
    uint32_t count = 0u;
    vkGetPhysicalDeviceSurfaceFormatsKHR(gpu, surface, &count, nullptr);
    out.formats.resize(count);
    vkGetPhysicalDeviceSurfaceFormatsKHR(gpu, surface, &count, out.formats.data());
    count = 0u;
    vkGetPhysicalDeviceSurfacePresentModesKHR(gpu, surface, &count, nullptr);
    out.presentModes.resize(count);
    vkGetPhysicalDeviceSurfacePresentModesKHR(gpu, surface, &count, out.presentModes.data());
    return out;
}
} // namespace

void Swapchain::SwapchainDeleter::operator()(VkSwapchainKHR handle) const noexcept
{
    if (handle && owner)
        vkDestroySwapchainKHR(owner, handle, nullptr);
}

Swapchain::~Swapchain()
{
    if (device_ && swapchain_.Get())                                  // a moved-from swapchain has nothing in flight
        (void)device_->WaitIdle();
}

VkFormat Swapchain::ColorFormat() const noexcept
{
    return colorFormat_;
}

VkFormat Swapchain::DepthFormat() const noexcept
{
    return depthFormat_;
}

VkExtent2D Swapchain::Extent() const noexcept
{
    return extent_;
}

uint32_t Swapchain::ImageCount() const noexcept
{
    return static_cast<uint32_t>(images_.size());
}

Result<void> Swapchain::Build(VkExtent2D extent, VkSwapchainKHR old)
{
    // For an error nothing has logged yet: found here, or returned unlogged (PlanSwapchain, FindSupportedFormat,
    // AllocatePrimary). One that a callee has logged is returned with a frame added: each failure logged once.
    const auto fail = [](Error error) {
        LogError() << LogCategory() << error << End();
        return error;
    };
    // 1: the plan, against what the surface offers now.
    const SurfaceCapabilities capabilities = ReadCapabilities(device_->PhysicalHandle(), surface_);
    SwapchainDesc desc = desc_;
    if (extent.width != 0u && extent.height != 0u)
        desc.preferredExtent = extent;
    auto plan = PlanSwapchain(capabilities, desc);
    if (!plan)
    {
        if (plan.GetError().Code() == ErrorCode::WindowMinimized)
            return plan.GetError();                                   // not a failure: the caller waits for a size
        return fail(plan.GetError());
    }
    if (plan->presentModeFellBack)
        LogWarning() << LogCategory() << "Present mode " << desc.presentModes.front() << " is not offered: using "
                     << plan->presentMode << End();
    if (plan->formatFellBack)
        LogWarning() << LogCategory() << "Format " << desc.preferredFormat << " is not offered: using " << plan->format.format
                     << End();

    // 2: the swapchain, replacing the old one if there is one.
    const VkSwapchainCreateInfoKHR info = MakeSwapchainCreateInfo(desc, *plan, surface_, old);
    VkSwapchainKHR handle = VK_NULL_HANDLE;
    if (const VkResult result = vkCreateSwapchainKHR(device_->Handle(), &info, nullptr, &handle); result < 0)
        return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateSwapchainKHR", result));
    device_->SetObjectName(VK_OBJECT_TYPE_SWAPCHAIN_KHR, reinterpret_cast<uint64_t>(handle), desc.debugName);
    // The old images' views, the old depth image and the old semaphores go before the old swapchain does.
    images_.clear();
    depthImage_.reset();
    renderFinished_.clear();
    swapchain_ = UniqueHandle<VkSwapchainKHR, SwapchainDeleter>(handle, SwapchainDeleter{device_->Handle()});
    extent_ = plan->extent;
    colorFormat_ = plan->format.format;

    // 3: its images, each wrapped with a view, and a render-finished semaphore for each.
    uint32_t count = 0u;
    vkGetSwapchainImagesKHR(device_->Handle(), handle, &count, nullptr);
    std::vector<VkImage> raw(count);
    vkGetSwapchainImagesKHR(device_->Handle(), handle, &count, raw.data());
    for (VkImage image : raw)
    {
        ImageDesc id;
        id.extent = extent_;
        id.format = colorFormat_;
        id.usage = desc.imageUsage | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        id.aspect = VK_IMAGE_ASPECT_COLOR_BIT;
        id.arrayLayers = desc.arrayLayers;
        auto wrapped = Image::Wrap(*device_, image, id);              // borrowed: the swapchain destroys its images
        if (!wrapped)                                                 // Wrap has logged it
            return std::move(wrapped).GetError().Context("wrapping a swapchain image");
        images_.push_back(std::move(*wrapped));
        auto semaphore = Semaphore::Create(*device_);
        if (!semaphore)                                               // Semaphore::Create has logged it
            return std::move(semaphore).GetError().Context("making a render-finished semaphore");
        renderFinished_.push_back(std::move(*semaphore));
    }

    // 4: the depth image, in the first of the formats the GPU can render depth into.
    depthFormat_ = VK_FORMAT_UNDEFINED;
    if (desc.enableDepth)
    {
        auto format = device_->FindSupportedFormat(desc.depthFormats, VK_IMAGE_TILING_OPTIMAL,
                                                   VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
        if (!format)                                                  // NotSupported: FindSupportedFormat logs nothing
            return fail(format.GetError());
        depthFormat_ = *format;
        ImageDesc dd;
        dd.extent = extent_;
        dd.format = depthFormat_;
        dd.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
        dd.aspect = VK_IMAGE_ASPECT_DEPTH_BIT;
        auto depth = Image::Create(*device_, *allocator_, dd);
        if (!depth)                                                   // Image::Create, or the allocator, has logged it
            return std::move(depth).GetError().Context("making the depth image");
        depthImage_.emplace(std::move(*depth));
    }

    // 5: the frame slots, made once: they do not depend on the size, so they outlive a Recreate.
    while (frames_.size() < std::max(1u, desc.framesInFlight))
    {
        CommandPoolDesc pd;
        pd.queueFamily = device_->GraphicsQueue().FamilyIndex();
        pd.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;               // reset whole, once a frame
        auto pool = CommandPool::Create(*device_, pd);
        if (!pool)                                                    // CommandPool::Create has logged it
            return std::move(pool).GetError().Context("making a frame slot's command pool");
        auto commandBuffer = pool->AllocatePrimary();
        if (!commandBuffer)                                           // FRG_CHECK's error: not logged yet
            return fail(commandBuffer.GetError());
        auto semaphore = Semaphore::Create(*device_);
        if (!semaphore)                                               // Semaphore::Create has logged it
            return std::move(semaphore).GetError().Context("making a frame slot's semaphore");
        FenceDesc fd;
        fd.signalled = true;                                          // so the first wait on each slot returns at once
        auto fence = Fence::Create(*device_, fd);
        if (!fence)                                                   // Fence::Create has logged it
            return std::move(fence).GetError().Context("making a frame slot's fence");
        frames_.push_back(FrameResources{std::move(*pool), *commandBuffer, std::move(*semaphore), std::move(*fence)});
    }
    SwapchainPlan made = *plan;                                       // the log says what Vulkan made, not what was asked
    made.imageCount = static_cast<uint32_t>(images_.size());
    LogInfo() << LogCategory() << (old ? "Swapchain recreated: " : "Swapchain created: ") << DescribeSwapchain(made) << End();
    return {};
}

Result<Swapchain> Swapchain::Create(const Device& device, MemoryAllocator& allocator, const Surface& surface,
                                    const SwapchainDesc& desc)
{
    Swapchain out;
    out.device_ = &device;
    out.allocator_ = &allocator;
    out.surface_ = surface.Handle();
    out.desc_ = desc;
    if (auto built = out.Build(desc.preferredExtent, VK_NULL_HANDLE); !built)
        return built.GetError();
    return out;
}

Result<Swapchain> SwapchainBuilder::Build(const Device& device, MemoryAllocator& allocator, const Surface& surface) const
{
    return Swapchain::Create(device, allocator, surface, desc_);
}
//@@ end

//@@ step 16
Result<FrameContext> Swapchain::BeginFrame()
{
    FrameResources& f = frames_[frameIndex_];
    // 1: wait until this slot's last frame is done with its command buffer and semaphore.
    if (auto waited = f.inFlight.Wait(); !waited)
        return waited.GetError();
    // 2: an image, and a semaphore the presentation engine signals when it has finished reading it.
    uint32_t index = 0u;
    const VkResult result = vkAcquireNextImageKHR(device_->Handle(), swapchain_.Get(), UINT64_MAX, f.imageAvailable.Handle(),
                                                  VK_NULL_HANDLE, &index);
    if (result == VK_ERROR_OUT_OF_DATE_KHR)
        return Error(ErrorCode::NotSupported, "the swapchain is out of date: Recreate, and skip this frame", result);
    if (result < 0)
    {
        Error error(ErrorCode::VulkanCallFailed, "vkAcquireNextImageKHR", result);
        LogError() << LogCategory() << error << End();
        return error;
    }
    // 3: only now the fence is reset. Reset before an acquire that fails, it is never signalled again.
    if (auto reset = f.inFlight.Reset(); !reset)
        return reset.GetError();
    if (auto reset = f.commandPool.Reset(); !reset)
        return reset.GetError();
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    FRG_CHECK(vkBeginCommandBuffer(f.commandBuffer, &begin));

    // 4: the colour image waits for the presentation engine; the depth image for the frame before.
    VkImageMemoryBarrier2 barriers[2]{};
    barriers[0] = MakeImageBarrier(images_[index].Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                   VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    barriers[0].srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;   // the stage EndFrame's submit waits at
    uint32_t count = 1u;
    if (depthImage_)
    {
        const VkImageAspectFlags aspect = AspectFromFormat(depthFormat_);   // depth, and stencil if the format has it
        const bool stencil = (aspect & VK_IMAGE_ASPECT_STENCIL_BIT) != 0u;
        barriers[1] = MakeImageBarrier(depthImage_->Handle(), aspect, VK_IMAGE_LAYOUT_UNDEFINED,
                                       stencil ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
                                               : VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
        barriers[1].srcStageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        barriers[1].srcAccessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        count = 2u;
    }
    VkDependencyInfo dependency{};
    dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
    dependency.imageMemoryBarrierCount = count;
    dependency.pImageMemoryBarriers = barriers;
    vkCmdPipelineBarrier2(f.commandBuffer, &dependency);

    FrameContext frame;
    frame.commandBuffer = f.commandBuffer;
    frame.colorImage = images_[index].Handle();
    frame.colorView = images_[index].View();
    frame.depthImage = depthImage_ ? depthImage_->Handle() : VK_NULL_HANDLE;
    frame.depthView = depthImage_ ? depthImage_->View() : VK_NULL_HANDLE;
    frame.extent = extent_;
    frame.imageIndex = index;
    frame.frameIndex = frameIndex_;
    return frame;                                                     // VK_SUBOPTIMAL_KHR: usable now; recreate afterwards
}
//@@ end

//@@ step 17
Result<void> Swapchain::EndFrame(const FrameContext& frame)
{
    FrameResources& f = frames_[frame.frameIndex];
    // 1: the image to the layout the presentation engine reads, then the recording ends.
    TransitionImage(frame.commandBuffer, frame.colorImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                    VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
    FRG_CHECK(vkEndCommandBuffer(frame.commandBuffer));

    // 2: the submit waits on the slot's image-available semaphore and signals the image's render-finished one.
    const VkSemaphore renderFinished = renderFinished_[frame.imageIndex].Handle();
    VkSemaphoreSubmitInfo wait{};
    wait.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
    wait.semaphore = f.imageAvailable.Handle();
    wait.stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;   // what waits: the first write to the image
    VkSemaphoreSubmitInfo signal{};
    signal.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
    signal.semaphore = renderFinished;
    signal.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;           // signalled when everything recorded is done
    VkCommandBufferSubmitInfo commands{};
    commands.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
    commands.commandBuffer = frame.commandBuffer;
    VkSubmitInfo2 submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
    submit.waitSemaphoreInfoCount = 1u;
    submit.pWaitSemaphoreInfos = &wait;
    submit.commandBufferInfoCount = 1u;
    submit.pCommandBufferInfos = &commands;
    submit.signalSemaphoreInfoCount = 1u;
    submit.pSignalSemaphoreInfos = &signal;
    if (auto submitted = device_->GraphicsQueue().Submit(submit, f.inFlight.Handle()); !submitted)
        return submitted.GetError();

    // 3: the present waits on that semaphore. The slot moves on whatever the present says.
    const VkSwapchainKHR swapchain = swapchain_.Get();
    VkPresentInfoKHR present{};
    present.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present.waitSemaphoreCount = 1u;
    present.pWaitSemaphores = &renderFinished;
    present.swapchainCount = 1u;
    present.pSwapchains = &swapchain;
    present.pImageIndices = &frame.imageIndex;
    const VkResult result = vkQueuePresentKHR(device_->GraphicsQueue().Handle(), &present);
    frameIndex_ = (frameIndex_ + 1u) % static_cast<uint32_t>(frames_.size());
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR)
        return Error(ErrorCode::NotSupported, "the swapchain no longer matches the surface: Recreate", result);
    if (result < 0)
    {
        Error error(ErrorCode::VulkanCallFailed, "vkQueuePresentKHR", result);
        LogError() << LogCategory() << error << End();
        return error;
    }
    return {};
}
//@@ end

//@@ step 18
Result<void> Swapchain::Recreate(VkExtent2D newExtent)
{
    if (auto idle = device_->WaitIdle(); !idle)                       // nothing of the old swapchain may still be in use
        return idle.GetError();
    return Build(newExtent, swapchain_.Get());
}
//@@ end
//@@ step 19
VkSwapchainKHR Swapchain::Handle() const noexcept
{
    return swapchain_.Get();
}

std::span<const Resources::Image> Swapchain::Images() const noexcept
{
    return images_;                                       // a vector converts to a span of its elements
}
//@@ end
} // namespace FRG::Presentation
