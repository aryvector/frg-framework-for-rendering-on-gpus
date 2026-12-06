// Lesson 65's measurements, in plain Vulkan: two images bound to the same memory, as a render graph's aliasing binds
// them, used one after the other, at once, and in one pass, with the validation layer's synchronization checks on;
// and, last, those checks reporting a missing barrier, to show they were working.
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
        v12.pNext = &v13;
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
    explicit Target(const Gpu& g, VkDeviceSize size = 64u) : gpu(g)
    {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = size;
        bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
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
        std::memset(words, 0, size);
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


struct Aliased
{
    const Gpu& gpu;
    VkImage a{}, b{};
    VkDeviceMemory memory{};
    VkDeviceSize sizeA{}, sizeB{};
    explicit Aliased(const Gpu& g) : gpu(g)
    {
        VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ci.imageType = VK_IMAGE_TYPE_2D;
        ci.format = VK_FORMAT_R8G8B8A8_UNORM;
        ci.extent = {16u, 16u, 1u};
        ci.mipLevels = 1u;
        ci.arrayLayers = 1u;
        ci.samples = VK_SAMPLE_COUNT_1_BIT;
        ci.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        vkCreateImage(g.device, &ci, nullptr, &a);
        vkCreateImage(g.device, &ci, nullptr, &b);
        VkMemoryRequirements ra, rb;
        vkGetImageMemoryRequirements(g.device, a, &ra);
        vkGetImageMemoryRequirements(g.device, b, &rb);
        sizeA = ra.size;
        sizeB = rb.size;
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(g.physical, &mp);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = ra.size > rb.size ? ra.size : rb.size;
        for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
            if (ra.memoryTypeBits & rb.memoryTypeBits & (1u << i)) { ai.memoryTypeIndex = i; break; }
        vkAllocateMemory(g.device, &ai, nullptr, &memory);
        vkBindImageMemory(g.device, a, memory, 0u);                 // both at offset 0: the same bytes
        vkBindImageMemory(g.device, b, memory, 0u);
    }
    ~Aliased()
    {
        vkDestroyImage(gpu.device, a, nullptr);
        vkDestroyImage(gpu.device, b, nullptr);
        vkFreeMemory(gpu.device, memory, nullptr);
    }
};

void Barrier(VkCommandBuffer cb, VkImage image, VkImageLayout from, VkImageLayout to)
{
    VkImageMemoryBarrier2 m{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    m.srcStageMask = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT;
    m.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    m.dstStageMask = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT;
    m.dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT;
    m.oldLayout = from;
    m.newLayout = to;
    m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    m.image = image;
    m.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.imageMemoryBarrierCount = 1u;
    d.pImageMemoryBarriers = &m;
    vkCmdPipelineBarrier2(cb, &d);
}

void Clear(VkCommandBuffer cb, VkImage image, float r, float g, float b)
{
    VkClearColorValue c{};
    c.float32[0] = r; c.float32[1] = g; c.float32[2] = b; c.float32[3] = 1.0f;
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &c, 1u, &all);
}

// Pixel (0, row) of `image` (in TRANSFER_SRC_OPTIMAL) into word `word` of `out`.
void ReadPixel(VkCommandBuffer cb, VkImage image, const Target& out, uint32_t word, int32_t row = 0)
{
    VkBufferImageCopy copy{};
    copy.bufferOffset = word * 4u;
    copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    copy.imageOffset = {0, row, 0};
    copy.imageExtent = {1u, 1u, 1u};
    vkCmdCopyImageToBuffer(cb, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.buffer, 1u, &copy);
}

void Print(const char* what, uint32_t px)
{
    std::printf("    %-44s rgba(%u, %u, %u, %u)\n", what, px & 255u, (px >> 8) & 255u, (px >> 16) & 255u, px >> 24);
}
} // namespace

int main()
{
    Case("two 16 x 16 RGBA8 images, A and B, bound at offset 0 of one memory block:", [] {
        Gpu gpu;
        Aliased m(gpu);
        std::printf("    their sizes: %llu and %llu bytes\n", static_cast<unsigned long long>(m.sizeA), static_cast<unsigned long long>(m.sizeB));
        Said(0u);
    });

    Case("A's life, then B's: A cleared red and read, then B cleared blue and read:", [] {
        Gpu gpu;
        Aliased m(gpu);
        Target out(gpu);
        const VkCommandPool pool = Pool(gpu, 0u);
        const VkCommandBuffer cb = Allocate(gpu, pool);
        Begin(cb, 0u);
        Barrier(cb, m.a, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        Clear(cb, m.a, 1.f, 0.f, 0.f);
        Barrier(cb, m.a, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        ReadPixel(cb, m.a, out, 0u);                                   // A's last use
        Barrier(cb, m.b, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);   // B's first: its old contents do not matter
        Clear(cb, m.b, 0.f, 0.f, 1.f);
        Barrier(cb, m.b, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        ReadPixel(cb, m.b, out, 1u);
        ReadPixel(cb, m.a, out, 2u);                                   // A again, after B was written: not a use A is alive for
        vkEndCommandBuffer(cb);
        const size_t mark = g_ids.size();
        Submit(gpu, cb);
        vkQueueWaitIdle(gpu.queue);
        Said(mark);
        Print("A, read at the end of its life:", out.words[0]);
        Print("B, read at the end of its life:", out.words[1]);
        Print("A, read again after B was written:", out.words[2]);
        vkDestroyCommandPool(gpu.device, pool, nullptr);
    });

    Case("A and B alive at once: A cleared red, B cleared blue, then each read:", [] {
        Gpu gpu;
        Aliased m(gpu);
        Target out(gpu);
        const VkCommandPool pool = Pool(gpu, 0u);
        const VkCommandBuffer cb = Allocate(gpu, pool);
        Begin(cb, 0u);
        Barrier(cb, m.a, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        Barrier(cb, m.b, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        Clear(cb, m.a, 1.f, 0.f, 0.f);
        Clear(cb, m.b, 0.f, 0.f, 1.f);
        Barrier(cb, m.a, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        Barrier(cb, m.b, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        ReadPixel(cb, m.a, out, 0u);
        ReadPixel(cb, m.b, out, 1u);
        vkEndCommandBuffer(cb);
        const size_t mark = g_ids.size();
        Submit(gpu, cb);
        vkQueueWaitIdle(gpu.queue);
        Said(mark);
        Print("A, which was cleared red:", out.words[0]);
        Print("B, which was cleared blue:", out.words[1]);
        vkDestroyCommandPool(gpu.device, pool, nullptr);
    });

    Case("one pass that reads A and writes B, B being A moved down a row (A's row r: 16r + 15):", [] {
        Gpu gpu;
        Aliased m(gpu);
        Target out(gpu);
        Target rows(gpu, 16u * 16u * 4u);
        for (uint32_t r = 0; r < 16u; ++r)
            for (uint32_t x = 0; x < 16u; ++x)
                rows.words[r * 16u + x] = (16u * r + 15u) | (255u << 24);
        const VkCommandPool pool = Pool(gpu, 0u);
        const VkCommandBuffer cb = Allocate(gpu, pool);
        Begin(cb, 0u);
        Barrier(cb, m.a, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkBufferImageCopy upload{};
        upload.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        upload.imageExtent = {16u, 16u, 1u};
        vkCmdCopyBufferToImage(cb, rows.buffer, m.a, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &upload);
        Barrier(cb, m.a, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        Barrier(cb, m.b, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkImageCopy copy{};
        copy.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        copy.dstSubresource = copy.srcSubresource;
        copy.dstOffset = {0, 1, 0};                                   // A's rows 0 to 14 to B's rows 1 to 15
        copy.extent = {16u, 15u, 1u};
        const size_t mark = g_ids.size();
        vkCmdCopyImage(cb, m.a, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, m.b, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &copy);
        Barrier(cb, m.b, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        ReadPixel(cb, m.b, out, 0u, 1);
        ReadPixel(cb, m.b, out, 1u, 8);
        ReadPixel(cb, m.b, out, 2u, 15);
        vkEndCommandBuffer(cb);
        Submit(gpu, cb);
        vkQueueWaitIdle(gpu.queue);
        Said(mark);
        Print("B's row 1, which should be A's row 0, 15:", out.words[0]);
        Print("B's row 8, which should be A's row 7, 127:", out.words[1]);
        Print("B's row 15, which should be A's row 14, 239:", out.words[2]);
        vkDestroyCommandPool(gpu.device, pool, nullptr);
    });

    Case("the synchronization check at work: A cleared, then copied out, with no barrier:", [] {
        Gpu gpu;
        Aliased m(gpu);
        Target out(gpu);
        const VkCommandPool pool = Pool(gpu, 0u);
        const VkCommandBuffer cb = Allocate(gpu, pool);
        Begin(cb, 0u);
        Barrier(cb, m.a, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
        VkClearColorValue c{};
        const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        const size_t mark = g_ids.size();
        vkCmdClearColorImage(cb, m.a, VK_IMAGE_LAYOUT_GENERAL, &c, 1u, &all);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        copy.imageExtent = {1u, 1u, 1u};
        vkCmdCopyImageToBuffer(cb, m.a, VK_IMAGE_LAYOUT_GENERAL, out.buffer, 1u, &copy);   // no barrier after the clear
        vkEndCommandBuffer(cb);
        Submit(gpu, cb);
        vkQueueWaitIdle(gpu.queue);
        Said(mark);
        vkDestroyCommandPool(gpu.device, pool, nullptr);
    });
    return 0;
}
