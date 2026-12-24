// Lesson 36's measurements on the course's GPU, built against the reference engine (make.py): what the surface of a
// window offers, the swapchain the engine makes on it, the frame loop under the validation layer with synchronization
// validation, and the render-finished semaphore kept per frame slot instead of per image, in raw Vulkan.
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include "layerids.hpp"   // the layer's message IDs, from a messenger of the program's own
#include <Presentation/Swapchain.hpp>
#include <Devices/Instance.hpp>
#include <Devices/Device.hpp>
#include <Resources/Image.hpp>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>
using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Presentation;

namespace {
std::shared_ptr<MemorySink> gSink;
// Forgets the framework's log lines and the layer's messages so far.
void ClearAll() { gSink->Clear(); m36::Messages().clear(); }

const char* Fmt(VkFormat f)
{
    switch (f) {
    case VK_FORMAT_B8G8R8A8_UNORM: return "VK_FORMAT_B8G8R8A8_UNORM";
    case VK_FORMAT_R8G8B8A8_UNORM: return "VK_FORMAT_R8G8B8A8_UNORM";
    case VK_FORMAT_B8G8R8A8_SRGB: return "VK_FORMAT_B8G8R8A8_SRGB";
    case VK_FORMAT_R8G8B8A8_SRGB: return "VK_FORMAT_R8G8B8A8_SRGB";
    case VK_FORMAT_R16G16B16A16_SFLOAT: return "VK_FORMAT_R16G16B16A16_SFLOAT";
    case VK_FORMAT_D32_SFLOAT: return "VK_FORMAT_D32_SFLOAT";
    case VK_FORMAT_D32_SFLOAT_S8_UINT: return "VK_FORMAT_D32_SFLOAT_S8_UINT";
    case VK_FORMAT_D24_UNORM_S8_UINT: return "VK_FORMAT_D24_UNORM_S8_UINT";
    default: return "another format";
    }
}
const char* Mode(VkPresentModeKHR m)
{
    return m == VK_PRESENT_MODE_FIFO_KHR ? "FIFO" : m == VK_PRESENT_MODE_MAILBOX_KHR ? "MAILBOX" :
           m == VK_PRESENT_MODE_IMMEDIATE_KHR ? "IMMEDIATE" : m == VK_PRESENT_MODE_FIFO_RELAXED_KHR ? "FIFO_RELAXED" : "another mode";
}

// Every validation error since the last call, by the layer's own ID for it (pMessageIdName), with the call it came
// from; or "nothing". The same message from several frames in a row is printed once, with how many times it came. A
// hazard also gets the layer's own words for it, up to its hint. With engineLines, the framework's own lines of the
// Swapchain category first.
void Report(const char* title, const std::string& detail = {}, bool engineLines = false)
{
    std::printf("== %s\n", title);
    if (!detail.empty()) std::printf("  %s\n", detail.c_str());
    if (engineLines)
        for (const auto& r : gSink->Records())
            if (r.category == "Swapchain") std::printf("  log: %s\n", r.message.c_str());
    struct Line { std::string key, more; int count; };
    std::vector<Line> lines;
    for (const auto& m : m36::Messages()) {
        std::string key = m.id;
        if (!m.call.empty()) key += ", in " + m.call;
        if (!lines.empty() && lines.back().key == key) { ++lines.back().count; continue; }
        std::string more;
        if (m.id.find("SYNC-HAZARD") != std::string::npos) {
            std::string words = m.text;
            if (!m.call.empty() && words.rfind(m.call + ":", 0) == 0) words = words.substr(m.call.size() + 1);
            while (!words.empty() && words.front() == ' ') words.erase(0, 1);
            const auto hint = words.find(" Hint:");
            if (hint != std::string::npos) words = words.substr(0, hint);
            more = "\n" + m36::Folded(words, "    ");
            if (!more.empty() && more.back() == '\n') more.pop_back();
        }
        lines.push_back({key, more, 1});
    }
    for (const Line& l : lines)
        std::printf("  validation: %s%s%s\n", l.key.c_str(), l.count == 1 ? "" : (", " + std::to_string(l.count) + " times").c_str(),
                    l.more.c_str());
    if (lines.empty()) std::printf("  validation: nothing\n");
    ClearAll();
}

// Clears the frame's colour image to green and its depth image to 1, in one rendering, in the layouts BeginFrame leaves.
void Draw(VkCommandBuffer c, const FrameContext& f)
{
    VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    ca.imageView = f.colorView; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; ca.clearValue.color = {{0.f, 1.f, 0.f, 1.f}};
    VkRenderingAttachmentInfo da{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    da.imageView = f.depthView; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE; da.clearValue.depthStencil = {1.f, 0u};
    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.renderArea = {{0, 0}, f.extent}; ri.layerCount = 1u; ri.colorAttachmentCount = 1u; ri.pColorAttachments = &ca;
    ri.pDepthAttachment = &da;
    vkCmdBeginRendering(c, &ri);
    vkCmdEndRendering(c);
}

// One image barrier, by hand: from `from` to `to`, its source half `srcStage`/`srcAccess`.
void Barrier(VkCommandBuffer c, VkImage image, VkImageLayout from, VkImageLayout to, VkPipelineStageFlags2 srcStage,
             VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess)
{
    VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    b.srcStageMask = srcStage; b.srcAccessMask = srcAccess; b.dstStageMask = dstStage; b.dstAccessMask = dstAccess;
    b.oldLayout = from; b.newLayout = to; b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = image; b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dep.imageMemoryBarrierCount = 1u; dep.pImageMemoryBarriers = &b;
    vkCmdPipelineBarrier2(c, &dep);
}
} // namespace

TEST_CASE("Lesson 36 measurements")
{
    FRG_REQUIRE_GPU();
    gSink = std::make_shared<MemorySink>();
    Log::AddSink(gSink);
    static VkValidationFeatureEnableEXT kSync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
    VkValidationFeaturesEXT features{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT};
    features.enabledValidationFeatureCount = 1u; features.pEnabledValidationFeatures = &kSync;
    static m36::ShaderAccessSetting kShaderAccesses;   // as the course's surface tests set the layer
    auto i = InstanceBuilder().SetApplicationName("measure36").SetValidation(true)
                 .AddRequiredExtension(VK_KHR_SURFACE_EXTENSION_NAME).AddRequiredExtension(FRG_M36_SURFACE)
                 .AddOptionalExtension("VK_EXT_validation_features").AddExtensionStruct(&features).AddExtensionStruct(&kShaderAccesses.info).Build();
    REQUIRE(i);
    m36::IdMessenger ids(i->Handle());
    REQUIRE(ids.Ok());
    m36::Window window(i->Handle(), L"measure36");   // as the tests' window: 320 x 240, with its surface
    REQUIRE(window.surface != VK_NULL_HANDLE);
    const VkSurfaceKHR raw = window.surface;
    auto surface = Surface::Adopt(*i, raw);
    REQUIRE(surface);
    auto d = DeviceBuilder().SetSurface(raw).AddRequiredExtension(VK_KHR_SWAPCHAIN_EXTENSION_NAME).Build(*i);
    REQUIRE(d);
    auto allocator = MemoryAllocator::Create(*d);
    REQUIRE(allocator);
    const VkDevice dev = d->Handle();

    if (std::getenv("FRG_M36_LABEL") == nullptr) {
    // ---- what the surface offers
    VkSurfaceCapabilitiesKHR c{};
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(d->PhysicalHandle(), raw, &c);
#ifdef _WIN32
    std::printf("== the surface of a 320 x 240 window (VK_KHR_win32_surface), inside it %s, on %s\n", window.ClientSize().c_str(),
                d->Properties().deviceName);
#else
    std::printf("== a headless surface (VK_EXT_headless_surface), on %s\n", d->Properties().deviceName);
#endif
    std::printf("  minImageCount %u, maxImageCount %u\n", c.minImageCount, c.maxImageCount);
    std::printf("  currentExtent %u x %u\n", c.currentExtent.width, c.currentExtent.height);
    std::printf("  minImageExtent %u x %u, maxImageExtent %u x %u\n", c.minImageExtent.width, c.minImageExtent.height,
                c.maxImageExtent.width, c.maxImageExtent.height);
    std::printf("  supportedUsageFlags 0x%x, supportedCompositeAlpha 0x%x, currentTransform 0x%x\n", c.supportedUsageFlags,
                c.supportedCompositeAlpha, unsigned(c.currentTransform));
    uint32_t n = 0; vkGetPhysicalDeviceSurfaceFormatsKHR(d->PhysicalHandle(), raw, &n, nullptr);
    std::vector<VkSurfaceFormatKHR> f(n); vkGetPhysicalDeviceSurfaceFormatsKHR(d->PhysicalHandle(), raw, &n, f.data());
    std::printf("  %u formats, in the order the surface lists them:\n", n);
    for (auto& x : f)
        std::printf("    %s, %s\n", Fmt(x.format), x.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR ? "SRGB_NONLINEAR" : "another colour space");
    uint32_t m = 0; vkGetPhysicalDeviceSurfacePresentModesKHR(d->PhysicalHandle(), raw, &m, nullptr);
    std::vector<VkPresentModeKHR> p(m); vkGetPhysicalDeviceSurfacePresentModesKHR(d->PhysicalHandle(), raw, &m, p.data());
    std::printf("  %u present modes, in that order:", m);
    for (auto x : p) std::printf(" %s", Mode(x));
    std::printf("\n");
    ClearAll();

    // ---- the engine's swapchain, as the tests ask for it, and with wishes the surface cannot meet
    {
        auto sc = SwapchainBuilder().SetExtent(160u, 120u).SetFormat(VK_FORMAT_B8G8R8A8_UNORM).Build(*d, *allocator, *surface);
        REQUIRE(sc);
        Report("SetExtent(160, 120), SetFormat(VK_FORMAT_B8G8R8A8_UNORM), and 3 images (the default)", {}, true);
    }
    {
        auto sc = SwapchainBuilder().SetExtent(160u, 120u).SetFormat(VK_FORMAT_R16G16B16A16_SFLOAT).AddPresentMode(VK_PRESENT_MODE_IMMEDIATE_KHR)
                      .AddPresentMode(VK_PRESENT_MODE_MAILBOX_KHR).SetImageCount(2u).Build(*d, *allocator, *surface);
        REQUIRE(sc);
        Report("the same with VK_FORMAT_R16G16B16A16_SFLOAT, IMMEDIATE then MAILBOX, and 2 images", {}, true);
    }

    }
    // ---- the engine's frame loop: frames with a depth image, cleared and presented; the barriers are BeginFrame's
    // and EndFrame's. make.py builds this program again against the engine with one barrier changed (FRG_M36_LABEL
    // names the change), and those runs stop after this part.
    const char* label = std::getenv("FRG_M36_LABEL");
    {
        auto sc = SwapchainBuilder().SetExtent(160u, 120u).SetFormat(VK_FORMAT_B8G8R8A8_UNORM).Build(*d, *allocator, *surface);
        REQUIRE(sc);
        ClearAll();
        // A run stops at the first EndFrame that fails. A hazard the layer reports during vkQueueSubmit2 makes
        // Queue::Submit return ValidationFailed (FRG_CHECK), though the submit was made, and EndFrame returns before
        // presenting: that image is never handed back. With FRG_M36_GOON set it goes on instead, a line a frame as it
        // happens, to show what that leads to (make.py stops it if it hangs).
        const bool goOn = std::getenv("FRG_M36_GOON") != nullptr;
        if (goOn) {
            std::printf("== %s, going on after each failure; %u images\n", label, sc->ImageCount());
            for (int k = 0; k < 8; ++k) {
                std::printf("  frame %d: BeginFrame ...", k);
                std::fflush(stdout);
                auto fr = sc->BeginFrame();
                if (!fr) { std::printf(" failed: %s\n", fr.GetError().ToString().c_str()); break; }
                Draw(fr->commandBuffer, *fr);
                const auto e = sc->EndFrame(*fr);
                std::string seen;
                for (const auto& msg : m36::Messages()) seen += (seen.empty() ? " " : ", ") + msg.id;
                std::printf(" returned slot %u, image %u; EndFrame: %s\n    layer:%s\n", fr->frameIndex, fr->imageIndex,
                            e ? "succeeded" : NameOf(e.GetError().Code()).data(), seen.empty() ? " nothing" : seen.c_str());
                static bool quoted = false;   // the first acquire message's rule, as the layer quotes the specification
                for (const auto& msg : m36::Messages()) {
                    const auto at = msg.text.find("The Vulkan spec states: ");
                    if (quoted || msg.id.find("vkAcquireNextImageKHR-surface") == std::string::npos || at == std::string::npos) continue;
                    const std::string rule = msg.text.substr(at + 24, msg.text.find(" (https", at) - at - 24);
                    std::printf("    the specification, as the layer quotes it:\n%s", m36::Folded(rule, "      ", 80).c_str());
                    quoted = true;
                }
                ClearAll();
                std::fflush(stdout);
            }
            return;
        }
        std::string order, failed;
        int frames = 0;
        for (int k = 0; k < 8 && failed.empty(); ++k) {
            auto fr = sc->BeginFrame();
            REQUIRE(fr);
            Draw(fr->commandBuffer, *fr);
            const auto e = sc->EndFrame(*fr);
            order += "(" + std::to_string(fr->frameIndex) + "," + std::to_string(fr->imageIndex) + ") ";
            ++frames;
            if (!e) {   // "ValidationFailed: vkQueueSubmit2(handle_, ...": the code, and the call that returned it
                const std::string t = e.GetError().ToString();
                const auto colon = t.find(": ");
                failed = "EndFrame returned " + t.substr(0, colon) + ", from " + t.substr(colon + 2, t.find('(', colon) - colon - 2);
            }
        }
        (void)d->WaitIdle();
        const std::string title = std::to_string(frames) + (frames == 1 ? " frame" : " frames") + " with depth, " +
                                  (label ? label : "the engine's barriers") + "; " + std::to_string(sc->ImageCount()) + " images, " +
                                  Fmt(sc->DepthFormat());
        Report(title.c_str(), "(frame slot, image) of each: " + order + "\n  " +
                                  (failed.empty() ? std::string("EndFrame succeeded every time") : failed));
        if (label) return;
        REQUIRE(sc->Recreate({200u, 100u}));
        auto fr = sc->BeginFrame();
        REQUIRE(fr);
        Draw(fr->commandBuffer, *fr);
        REQUIRE(sc->EndFrame(*fr));
        REQUIRE(d->WaitIdle());
        char t[160];
        std::snprintf(t, sizeof t, "Recreate({200, 100}), then a frame: extent %u x %u", sc->Extent().width, sc->Extent().height);
        Report(t, {}, true);
    }

    // ---- raw Vulkan: the frame loop by hand, the render-finished semaphore per frame slot, then per image
    for (const bool perImage : {false, true}) {
        VkSwapchainCreateInfoKHR ci{VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR};
        ci.surface = raw; ci.minImageCount = 3u; ci.imageFormat = VK_FORMAT_B8G8R8A8_UNORM; ci.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
        VkSurfaceCapabilitiesKHR now{};
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(d->PhysicalHandle(), raw, &now);
        ci.imageExtent = now.currentExtent;   // a window's surface has a size of its own: the swapchain must have it
        if (now.currentExtent.width == UINT32_MAX) ci.imageExtent = {304u, 201u};   // a surface with none takes the swapchain's
        if (now.minImageCount > ci.minImageCount) ci.minImageCount = now.minImageCount;
        ci.imageArrayLayers = 1u; ci.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE; ci.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
        ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR; ci.presentMode = VK_PRESENT_MODE_FIFO_KHR; ci.clipped = VK_TRUE;
        VkSwapchainKHR swapchain = VK_NULL_HANDLE;
        REQUIRE(vkCreateSwapchainKHR(dev, &ci, nullptr, &swapchain) == VK_SUCCESS);
        uint32_t count = 0; vkGetSwapchainImagesKHR(dev, swapchain, &count, nullptr);
        std::vector<VkImage> images(count); vkGetSwapchainImagesKHR(dev, swapchain, &count, images.data());
        constexpr uint32_t kFrames = 2u;
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        pci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT; pci.queueFamilyIndex = d->GraphicsQueue().FamilyIndex();
        VkCommandPool pool = VK_NULL_HANDLE; REQUIRE(vkCreateCommandPool(dev, &pci, nullptr, &pool) == VK_SUCCESS);
        VkCommandBuffer cbs[kFrames]{};
        VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        ai.commandPool = pool; ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ai.commandBufferCount = kFrames;
        REQUIRE(vkAllocateCommandBuffers(dev, &ai, cbs) == VK_SUCCESS);
        VkSemaphoreCreateInfo sci{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        VkFenceCreateInfo fci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO}; fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        std::vector<VkSemaphore> acquired(kFrames), finished(perImage ? count : kFrames);
        std::vector<VkFence> fences(kFrames);
        for (auto& s : acquired) vkCreateSemaphore(dev, &sci, nullptr, &s);
        for (auto& s : finished) vkCreateSemaphore(dev, &sci, nullptr, &s);
        for (auto& x : fences) vkCreateFence(dev, &fci, nullptr, &x);
        ClearAll();
        std::string indices = "images acquired: ";
        for (uint32_t k = 0; k < 12u; ++k) {
            const uint32_t slot = k % kFrames;
            vkWaitForFences(dev, 1u, &fences[slot], VK_TRUE, UINT64_MAX);
            uint32_t index = 0;
            REQUIRE(vkAcquireNextImageKHR(dev, swapchain, UINT64_MAX, acquired[slot], VK_NULL_HANDLE, &index) >= 0);
            indices += std::to_string(index) + " ";
            vkResetFences(dev, 1u, &fences[slot]);
            VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
            vkResetCommandBuffer(cbs[slot], 0u);
            vkBeginCommandBuffer(cbs[slot], &bi);
            Barrier(cbs[slot], images[index], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                    VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_NONE, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
            const VkClearColorValue green{{0.f, 1.f, 0.f, 1.f}};
            const VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
            vkCmdClearColorImage(cbs[slot], images[index], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &green, 1u, &range);
            Barrier(cbs[slot], images[index], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                    VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_NONE);
            vkEndCommandBuffer(cbs[slot]);
            const VkSemaphore done = finished[perImage ? index : slot];
            VkSemaphoreSubmitInfo wait{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO}; wait.semaphore = acquired[slot]; wait.stageMask = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT;
            VkSemaphoreSubmitInfo signal{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO}; signal.semaphore = done; signal.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
            VkCommandBufferSubmitInfo cbi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO}; cbi.commandBuffer = cbs[slot];
            VkSubmitInfo2 sub{VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
            sub.waitSemaphoreInfoCount = 1u; sub.pWaitSemaphoreInfos = &wait; sub.commandBufferInfoCount = 1u; sub.pCommandBufferInfos = &cbi;
            sub.signalSemaphoreInfoCount = 1u; sub.pSignalSemaphoreInfos = &signal;
            REQUIRE(vkQueueSubmit2(d->GraphicsQueue().Handle(), 1u, &sub, fences[slot]) == VK_SUCCESS);
            VkPresentInfoKHR pi{VK_STRUCTURE_TYPE_PRESENT_INFO_KHR};
            pi.waitSemaphoreCount = 1u; pi.pWaitSemaphores = &done; pi.swapchainCount = 1u; pi.pSwapchains = &swapchain; pi.pImageIndices = &index;
            vkQueuePresentKHR(d->GraphicsQueue().Handle(), &pi);
        }
        vkDeviceWaitIdle(dev);
        const std::string title = "12 frames by hand, 2 slots, " + std::to_string(count) + " images, a render-finished semaphore per " +
                                  (perImage ? "image" : "slot");
        Report(title.c_str(), indices);
        for (auto s : acquired) vkDestroySemaphore(dev, s, nullptr);
        for (auto s : finished) vkDestroySemaphore(dev, s, nullptr);
        for (auto x : fences) vkDestroyFence(dev, x, nullptr);
        vkDestroyCommandPool(dev, pool, nullptr);
        vkDestroySwapchainKHR(dev, swapchain, nullptr);
    }
    vkDeviceWaitIdle(dev);
    // ---- the validation layer these measurements ran under: its own version, as the loader reports it
    uint32_t layers = 0; vkEnumerateInstanceLayerProperties(&layers, nullptr);
    std::vector<VkLayerProperties> lp(layers); vkEnumerateInstanceLayerProperties(&layers, lp.data());
    for (const auto& l : lp)
        if (std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation") == 0)
            std::printf("== the validation layer: %s, version %u.%u.%u, syncval_shader_accesses_heuristic on, as the tests set it\n",
                        l.layerName, VK_API_VERSION_MAJOR(l.specVersion), VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
}
