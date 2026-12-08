// Lesson 66's measurements, in plain Vulkan, with the validation layer's synchronization checks on: barriers between
// two uses of one image, a first draft's row against this lesson's, and what the layer says of each.
// Build, from this folder in a Developer Command Prompt: cl /nologo /std:c++20 /EHsc /W3 /I "%VULKAN_SDK%\Include"
// measure66.cpp /link /LIBPATH:"%VULKAN_SDK%\Lib" vulkan-1.lib. make.out was made by a script not in your copy.
#include <vulkan/vulkan.h>
#include "childprobe.hpp"   // each case in a process of its own: the program started again (Case, below)

#include <algorithm>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace
{
std::vector<std::string> g_ids;                                  // the layer's errors in this process, in order
std::vector<std::pair<std::string, std::string>> g_words;        // each VUID once, with the specification's words

VKAPI_ATTR VkBool32 VKAPI_CALL OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
    {
        const std::string id = data->pMessageIdName ? data->pMessageIdName : "?";
        bool before = false;
        for (const auto& seen : g_ids) before = before || seen == id;
        g_ids.push_back(id);
        if (!before)                                             // each kind once, as it first comes; Said counts them
        {
            std::printf("    the layer: %s\n", id.c_str());
            std::fflush(stdout);
        }
        const std::string text = data->pMessage ? data->pMessage : "";
        const size_t at = text.find("The Vulkan spec states: ");
        bool seen = false;
        for (const auto& w : g_words) seen = seen || w.first == id;
        if (!seen && at == std::string::npos)                    // no specification words: the layer's own message, once
        {
            g_words.emplace_back(id, text);
            std::fprintf(stderr, "%s\n    %s\n", id.c_str(), text.c_str());
            std::fflush(stderr);
        }
        if (!seen && at != std::string::npos)
        {
            std::string words = text.substr(at + 24u);
            const size_t link = words.find(" (https://");
            if (link != std::string::npos) words.resize(link);
            g_words.emplace_back(id, words);
            std::fprintf(stderr, "%s\n    %s\n", id.c_str(), words.c_str());   // at once: a case that hangs is killed
            std::fflush(stderr);
        }
    }
    return VK_FALSE;
}

// The words, wrapped at 88 columns after an indent.
void PrintWrapped(const std::string& text, const char* indent)
{
    std::string line;
    size_t pos = 0u;
    while (pos < text.size())
    {
        size_t space = text.find(' ', pos);
        if (space == std::string::npos) space = text.size();
        const std::string word = text.substr(pos, space - pos);
        if (!line.empty() && std::strlen(indent) + line.size() + 1u + word.size() > 88u)
        {
            std::printf("%s%s\n", indent, line.c_str());
            line.clear();
        }
        line += (line.empty() ? "" : " ") + word;
        pos = space + 1u;
    }
    if (!line.empty()) std::printf("%s%s\n", indent, line.c_str());
}

// The layer's errors are printed as they come (OnMessage); this says so when there were none since the mark.
void Said(size_t mark)
{
    if (g_ids.size() == mark) std::printf("    the layer: nothing\n");
    else if (g_ids.size() - mark > 1u) std::printf("    the layer's errors in all: %zu\n", g_ids.size() - mark);
}

const char* Name(VkResult r)
{
    switch (r)
    {
        case VK_SUCCESS: return "VK_SUCCESS";
        case VK_TIMEOUT: return "VK_TIMEOUT";
        case VK_NOT_READY: return "VK_NOT_READY";
        case VK_ERROR_DEVICE_LOST: return "VK_ERROR_DEVICE_LOST";
        case VK_ERROR_INITIALIZATION_FAILED: return "VK_ERROR_INITIALIZATION_FAILED";
        case VK_ERROR_OUT_OF_HOST_MEMORY: return "VK_ERROR_OUT_OF_HOST_MEMORY";
        case VK_ERROR_UNKNOWN: return "VK_ERROR_UNKNOWN";
        default: return "another VkResult";
    }
}

struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};
    VkResult created{VK_SUCCESS};

    explicit Gpu(uint32_t queueCount = 1u, bool validation = true)
    {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        const char* layer = "VK_LAYER_KHRONOS_validation";
        const char* exts[2]{VK_KHR_SURFACE_EXTENSION_NAME, VK_EXT_DEBUG_UTILS_EXTENSION_NAME};   // the surface: swapchain needs it
        // The layer's synchronization validation too: it is off unless asked for, and it is what checks hazards.
        const VkValidationFeatureEnableEXT sync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
        VkValidationFeaturesEXT features{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT};
        features.enabledValidationFeatureCount = 1u;
        features.pEnabledValidationFeatures = &sync;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pNext = validation ? &features : nullptr;
        ici.pApplicationInfo = &app;
        ici.enabledLayerCount = validation ? 1u : 0u;
        ici.ppEnabledLayerNames = &layer;
        ici.enabledExtensionCount = validation ? 2u : 1u;
        ici.ppEnabledExtensionNames = exts;
        if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) std::exit(1);
        if (validation)
        {
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        mi.pfnUserCallback = OnMessage;
        reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"))(
            instance, &mi, nullptr, &messenger);
        }
        uint32_t n = 1u;
        vkEnumeratePhysicalDevices(instance, &n, &physical);
        const float priorities[2]{1.0f, 1.0f};
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueFamilyIndex = 0u;
        qi.queueCount = queueCount;
        qi.pQueuePriorities = priorities;
        VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        v12.timelineSemaphore = VK_TRUE;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        v13.synchronization2 = VK_TRUE;
        v13.dynamicRendering = VK_TRUE;
        v12.pNext = &v13;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        di.pNext = &v12;
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        const char* swapchain = VK_KHR_SWAPCHAIN_EXTENSION_NAME;    // for the layout PRESENT_SRC_KHR
        di.enabledExtensionCount = 1u;
        di.ppEnabledExtensionNames = &swapchain;
        created = vkCreateDevice(physical, &di, nullptr, &device);
        if (created == VK_SUCCESS) vkGetDeviceQueue(device, 0u, 0u, &queue);
    }
    ~Gpu()
    {
        if (device) vkDestroyDevice(device, nullptr);
        if (messenger)
            reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"))(
                instance, messenger, nullptr);
        vkDestroyInstance(instance, nullptr);
    }
    Gpu(const Gpu&) = delete;
    Gpu& operator=(const Gpu&) = delete;
};

VkCommandPool Pool(const Gpu& gpu, VkCommandPoolCreateFlags flags)
{
    VkCommandPoolCreateInfo ci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    ci.flags = flags;
    ci.queueFamilyIndex = 0u;
    VkCommandPool pool{};
    vkCreateCommandPool(gpu.device, &ci, nullptr, &pool);
    return pool;
}

VkCommandBuffer Allocate(const Gpu& gpu, VkCommandPool pool)
{
    VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    ai.commandPool = pool;
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1u;
    VkCommandBuffer cb{};
    vkAllocateCommandBuffers(gpu.device, &ai, &cb);
    return cb;
}

VkResult Begin(VkCommandBuffer cb, VkCommandBufferUsageFlags usage)
{
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = usage;
    return vkBeginCommandBuffer(cb, &bi);
}

// A buffer that fills the target with value, begun with usage and ended.
// One submission: cb (may be null), an optional wait and signal (value 0 for a binary semaphore), and a fence.
VkResult Submit(const Gpu& gpu, VkCommandBuffer cb, VkSemaphore wait = VK_NULL_HANDLE, uint64_t waitValue = 0u,
                VkSemaphore signal = VK_NULL_HANDLE, uint64_t signalValue = 0u, VkFence fence = VK_NULL_HANDLE)
{
    VkCommandBufferSubmitInfo c{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO};
    c.commandBuffer = cb;
    VkSemaphoreSubmitInfo w{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO};
    w.semaphore = wait;
    w.value = waitValue;
    w.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    VkSemaphoreSubmitInfo s{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO};
    s.semaphore = signal;
    s.value = signalValue;
    s.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    VkSubmitInfo2 si{VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
    si.commandBufferInfoCount = cb ? 1u : 0u;
    si.pCommandBufferInfos = &c;
    si.waitSemaphoreInfoCount = wait ? 1u : 0u;
    si.pWaitSemaphoreInfos = &w;
    si.signalSemaphoreInfoCount = signal ? 1u : 0u;
    si.pSignalSemaphoreInfos = &s;
    return vkQueueSubmit2(gpu.queue, 1u, &si, fence);
}

// Runs body in a child process, which has seconds to finish; says how it ended if not normally (childprobe.hpp).
using childprobe::Case;

// The validation layer the loader offers, as it describes itself, and the GPU: the first line of make.out.
void SayWhere()
{
    uint32_t n = 0u;
    vkEnumerateInstanceLayerProperties(&n, nullptr);
    std::vector<VkLayerProperties> layers(n);
    vkEnumerateInstanceLayerProperties(&n, layers.data());
    for (const auto& l : layers)
        if (std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation") == 0)
            std::printf("== %s, version %u.%u.%u", l.layerName, VK_API_VERSION_MAJOR(l.specVersion),
                        VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    VkInstance instance{};
    if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) std::exit(1);
    uint32_t count = 1u;
    VkPhysicalDevice physical{};
    vkEnumeratePhysicalDevices(instance, &count, &physical);
    VkPhysicalDeviceProperties p{};
    vkGetPhysicalDeviceProperties(physical, &p);
    std::printf(", synchronization validation on; the GPU: %s\n", p.deviceName);
    std::fflush(stdout);
    vkDestroyInstance(instance, nullptr);
}


uint32_t TypeFor(const Gpu& gpu, uint32_t bits, VkMemoryPropertyFlags want)
{
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(gpu.physical, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
        if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
    return 0u;
}

// A 16 x 16 image with memory of its own, and a view.
struct Image
{
    const Gpu& gpu;
    VkImage image{};
    VkDeviceMemory memory{};
    VkImageView view{};
    VkImageAspectFlags aspect{};
    Image(const Gpu& g, VkFormat format, VkImageUsageFlags usage, VkImageAspectFlags a) : gpu(g), aspect(a)
    {
        VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ci.imageType = VK_IMAGE_TYPE_2D;
        ci.format = format;
        ci.extent = {16u, 16u, 1u};
        ci.mipLevels = 1u;
        ci.arrayLayers = 1u;
        ci.samples = VK_SAMPLE_COUNT_1_BIT;
        ci.usage = usage;
        vkCreateImage(g.device, &ci, nullptr, &image);
        VkMemoryRequirements r;
        vkGetImageMemoryRequirements(g.device, image, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = TypeFor(g, r.memoryTypeBits, 0u);
        vkAllocateMemory(g.device, &ai, nullptr, &memory);
        vkBindImageMemory(g.device, image, memory, 0u);
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = image;
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = format;
        vi.subresourceRange = {a, 0u, 1u, 0u, 1u};
        vkCreateImageView(g.device, &vi, nullptr, &view);
    }
    ~Image()
    {
        vkDestroyImageView(gpu.device, view, nullptr);
        vkDestroyImage(gpu.device, image, nullptr);
        vkFreeMemory(gpu.device, memory, nullptr);
    }
};

// A host-visible buffer of 2048 bytes for copies in and out.
struct Buffer
{
    const Gpu& gpu;
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    explicit Buffer(const Gpu& g) : gpu(g)
    {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = 2048u;
        bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        vkCreateBuffer(g.device, &bi, nullptr, &buffer);
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(g.device, buffer, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = TypeFor(g, r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
        vkAllocateMemory(g.device, &ai, nullptr, &memory);
        vkBindBufferMemory(g.device, buffer, memory, 0u);
    }
    ~Buffer()
    {
        vkDestroyBuffer(gpu.device, buffer, nullptr);
        vkFreeMemory(gpu.device, memory, nullptr);
    }
};

// One side of a barrier: a stage, an access and a layout, as the usage table gives them.
struct Side
{
    VkPipelineStageFlags2 stage;
    VkAccessFlags2 access;
    VkImageLayout layout;
};

void Barrier(VkCommandBuffer cb, const Image& image, Side from, Side to)
{
    VkImageMemoryBarrier2 m{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    m.srcStageMask = from.stage;
    m.srcAccessMask = from.access;
    m.dstStageMask = to.stage;
    m.dstAccessMask = to.access;
    m.oldLayout = from.layout;
    m.newLayout = to.layout;
    m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    m.image = image.image;
    m.subresourceRange = {image.aspect, 0u, 1u, 0u, 1u};
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.imageMemoryBarrierCount = 1u;
    d.pImageMemoryBarriers = &m;
    vkCmdPipelineBarrier2(cb, &d);
}

// A rendering that only clears, or loads, and stores its one attachment: no draw, no pipeline.
void Render(VkCommandBuffer cb, const Image& image, bool depth, VkAttachmentLoadOp load)
{
    VkRenderingAttachmentInfo a{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    a.imageView = image.view;
    a.imageLayout = depth ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    a.loadOp = load;
    a.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    if (depth) a.clearValue.depthStencil = {1.0f, 0u};
    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.renderArea = {{0, 0}, {16u, 16u}};
    ri.layerCount = 1u;
    if (depth)
        ri.pDepthAttachment = &a;
    else
    {
        ri.colorAttachmentCount = 1u;
        ri.pColorAttachments = &a;
    }
    vkCmdBeginRendering(cb, &ri);
    vkCmdEndRendering(cb);
}

void CopyOut(VkCommandBuffer cb, const Image& image, const Buffer& out)
{
    VkBufferImageCopy copy{};
    copy.imageSubresource = {image.aspect, 0u, 0u, 1u};
    copy.imageExtent = {16u, 16u, 1u};
    vkCmdCopyImageToBuffer(cb, image.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.buffer, 1u, &copy);
}

void CopyIn(VkCommandBuffer cb, const Image& image, const Buffer& in)
{
    VkBufferImageCopy copy{};
    copy.imageSubresource = {image.aspect, 0u, 0u, 1u};
    copy.imageExtent = {16u, 16u, 1u};
    vkCmdCopyBufferToImage(cb, in.buffer, image.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &copy);
}

constexpr VkImageLayout kColour = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
constexpr VkImageLayout kDepth = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
constexpr VkImageLayout kSrc = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
constexpr VkImageLayout kDst = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
const Side kStart{VK_PIPELINE_STAGE_2_NONE, 0u, VK_IMAGE_LAYOUT_UNDEFINED};
// A first draft of the table's rows: the colour write alone, depth at the early tests alone.
const Side kColourDraft{VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, kColour};
const Side kDepthDraft{VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, kDepth};
// The depth row's stages with the write alone: the read is what the destination half would lack.
const Side kDepthWriteOnly{VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                           VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, kDepth};
const Side kTransferSource{VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT, kSrc};
const Side kTransferDest{VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, kDst};
const Side kSampled{VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
// This lesson's.
const Side kColourNow{VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                      VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, kColour};
const Side kDepthNow{VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                     VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, kDepth};

constexpr VkImageUsageFlags kColourUse = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                                         VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
constexpr VkImageUsageFlags kDepthUse = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;

// A source half as BarrierFor makes it: the stage, and of the access only the writes.
Side Source(Side use)
{
    constexpr VkAccessFlags2 writes = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT |
                                      VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT;
    return Side{use.stage, use.access & writes, use.layout};
}

// Records `body` into one command buffer, submits it, waits, and says what the layer reported.
template <typename Body>
void Run(const Gpu& gpu, Body body)
{
    const VkCommandPool pool = Pool(gpu, 0u);
    const VkCommandBuffer cb = Allocate(gpu, pool);
    Begin(cb, 0u);
    const size_t mark = g_ids.size();
    body(cb);
    vkEndCommandBuffer(cb);
    Submit(gpu, cb);
    vkQueueWaitIdle(gpu.queue);
    Said(mark);
    vkDestroyCommandPool(gpu.device, pool, nullptr);
}

void ToPresent(VkPipelineStageFlags2 stage, VkAccessFlags2 access)
{
    Gpu gpu;
    Image c(gpu, VK_FORMAT_R8G8B8A8_UNORM, kColourUse, VK_IMAGE_ASPECT_COLOR_BIT);
    Run(gpu, [&](VkCommandBuffer cb) {
        Barrier(cb, c, kStart, kColourNow);
        Render(cb, c, false, VK_ATTACHMENT_LOAD_OP_CLEAR);
        Barrier(cb, c, Source(kColourNow), Side{stage, access, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR});
    });
}

void DepthOut(Side depth)
{
    Gpu gpu;
    Image d(gpu, VK_FORMAT_D32_SFLOAT, kDepthUse, VK_IMAGE_ASPECT_DEPTH_BIT);
    Buffer out(gpu);
    Run(gpu, [&](VkCommandBuffer cb) {
        Barrier(cb, d, kStart, depth);
        Render(cb, d, true, VK_ATTACHMENT_LOAD_OP_CLEAR);
        Barrier(cb, d, Source(depth), kTransferSource);
        CopyOut(cb, d, out);
    });
}

// Copied into, then moved to an attachment layout by a barrier into `into`, then rendered with LOAD_OP_LOAD: the load
// reads what the copy wrote and the barrier's change of layout rewrote.
void ThenLoaded(bool depth, Side into)
{
    Gpu gpu;
    Image i(gpu, depth ? VK_FORMAT_D32_SFLOAT : VK_FORMAT_R8G8B8A8_UNORM,
            depth ? kDepthUse | VK_IMAGE_USAGE_TRANSFER_DST_BIT : kColourUse, depth ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT);
    Buffer in(gpu);
    Run(gpu, [&](VkCommandBuffer cb) {
        Barrier(cb, i, kStart, kTransferDest);
        CopyIn(cb, i, in);
        Barrier(cb, i, Source(kTransferDest), into);
        Render(cb, i, depth, VK_ATTACHMENT_LOAD_OP_LOAD);
    });
}

void ReadThenLayout(Side from)
{
    Gpu gpu;
    Image c(gpu, VK_FORMAT_R8G8B8A8_UNORM, kColourUse, VK_IMAGE_ASPECT_COLOR_BIT);
    Buffer out(gpu);
    Run(gpu, [&](VkCommandBuffer cb) {
        Barrier(cb, c, kStart, kTransferSource);
        CopyOut(cb, c, out);
        Barrier(cb, c, from, kSampled);
    });
}
} // namespace

int main()
{
    SayWhere();
    Case("1. colour copied in, then loaded by a rendering; the destination the write alone:", [] { ThenLoaded(false, kColourDraft); });
    Case("2. the same, the destination COLOR_ATTACHMENT_READ and _WRITE:", [] { ThenLoaded(false, kColourNow); });
    Case("3. depth rendered, then copied out; the source EARLY_FRAGMENT_TESTS alone:", [] { DepthOut(kDepthDraft); });
    Case("4. the same, the source EARLY and LATE fragment tests:", [] { DepthOut(kDepthNow); });
    Case("5. depth copied in, then loaded by a rendering; the destination the write alone:", [] { ThenLoaded(true, kDepthWriteOnly); });
    Case("6. the same, the destination DEPTH_STENCIL_ATTACHMENT_READ and _WRITE:", [] { ThenLoaded(true, kDepthNow); });
    Case("7. copied into twice, no barrier between:", [] {
        Gpu gpu;
        Image c(gpu, VK_FORMAT_R8G8B8A8_UNORM, kColourUse, VK_IMAGE_ASPECT_COLOR_BIT);
        Buffer in(gpu);
        Run(gpu, [&](VkCommandBuffer cb) {
            Barrier(cb, c, kStart, kTransferDest);
            CopyIn(cb, c, in);
            CopyIn(cb, c, in);
        });
    });
    Case("8. copied out twice, no barrier between:", [] {
        Gpu gpu;
        Image c(gpu, VK_FORMAT_R8G8B8A8_UNORM, kColourUse, VK_IMAGE_ASPECT_COLOR_BIT);
        Buffer out(gpu), again(gpu);
        Run(gpu, [&](VkCommandBuffer cb) {
            Barrier(cb, c, kStart, kTransferSource);
            CopyOut(cb, c, out);
            CopyOut(cb, c, again);
        });
    });
    Case("9. copied out, then its layout changed for sampling, the source stage NONE:", [] {
        ReadThenLayout(Side{VK_PIPELINE_STAGE_2_NONE, 0u, kSrc});
    });
    Case("10. the same, the source COPY, as BarrierFor gives it after TransferSource:",
         [] { ReadThenLayout(Source(kTransferSource)); });
    Case("11. colour handed to presentation: COLOR_ATTACHMENT_OUTPUT, access 0:",
         [] { ToPresent(VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, 0u); });
    Case("12. the same, access MEMORY_READ:",
         [] { ToPresent(VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_MEMORY_READ_BIT); });
    Case("13. a barrier of zeros: no stages, no access, both layouts UNDEFINED:", [] {
        Gpu gpu;
        Image c(gpu, VK_FORMAT_R8G8B8A8_UNORM, kColourUse, VK_IMAGE_ASPECT_COLOR_BIT);
        Run(gpu, [&](VkCommandBuffer cb) { Barrier(cb, c, kStart, kStart); });
    });
    return 0;
}
