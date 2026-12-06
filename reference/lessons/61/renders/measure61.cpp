// Lesson 61's measurements, in plain Vulkan: secondary command buffers run inside a primary's dynamic rendering, and
// what the validation layer says of each way the two can disagree: the rendering's flags, the attachments' count and
// formats, the samples, the view mask, the usage flag, a primary executed as a secondary, one secondary executed twice;
// a pipeline bound in the primary and not in the secondary; and a secondary inside an occlusion query, with the
// inheritedQueries feature this GPU has or lacks. Each case runs in a child process of its own, in a new device.
#include <shaderc/shaderc.h>
#include <vulkan/vulkan.h>

#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <optional>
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
        const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pApplicationInfo = &app;
        ici.enabledLayerCount = validation ? 1u : 0u;
        ici.ppEnabledLayerNames = &layer;
        ici.enabledExtensionCount = validation ? 1u : 0u;
        ici.ppEnabledExtensionNames = &ext;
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
        VkPhysicalDeviceVulkan11Features v11{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
        v11.multiview = VK_TRUE;
        v12.pNext = &v13;
        v13.pNext = &v11;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        di.pNext = &v12;
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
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

// A host-visible, coherent buffer of 64 bytes that a fill writes; Word() reads its first word.
struct Target
{
    const Gpu& gpu;
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    uint32_t* words{};
    explicit Target(const Gpu& g) : gpu(g)
    {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = 64u;
        bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        vkCreateBuffer(gpu.device, &bi, nullptr, &buffer);
        VkMemoryRequirements req;
        vkGetBufferMemoryRequirements(gpu.device, buffer, &req);
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(gpu.physical, &mp);
        const VkMemoryPropertyFlags want = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = req.size;
        for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
            if ((req.memoryTypeBits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) { ai.memoryTypeIndex = i; break; }
        vkAllocateMemory(gpu.device, &ai, nullptr, &memory);
        vkBindBufferMemory(gpu.device, buffer, memory, 0u);
        void* p = nullptr;
        vkMapMemory(gpu.device, memory, 0u, VK_WHOLE_SIZE, 0u, &p);
        words = static_cast<uint32_t*>(p);
        std::memset(words, 0, 64u);
    }
    ~Target()
    {
        vkDestroyBuffer(gpu.device, buffer, nullptr);
        vkFreeMemory(gpu.device, memory, nullptr);
    }
    uint32_t Word() const { return words[0]; }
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
VkCommandBuffer Fill(const Gpu& gpu, VkCommandPool pool, const Target& t, uint32_t value, VkCommandBufferUsageFlags usage)
{
    VkCommandBuffer cb = Allocate(gpu, pool);
    Begin(cb, usage);
    vkCmdFillBuffer(cb, t.buffer, 0u, VK_WHOLE_SIZE, value);
    vkEndCommandBuffer(cb);
    return cb;
}

VkSemaphore Timeline(const Gpu& gpu, uint64_t initial)
{
    VkSemaphoreTypeCreateInfo type{VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO};
    type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
    type.initialValue = initial;
    VkSemaphoreCreateInfo ci{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    ci.pNext = &type;
    VkSemaphore s{};
    vkCreateSemaphore(gpu.device, &ci, nullptr, &s);
    return s;
}

uint64_t Value(const Gpu& gpu, VkSemaphore s)
{
    uint64_t v = 0u;
    const VkResult r = vkGetSemaphoreCounterValue(gpu.device, s, &v);
    if (r != VK_SUCCESS) std::printf("    vkGetSemaphoreCounterValue: %s\n", Name(r));
    return v;
}

void HostSignal(const Gpu& gpu, VkSemaphore s, uint64_t value)
{
    VkSemaphoreSignalInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_SIGNAL_INFO};
    si.semaphore = s;
    si.value = value;
    vkSignalSemaphore(gpu.device, &si);
}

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

VkFence MakeFence(const Gpu& gpu, bool signalled)
{
    VkFenceCreateInfo ci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    ci.flags = signalled ? VK_FENCE_CREATE_SIGNALED_BIT : 0u;
    VkFence f{};
    vkCreateFence(gpu.device, &ci, nullptr, &f);
    return f;
}

// Runs body in a child process, which has seconds to finish; says how it ended if not normally.
template <typename Body>
void Case(const char* title, Body body, unsigned seconds = 10u)
{
    std::printf("%s\n", title);
    std::fflush(stdout);
    const pid_t child = fork();
    if (child == 0)
    {
        alarm(seconds);
        body();
        std::fflush(stdout);
        _exit(0);
    }
    int status = 0;
    waitpid(child, &status, 0);
    if (WIFSIGNALED(status))
        std::printf("    the process %s\n", WTERMSIG(status) == SIGALRM ? "still had not finished after the time it was given: it hung"
                                                                          : (std::string("was killed by signal ") + std::to_string(WTERMSIG(status))).c_str());
}


// One 64 x 64 RGBA8 colour image (and, when asked, a D32 depth image), with views, for rendering into.
struct Target2D
{
    const Gpu& gpu;
    VkImage image{}, depth{};
    VkImageView view{}, depthView{};
    VkDeviceMemory memory{}, depthMemory{};
    Target2D(const Gpu& g, VkFormat format) : gpu(g)
    {
        Make(format, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT, image, memory, view);
        Make(VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, depth, depthMemory, depthView);
    }
    void Make(VkFormat format, VkImageUsageFlags usage, VkImageAspectFlags aspect, VkImage& img, VkDeviceMemory& mem, VkImageView& v)
    {
        VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ci.imageType = VK_IMAGE_TYPE_2D;
        ci.format = format;
        ci.extent = {64u, 64u, 1u};
        ci.mipLevels = 1u;
        ci.arrayLayers = 1u;
        ci.samples = VK_SAMPLE_COUNT_1_BIT;
        ci.usage = usage;
        vkCreateImage(gpu.device, &ci, nullptr, &img);
        VkMemoryRequirements req;
        vkGetImageMemoryRequirements(gpu.device, img, &req);
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(gpu.physical, &mp);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = req.size;
        for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
            if (req.memoryTypeBits & (1u << i)) { ai.memoryTypeIndex = i; break; }
        vkAllocateMemory(gpu.device, &ai, nullptr, &mem);
        vkBindImageMemory(gpu.device, img, mem, 0u);
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = img;
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = format;
        vi.subresourceRange = {aspect, 0u, 1u, 0u, 1u};
        vkCreateImageView(gpu.device, &vi, nullptr, &v);
    }
    ~Target2D()
    {
        vkDestroyImageView(gpu.device, view, nullptr);
        vkDestroyImageView(gpu.device, depthView, nullptr);
        vkDestroyImage(gpu.device, image, nullptr);
        vkDestroyImage(gpu.device, depth, nullptr);
        vkFreeMemory(gpu.device, memory, nullptr);
        vkFreeMemory(gpu.device, depthMemory, nullptr);
    }
};

void ToLayout(VkCommandBuffer cb, VkImage image, VkImageAspectFlags aspect, VkImageLayout from, VkImageLayout to,
              VkPipelineStageFlags2 src, VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dst, VkAccessFlags2 dstAccess)
{
    VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    b.srcStageMask = src; b.srcAccessMask = srcAccess; b.dstStageMask = dst; b.dstAccessMask = dstAccess;
    b.oldLayout = from; b.newLayout = to; b.image = image;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.subresourceRange = {aspect, 0u, 1u, 0u, 1u};
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.imageMemoryBarrierCount = 1u;
    d.pImageMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cb, &d);
}

// What a secondary says it will draw into, and how it is begun.
struct Inherit
{
    std::vector<VkFormat> colors{VK_FORMAT_R8G8B8A8_UNORM};
    VkFormat depth{VK_FORMAT_UNDEFINED};
    VkSampleCountFlagBits samples{VK_SAMPLE_COUNT_1_BIT};
    uint32_t viewMask{0u};
    VkCommandBufferUsageFlags usage{VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT | VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT};
    bool occlusion{false};
};

// A secondary that clears `rect` of colour attachment 0 to `rgba`, recorded as `in` says.
VkCommandBuffer Secondary(const Gpu& gpu, VkCommandPool pool, const Inherit& in, VkRect2D rect, const float rgba[4])
{
    VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    ai.commandPool = pool;
    ai.level = VK_COMMAND_BUFFER_LEVEL_SECONDARY;
    ai.commandBufferCount = 1u;
    VkCommandBuffer cb{};
    vkAllocateCommandBuffers(gpu.device, &ai, &cb);
    VkCommandBufferInheritanceRenderingInfo ri{VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_RENDERING_INFO};
    ri.colorAttachmentCount = uint32_t(in.colors.size());
    ri.pColorAttachmentFormats = in.colors.data();
    ri.depthAttachmentFormat = in.depth;
    ri.rasterizationSamples = in.samples;
    ri.viewMask = in.viewMask;
    VkCommandBufferInheritanceInfo ii{VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO};
    ii.pNext = &ri;
    ii.occlusionQueryEnable = in.occlusion ? VK_TRUE : VK_FALSE;
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = in.usage;
    bi.pInheritanceInfo = &ii;
    vkBeginCommandBuffer(cb, &bi);
    if (in.usage & VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT)
    {
        VkClearAttachment clear{};
        clear.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        clear.colorAttachment = 0u;
        std::memcpy(clear.clearValue.color.float32, rgba, 16u);
        VkClearRect r{rect, 0u, 1u};
        vkCmdClearAttachments(cb, 1u, &clear, 1u, &r);
    }
    vkEndCommandBuffer(cb);
    return cb;
}

struct WhitePipeline;
void BindFirst(const WhitePipeline& w, VkCommandBuffer cb);

// The primary: the image to COLOR_ATTACHMENT_OPTIMAL, cleared black, rendering begun with `flags` (and the depth image
// when withDepth), the secondaries executed, rendering ended, the image copied into `readback`. Returns the primary.
VkCommandBuffer Primary(const Gpu& gpu, VkCommandPool pool, const Target2D& t, VkRenderingFlags flags, bool withDepth,
                        const std::vector<VkCommandBuffer>& secondaries, const Target& readback, VkQueryPool query = VK_NULL_HANDLE,
                        const struct WhitePipeline* bindFirst = nullptr)
{
    VkCommandBuffer cb = Allocate(gpu, pool);
    Begin(cb, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
    ToLayout(cb, t.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
             VK_PIPELINE_STAGE_2_NONE, 0u, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    if (withDepth)
        ToLayout(cb, t.depth, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                 VK_PIPELINE_STAGE_2_NONE, 0u, VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);
    if (query) vkCmdResetQueryPool(cb, query, 0u, 1u);
    VkRenderingAttachmentInfo color{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    color.imageView = t.view;
    color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingAttachmentInfo depth{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    depth.imageView = t.depthView;
    depth.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    depth.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.clearValue.depthStencil = {1.0f, 0u};
    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.flags = flags;
    ri.renderArea = {{0, 0}, {64u, 64u}};
    ri.layerCount = 1u;
    ri.colorAttachmentCount = 1u;
    ri.pColorAttachments = &color;
    ri.pDepthAttachment = withDepth ? &depth : nullptr;
    if (query) vkCmdBeginQuery(cb, query, 0u, 0u);
    vkCmdBeginRendering(cb, &ri);
    if (bindFirst) BindFirst(*bindFirst, cb);
    if (!secondaries.empty()) vkCmdExecuteCommands(cb, uint32_t(secondaries.size()), secondaries.data());
    vkCmdEndRendering(cb);
    if (query) vkCmdEndQuery(cb, query, 0u);
    ToLayout(cb, t.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
             VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
    VkBufferImageCopy copy{};
    copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    copy.imageExtent = {4u, 1u, 1u};                    // the first 4 pixels of row 0 is all the readback holds (64 bytes)
    vkCmdCopyImageToBuffer(cb, t.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.buffer, 1u, &copy);
    vkEndCommandBuffer(cb);
    return cb;
}

std::vector<uint32_t> Compile(const char* glsl, shaderc_shader_kind kind)
{
    shaderc_compiler_t c = shaderc_compiler_initialize();
    shaderc_compile_options_t o = shaderc_compile_options_initialize();
    shaderc_compile_options_set_target_env(o, shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_3);
    shaderc_compilation_result_t r = shaderc_compile_into_spv(c, glsl, std::strlen(glsl), kind, "m.glsl", "main", o);
    if (shaderc_result_get_compilation_status(r) != shaderc_compilation_status_success)
    {
        std::printf("compile failed: %s\n", shaderc_result_get_error_message(r));
        std::exit(1);
    }
    const auto* w = reinterpret_cast<const uint32_t*>(shaderc_result_get_bytes(r));
    std::vector<uint32_t> words(w, w + shaderc_result_get_length(r) / 4u);
    shaderc_result_release(r);
    shaderc_compile_options_release(o);
    shaderc_compiler_release(c);
    return words;
}


// A pipeline that draws a triangle covering the picture, white, into one R8G8B8A8_UNORM attachment; viewport and
// scissor dynamic.
struct WhitePipeline
{
    const Gpu& gpu;
    VkPipelineLayout layout{};
    VkPipeline pipeline{};
    explicit WhitePipeline(const Gpu& g) : gpu(g)
    {
        const auto vs = Compile("#version 450\nvoid main() { vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);"
                                " gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0); }\n", shaderc_vertex_shader);
        const auto fs = Compile("#version 450\nlayout(location = 0) out vec4 color; void main() { color = vec4(1.0); }\n",
                                shaderc_fragment_shader);
        VkShaderModule modules[2]{};
        for (int i = 0; i < 2; ++i)
        {
            const auto& code = i ? fs : vs;
            VkShaderModuleCreateInfo mi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
            mi.codeSize = code.size() * 4u;
            mi.pCode = code.data();
            vkCreateShaderModule(gpu.device, &mi, nullptr, &modules[i]);
        }
        VkPipelineShaderStageCreateInfo stages[2]{{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}, {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
        stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT; stages[0].module = modules[0]; stages[0].pName = "main";
        stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; stages[1].module = modules[1]; stages[1].pName = "main";
        VkPipelineVertexInputStateCreateInfo vin{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
        ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
        vp.viewportCount = 1u;
        vp.scissorCount = 1u;
        VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        rs.lineWidth = 1.0f;
        VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
        ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineColorBlendAttachmentState att{};
        att.colorWriteMask = 0xFu;
        VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        cb.attachmentCount = 1u;
        cb.pAttachments = &att;
        const VkDynamicState dyn[2]{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        VkPipelineDynamicStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
        ds.dynamicStateCount = 2u;
        ds.pDynamicStates = dyn;
        const VkFormat format = VK_FORMAT_R8G8B8A8_UNORM;
        VkPipelineRenderingCreateInfo pr{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
        pr.colorAttachmentCount = 1u;
        pr.pColorAttachmentFormats = &format;
        VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        vkCreatePipelineLayout(gpu.device, &li, nullptr, &layout);
        VkGraphicsPipelineCreateInfo gi{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
        gi.pNext = &pr;
        gi.stageCount = 2u;
        gi.pStages = stages;
        gi.pVertexInputState = &vin;
        gi.pInputAssemblyState = &ia;
        gi.pViewportState = &vp;
        gi.pRasterizationState = &rs;
        gi.pMultisampleState = &ms;
        gi.pColorBlendState = &cb;
        gi.pDynamicState = &ds;
        gi.layout = layout;
        vkCreateGraphicsPipelines(gpu.device, VK_NULL_HANDLE, 1u, &gi, nullptr, &pipeline);
        for (VkShaderModule m : modules) vkDestroyShaderModule(gpu.device, m, nullptr);
    }
    ~WhitePipeline()
    {
        vkDestroyPipeline(gpu.device, pipeline, nullptr);
        vkDestroyPipelineLayout(gpu.device, layout, nullptr);
    }
    void BindAndSize(VkCommandBuffer cb) const
    {
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        const VkViewport v{0.f, 0.f, 64.f, 64.f, 0.f, 1.f};
        const VkRect2D s{{0, 0}, {64u, 64u}};
        vkCmdSetViewport(cb, 0u, 1u, &v);
        vkCmdSetScissor(cb, 0u, 1u, &s);
    }
};

// A secondary that draws the triangle, binding the pipeline and setting the viewport and scissor itself when `own`.
VkCommandBuffer DrawingSecondary(const Gpu& gpu, VkCommandPool pool, const WhitePipeline& w, bool own)
{
    VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    ai.commandPool = pool;
    ai.level = VK_COMMAND_BUFFER_LEVEL_SECONDARY;
    ai.commandBufferCount = 1u;
    VkCommandBuffer cb{};
    vkAllocateCommandBuffers(gpu.device, &ai, &cb);
    const VkFormat format = VK_FORMAT_R8G8B8A8_UNORM;
    VkCommandBufferInheritanceRenderingInfo ri{VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_RENDERING_INFO};
    ri.colorAttachmentCount = 1u;
    ri.pColorAttachmentFormats = &format;
    ri.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkCommandBufferInheritanceInfo ii{VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO};
    ii.pNext = &ri;
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT | VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    bi.pInheritanceInfo = &ii;
    vkBeginCommandBuffer(cb, &bi);
    if (own) w.BindAndSize(cb);
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
    vkEndCommandBuffer(cb);
    return cb;
}

void BindFirst(const WhitePipeline& w, VkCommandBuffer cb) { w.BindAndSize(cb); }

// The attachments of one rendering, each optional, and what a secondary run in it is told. Added 8 November: the
// stencil format, and the samples of a rendering with no colour attachment, which the cases above do not reach.
struct Attachments
{
    bool color{true};                                            // one R8G8B8A8_UNORM colour attachment
    VkFormat depth{VK_FORMAT_UNDEFINED};                         // a depth-only image of this format, as pDepthAttachment
    VkFormat stencil{VK_FORMAT_UNDEFINED};                       // a stencil-only image of this format, as pStencilAttachment
};

// One image of `format`, 64 x 64, one sample, with a view of `aspect`; destroyed with the device's objects below.
struct OneImage
{
    const Gpu& gpu;
    VkImage image{};
    VkImageView view{};
    VkDeviceMemory memory{};
    OneImage(const Gpu& g, VkFormat format, VkImageUsageFlags usage, VkImageAspectFlags aspect) : gpu(g)
    {
        VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ci.imageType = VK_IMAGE_TYPE_2D;
        ci.format = format;
        ci.extent = {64u, 64u, 1u};
        ci.mipLevels = 1u;
        ci.arrayLayers = 1u;
        ci.samples = VK_SAMPLE_COUNT_1_BIT;
        ci.usage = usage;
        vkCreateImage(gpu.device, &ci, nullptr, &image);
        VkMemoryRequirements req;
        vkGetImageMemoryRequirements(gpu.device, image, &req);
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(gpu.physical, &mp);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = req.size;
        for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
            if (req.memoryTypeBits & (1u << i)) { ai.memoryTypeIndex = i; break; }
        vkAllocateMemory(gpu.device, &ai, nullptr, &memory);
        vkBindImageMemory(gpu.device, image, memory, 0u);
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = image;
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = format;
        vi.subresourceRange = {aspect, 0u, 1u, 0u, 1u};
        vkCreateImageView(gpu.device, &vi, nullptr, &view);
    }
    ~OneImage()
    {
        vkDestroyImageView(gpu.device, view, nullptr);
        vkDestroyImage(gpu.device, image, nullptr);
        vkFreeMemory(gpu.device, memory, nullptr);
    }
};

// Records (and never submits) a primary whose rendering has the attachments `has`, executing one empty secondary told
// `told` and `samples`: what the layer says is said as vkCmdExecuteCommands is recorded. The images stay UNDEFINED,
// since nothing runs; their layouts in the rendering are the attachment ones, as the other cases have them.
void RunAttachments(const Attachments& has, const Attachments& told, VkSampleCountFlagBits samples, VkRenderingFlags extra = 0u)
{
    Gpu gpu;
    const VkCommandPool pool = Pool(gpu, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
    std::optional<OneImage> color, depth, stencil;
    if (has.color) color.emplace(gpu, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, VK_IMAGE_ASPECT_COLOR_BIT);
    if (has.depth) depth.emplace(gpu, has.depth, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
    if (has.stencil) stencil.emplace(gpu, has.stencil, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_STENCIL_BIT);
    // the secondary: told the attachments of `told`, begun inside a rendering, nothing recorded in it
    VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    ai.commandPool = pool;
    ai.level = VK_COMMAND_BUFFER_LEVEL_SECONDARY;
    ai.commandBufferCount = 1u;
    VkCommandBuffer s{};
    vkAllocateCommandBuffers(gpu.device, &ai, &s);
    const VkFormat rgba = VK_FORMAT_R8G8B8A8_UNORM;
    VkCommandBufferInheritanceRenderingInfo ri{VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_RENDERING_INFO};
    ri.colorAttachmentCount = told.color ? 1u : 0u;
    ri.pColorAttachmentFormats = told.color ? &rgba : nullptr;
    ri.depthAttachmentFormat = told.depth;
    ri.stencilAttachmentFormat = told.stencil;
    ri.rasterizationSamples = samples;
    VkCommandBufferInheritanceInfo ii{VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO};
    ii.pNext = &ri;
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT | VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    bi.pInheritanceInfo = &ii;
    vkBeginCommandBuffer(s, &bi);
    vkEndCommandBuffer(s);
    // the primary
    const VkCommandBuffer cb = Allocate(gpu, pool);
    Begin(cb, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
    VkRenderingAttachmentInfo c{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO}, d{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO},
        st{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    if (color) { c.imageView = color->view; c.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; }
    if (depth) { d.imageView = depth->view; d.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; }
    if (stencil) { st.imageView = stencil->view; st.imageLayout = VK_IMAGE_LAYOUT_STENCIL_ATTACHMENT_OPTIMAL; }
    for (VkRenderingAttachmentInfo* a : {&c, &d, &st}) { a->loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; a->storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE; }
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.flags = VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT | extra;
    rendering.renderArea = {{0, 0}, {64u, 64u}};
    rendering.layerCount = 1u;
    rendering.colorAttachmentCount = color ? 1u : 0u;
    rendering.pColorAttachments = color ? &c : nullptr;
    rendering.pDepthAttachment = depth ? &d : nullptr;
    rendering.pStencilAttachment = stencil ? &st : nullptr;
    const size_t mark = g_ids.size();
    vkCmdBeginRendering(cb, &rendering);
    vkCmdExecuteCommands(cb, 1u, &s);
    vkCmdEndRendering(cb);
    vkEndCommandBuffer(cb);
    Said(mark);
    vkDestroyCommandPool(gpu.device, pool, nullptr);
}

// Records, runs and reports one way of running a secondary inside rendering.
void RunOne(const Inherit& in, VkRenderingFlags flags, bool withDepth, int executions = 1)
{
    Gpu gpu;
    Target readback(gpu);
    Target2D t(gpu, VK_FORMAT_R8G8B8A8_UNORM);
    const VkCommandPool pool = Pool(gpu, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
    const float green[4]{0.f, 1.f, 0.f, 1.f};
    const VkCommandBuffer s = Secondary(gpu, pool, in, {{0, 0}, {64u, 64u}}, green);
    const size_t mark = g_ids.size();
    const VkCommandBuffer p = Primary(gpu, pool, t, flags, withDepth, std::vector<VkCommandBuffer>(size_t(executions), s), readback);
    Submit(gpu, p);
    vkQueueWaitIdle(gpu.queue);
    Said(mark);
    const uint32_t px = readback.Word();
    if (in.usage & VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT)
        std::printf("    pixel (0, 0): rgba(%u, %u, %u, %u)\n", px & 255u, (px >> 8) & 255u, (px >> 16) & 255u, px >> 24);
    else
        std::printf("    (no clear recorded in it: outside RENDER_PASS_CONTINUE it has no rendering)\n");
    vkDestroyCommandPool(gpu.device, pool, nullptr);
}
} // namespace

int main()
{
    {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pApplicationInfo = &app;
        VkInstance instance{};
        vkCreateInstance(&ici, nullptr, &instance);
        uint32_t n = 1u;
        VkPhysicalDevice physical{};
        vkEnumeratePhysicalDevices(instance, &n, &physical);
        VkPhysicalDeviceFeatures f{};
        vkGetPhysicalDeviceFeatures(physical, &f);
        std::printf("inheritedQueries: %s; pipelineStatisticsQuery: %s\n", f.inheritedQueries ? "yes" : "no",
                    f.pipelineStatisticsQuery ? "yes" : "no");
        vkDestroyInstance(instance, nullptr);
    }
    const VkRenderingFlags SECONDARY = VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT;
    Case("a secondary that clears the whole picture green, run inside the primary's rendering:", [&] { RunOne(Inherit{}, SECONDARY, false); });
    Case("the same, the primary's rendering begun without CONTENTS_SECONDARY_COMMAND_BUFFERS:", [&] { RunOne(Inherit{}, 0u, false); });
    Case("the secondary told two colour attachments, the rendering has one:", [&] {
        Inherit in; in.colors = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_UNORM}; RunOne(in, SECONDARY, false); });
    Case("the secondary told B8G8R8A8_UNORM, the attachment is R8G8B8A8_UNORM:", [&] {
        Inherit in; in.colors = {VK_FORMAT_B8G8R8A8_UNORM}; RunOne(in, SECONDARY, false); });
    Case("the secondary told no depth, the rendering has a D32_SFLOAT depth attachment:", [&] { RunOne(Inherit{}, SECONDARY, true); });
    Case("the secondary told 4 samples, the attachment has 1:", [&] {
        Inherit in; in.samples = VK_SAMPLE_COUNT_4_BIT; RunOne(in, SECONDARY, false); });
    Case("the secondary told view mask 1, the rendering has 0:", [&] { Inherit in; in.viewMask = 1u; RunOne(in, SECONDARY, false); });
    Case("the secondary begun without RENDER_PASS_CONTINUE, run inside the rendering:", [&] {
        Inherit in; in.usage = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT; RunOne(in, SECONDARY, false); });
    Case("one secondary, without SIMULTANEOUS_USE, executed twice in one primary:", [&] {
        Inherit in; in.usage = VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT; RunOne(in, SECONDARY, false, 2); });
    Case("the same, begun with SIMULTANEOUS_USE:", [&] {
        Inherit in; in.usage = VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT | VK_COMMAND_BUFFER_USAGE_SIMULTANEOUS_USE_BIT;
        RunOne(in, SECONDARY, false, 2); });

    for (const bool own : {false, true})
        Case(own ? "a secondary that sets the pipeline, viewport and scissor itself, then draws:"
                 : "pipeline, viewport and scissor set in the primary; the secondary only draws:", [own] {
            Gpu gpu;
            Target readback(gpu);
            Target2D t(gpu, VK_FORMAT_R8G8B8A8_UNORM);
            const VkCommandPool pool = Pool(gpu, 0u);
            WhitePipeline w(gpu);
            const size_t mark = g_ids.size();                         // the secondary's recording is checked as it is made
            const VkCommandBuffer s = DrawingSecondary(gpu, pool, w, own);
            const VkCommandBuffer p = Primary(gpu, pool, t, VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT, false, {s}, readback,
                                              VK_NULL_HANDLE, own ? nullptr : &w);
            Submit(gpu, p);
            vkQueueWaitIdle(gpu.queue);
            Said(mark);
            const uint32_t px = readback.Word();
            std::printf("    pixel (0, 0): rgba(%u, %u, %u, %u)\n", px & 255u, (px >> 8) & 255u, (px >> 16) & 255u, px >> 24);
            vkDestroyCommandPool(gpu.device, pool, nullptr);
        });

    Case("a primary command buffer executed as if it were a secondary:", [] {
        Gpu gpu;
        const VkCommandPool pool = Pool(gpu, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
        const VkCommandBuffer inner = Allocate(gpu, pool);
        Begin(inner, 0u);
        vkEndCommandBuffer(inner);
        const VkCommandBuffer outer = Allocate(gpu, pool);
        Begin(outer, 0u);
        const size_t mark = g_ids.size();
        vkCmdExecuteCommands(outer, 1u, &inner);
        Said(mark);
        vkEndCommandBuffer(outer);
        vkDestroyCommandPool(gpu.device, pool, nullptr);
    });

    Case("two threads, a secondary each: columns 0-1 red, 2-63 blue; one primary runs both:", [] {
        Gpu gpu;
        Target readback(gpu);
        Target2D t(gpu, VK_FORMAT_R8G8B8A8_UNORM);
        const VkCommandPool primaryPool = Pool(gpu, 0u);
        const VkCommandPool pools[2]{Pool(gpu, 0u), Pool(gpu, 0u)};
        VkCommandBuffer halves[2]{};
        const float red[4]{1.f, 0.f, 0.f, 1.f}, blue[4]{0.f, 0.f, 1.f, 1.f};
        const size_t mark = g_ids.size();
        std::thread left([&] { halves[0] = Secondary(gpu, pools[0], Inherit{}, {{0, 0}, {2u, 64u}}, red); });
        std::thread right([&] { halves[1] = Secondary(gpu, pools[1], Inherit{}, {{2, 0}, {62u, 64u}}, blue); });
        left.join();
        right.join();
        const VkCommandBuffer p = Primary(gpu, primaryPool, t, VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT, false,
                                          {halves[0], halves[1]}, readback);
        Submit(gpu, p);
        vkQueueWaitIdle(gpu.queue);
        Said(mark);
        for (uint32_t x = 0; x < 4u; ++x)
        {
            const uint32_t px = readback.words[x];
            std::printf("    pixel (%u, 0): rgba(%u, %u, %u, %u)\n", x, px & 255u, (px >> 8) & 255u, (px >> 16) & 255u, px >> 24);
        }
        for (VkCommandPool q : {primaryPool, pools[0], pools[1]}) vkDestroyCommandPool(gpu.device, q, nullptr);
    });

    Case("a secondary run inside an occlusion query, begun without occlusionQueryEnable:", [] {
        Gpu gpu;
        Target readback(gpu);
        Target2D t(gpu, VK_FORMAT_R8G8B8A8_UNORM);
        const VkCommandPool pool = Pool(gpu, 0u);
        VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        qi.queryType = VK_QUERY_TYPE_OCCLUSION;
        qi.queryCount = 1u;
        VkQueryPool query{};
        vkCreateQueryPool(gpu.device, &qi, nullptr, &query);
        const float green[4]{0.f, 1.f, 0.f, 1.f};
        const VkCommandBuffer s = Secondary(gpu, pool, Inherit{}, {{0, 0}, {64u, 64u}}, green);
        const size_t mark = g_ids.size();
        const VkCommandBuffer p = Primary(gpu, pool, t, VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT, false, {s}, readback, query);
        Submit(gpu, p);
        vkQueueWaitIdle(gpu.queue);
        Said(mark);
        vkDestroyQueryPool(gpu.device, query, nullptr);
        vkDestroyCommandPool(gpu.device, pool, nullptr);
    });

    Case("a secondary begun with occlusionQueryEnable, on a device without inheritedQueries:", [] {
        Gpu gpu;
        Target readback(gpu);
        Target2D t(gpu, VK_FORMAT_R8G8B8A8_UNORM);
        const VkCommandPool pool = Pool(gpu, 0u);
        const float green[4]{0.f, 1.f, 0.f, 1.f};
        Inherit in;
        in.occlusion = true;
        const size_t mark = g_ids.size();
        Secondary(gpu, pool, in, {{0, 0}, {64u, 64u}}, green);
        Said(mark);
        vkDestroyCommandPool(gpu.device, pool, nullptr);
    });

    // Added 8 November: the stencil format, and the samples where the rendering has no colour attachment. Recorded only.
    Case("the secondary told no stencil, the rendering has an S8_UINT stencil attachment:", [] {
        RunAttachments({true, VK_FORMAT_UNDEFINED, VK_FORMAT_S8_UINT}, {true, VK_FORMAT_UNDEFINED, VK_FORMAT_UNDEFINED},
                       VK_SAMPLE_COUNT_1_BIT); });
    Case("a rendering with a D32_SFLOAT depth attachment only; the secondary told it, 1 sample:", [] {
        RunAttachments({false, VK_FORMAT_D32_SFLOAT, VK_FORMAT_UNDEFINED}, {false, VK_FORMAT_D32_SFLOAT, VK_FORMAT_UNDEFINED},
                       VK_SAMPLE_COUNT_1_BIT); });
    Case("the same, the secondary told 4 samples:", [] {
        RunAttachments({false, VK_FORMAT_D32_SFLOAT, VK_FORMAT_UNDEFINED}, {false, VK_FORMAT_D32_SFLOAT, VK_FORMAT_UNDEFINED},
                       VK_SAMPLE_COUNT_4_BIT); });
    Case("a rendering with an S8_UINT stencil attachment only; the secondary told it, 4 samples:", [] {
        RunAttachments({false, VK_FORMAT_UNDEFINED, VK_FORMAT_S8_UINT}, {false, VK_FORMAT_UNDEFINED, VK_FORMAT_S8_UINT},
                       VK_SAMPLE_COUNT_4_BIT); });
    Case("the rendering begun SUSPENDING as well; the secondary told flags 0, as every one here:", [] {
        RunAttachments({true, VK_FORMAT_UNDEFINED, VK_FORMAT_UNDEFINED}, {true, VK_FORMAT_UNDEFINED, VK_FORMAT_UNDEFINED},
                       VK_SAMPLE_COUNT_1_BIT, VK_RENDERING_SUSPENDING_BIT); });
    return 0;
}
