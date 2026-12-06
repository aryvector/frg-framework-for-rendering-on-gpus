// Lesson 59's measurements, in plain Vulkan: the course GPU's queue families; what the validation layer says of each
// step of a command buffer's life that the specification forbids, and what happens to the ones it allows; timeline
// semaphores waited on before they are signalled, raised from the host, and run out of time; a binary semaphore waited
// on with nothing to signal it. Each case runs in a child process of its own, in a new device, so that a crash or a hang
// is reported as one and the next case starts clean.
#include <vulkan/vulkan.h>

#include <sys/wait.h>
#include <unistd.h>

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
bool g_stop = false;                                             // "stop": answer VK_TRUE, as the tests' messenger does
std::vector<std::string> g_ids;                                  // the layer's errors in this process, in order
std::vector<std::pair<std::string, std::string>> g_words;        // each VUID once, with the specification's words

VKAPI_ATTR VkBool32 VKAPI_CALL OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
    {
        const std::string id = data->pMessageIdName ? data->pMessageIdName : "?";
        g_ids.push_back(id);
        std::printf("    the layer: %s\n", id.c_str());
        std::fflush(stdout);
        const std::string text = data->pMessage ? data->pMessage : "";
        const size_t at = text.find("The Vulkan spec states: ");
        bool seen = false;
        for (const auto& w : g_words) seen = seen || w.first == id;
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
    return g_stop ? VK_TRUE : VK_FALSE;   // VK_TRUE: the layer stops the call it reports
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
        case VK_ERROR_VALIDATION_FAILED_EXT: return "VK_ERROR_VALIDATION_FAILED_EXT";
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

    explicit Gpu(uint32_t queueCount = 1u)
    {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        const char* layer = "VK_LAYER_KHRONOS_validation";
        const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pApplicationInfo = &app;
        ici.enabledLayerCount = 1u;
        ici.ppEnabledLayerNames = &layer;
        ici.enabledExtensionCount = 1u;
        ici.ppEnabledExtensionNames = &ext;
        if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) std::exit(1);
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        mi.pfnUserCallback = OnMessage;
        reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"))(
            instance, &mi, nullptr, &messenger);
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
} // namespace

int main(int argc, char** argv)
{
    g_stop = argc > 1 && std::string(argv[1]) == "stop";
    {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pApplicationInfo = &app;
        VkInstance instance{};
        vkCreateInstance(&ici, nullptr, &instance);
        uint32_t n = 0u;
        vkEnumeratePhysicalDevices(instance, &n, nullptr);
        std::vector<VkPhysicalDevice> devices(n);
        vkEnumeratePhysicalDevices(instance, &n, devices.data());
        VkPhysicalDeviceVulkan12Properties p12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_PROPERTIES};
        VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
        p2.pNext = &p12;
        vkGetPhysicalDeviceProperties2(devices[0], &p2);
        uint32_t qn = 0u;
        vkGetPhysicalDeviceQueueFamilyProperties(devices[0], &qn, nullptr);
        std::vector<VkQueueFamilyProperties> qf(qn);
        vkGetPhysicalDeviceQueueFamilyProperties(devices[0], &qn, qf.data());
        std::printf("%s: %u queue famil%s\n", p2.properties.deviceName, qn, qn == 1u ? "y" : "ies");
        for (uint32_t i = 0; i < qn; ++i)
        {
            std::string flags;
            const std::pair<VkQueueFlags, const char*> names[]{{VK_QUEUE_GRAPHICS_BIT, "GRAPHICS"}, {VK_QUEUE_COMPUTE_BIT, "COMPUTE"},
                                                                {VK_QUEUE_TRANSFER_BIT, "TRANSFER"}, {VK_QUEUE_SPARSE_BINDING_BIT, "SPARSE_BINDING"},
                                                                {VK_QUEUE_PROTECTED_BIT, "PROTECTED"}};
            for (const auto& [bit, name] : names)
                if (qf[i].queueFlags & bit) flags += (flags.empty() ? "" : " | ") + std::string(name);
            std::printf("  family %u: %s; %u queue%s\n", i, flags.c_str(), qf[i].queueCount, qf[i].queueCount == 1u ? "" : "s");
        }
        std::printf("maxTimelineSemaphoreValueDifference: %llu\n", static_cast<unsigned long long>(p12.maxTimelineSemaphoreValueDifference));
        vkDestroyInstance(instance, nullptr);
    }

    Case("a device that asks for 2 queues of family 0:", [] {
        Gpu gpu(2u);
        Said(0u);
        std::printf("    vkCreateDevice: %s\n", Name(gpu.created));
    });

    Case("vkBeginCommandBuffer on a buffer that is recording:", [] {
        Gpu gpu;
        const VkCommandPool pool = Pool(gpu, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
        const VkCommandBuffer cb = Allocate(gpu, pool);
        Begin(cb, 0u);
        const size_t mark = g_ids.size();
        const VkResult r = Begin(cb, 0u);
        Said(mark);
        std::printf("    vkBeginCommandBuffer: %s\n", Name(r));
        vkEndCommandBuffer(cb);
        vkDestroyCommandPool(gpu.device, pool, nullptr);
    });

    Case("vkQueueSubmit2 of a buffer that is still recording:", [] {
        Gpu gpu;
        Target t(gpu);
        const VkCommandPool pool = Pool(gpu, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
        const VkCommandBuffer cb = Allocate(gpu, pool);
        Begin(cb, 0u);
        vkCmdFillBuffer(cb, t.buffer, 0u, VK_WHOLE_SIZE, 7u);
        const size_t mark = g_ids.size();
        const VkResult r = Submit(gpu, cb);
        Said(mark);
        std::printf("    vkQueueSubmit2: %s\n", Name(r));
        vkQueueWaitIdle(gpu.queue);
        std::printf("    the fill's word afterwards: %u (7 if it ran)\n", t.Word());
        vkEndCommandBuffer(cb);
        vkDestroyCommandPool(gpu.device, pool, nullptr);
    });

    // A buffer kept pending for certain: its submission waits for timeline value 1, which the host signals only at the end.
    // One operation a case, each on a buffer of its own, so that none starts from what another did.
    for (int op = 0; op < 3; ++op)
    {
        const char* titles[3]{"vkBeginCommandBuffer on a pending buffer (held by a timeline wait not yet raised):",
                              "vkResetCommandBuffer on a pending buffer:",
                              "vkQueueSubmit2 of a pending buffer, again:"};
        Case(titles[op], [op] {
            Gpu gpu;
            Target t(gpu);
            const VkCommandPool pool = Pool(gpu, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
            const VkCommandBuffer cb = Fill(gpu, pool, t, 9u, 0u);
            const VkSemaphore timeline = Timeline(gpu, 0u);
            Submit(gpu, cb, timeline, 1u);
            const size_t mark = g_ids.size();
            const VkResult r = op == 0 ? Begin(cb, 0u) : op == 1 ? vkResetCommandBuffer(cb, 0u) : Submit(gpu, cb);
            Said(mark);
            std::printf("    result: %s\n", Name(r));
            if (op == 0 && r == VK_SUCCESS) vkEndCommandBuffer(cb);
            HostSignal(gpu, timeline, 1u);
            vkQueueWaitIdle(gpu.queue);
            vkDestroySemaphore(gpu.device, timeline, nullptr);
            vkDestroyCommandPool(gpu.device, pool, nullptr);
        });
    }

    Case("a buffer begun with ONE_TIME_SUBMIT, submitted again after it completed:", [] {
        Gpu gpu;
        Target t(gpu);
        const VkCommandPool pool = Pool(gpu, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
        const VkCommandBuffer cb = Fill(gpu, pool, t, 11u, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
        Submit(gpu, cb);
        vkQueueWaitIdle(gpu.queue);
        std::printf("    first run wrote %u\n", t.Word());
        t.words[0] = 0u;
        const size_t mark = g_ids.size();
        const VkResult r = Submit(gpu, cb);
        Said(mark);
        std::printf("    vkQueueSubmit2: %s\n", Name(r));
        vkQueueWaitIdle(gpu.queue);
        std::printf("    the word afterwards: %u (11 if it ran again)\n", t.Word());
        vkDestroyCommandPool(gpu.device, pool, nullptr);
    });

    Case("a buffer begun without ONE_TIME_SUBMIT, submitted again after it completed:", [] {
        Gpu gpu;
        Target t(gpu);
        const VkCommandPool pool = Pool(gpu, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
        const VkCommandBuffer cb = Fill(gpu, pool, t, 13u, 0u);
        Submit(gpu, cb);
        vkQueueWaitIdle(gpu.queue);
        std::printf("    first run wrote %u\n", t.Word());
        t.words[0] = 0u;
        const size_t mark = g_ids.size();
        const VkResult r = Submit(gpu, cb);
        Said(mark);
        std::printf("    vkQueueSubmit2: %s\n", Name(r));
        vkQueueWaitIdle(gpu.queue);
        std::printf("    the word afterwards: %u (13 if it ran again)\n", t.Word());
        vkDestroyCommandPool(gpu.device, pool, nullptr);
    });

    Case("an executable buffer begun again, its pool with and without RESET_COMMAND_BUFFER:", [] {
        Gpu gpu;
        Target t(gpu);
        for (const bool resettable : {true, false})
        {
            const VkCommandPool pool = Pool(gpu, resettable ? VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT : 0u);
            const VkCommandBuffer cb = Fill(gpu, pool, t, 15u, 0u);
            std::printf("  %s:\n", resettable ? "with it" : "without it");
            const size_t mark = g_ids.size();
            const VkResult r = Begin(cb, 0u);
            Said(mark);
            std::printf("    result: %s\n", Name(r));
            if (r == VK_SUCCESS) vkEndCommandBuffer(cb);
            vkDestroyCommandPool(gpu.device, pool, nullptr);
        }
    });

    Case("vkResetCommandBuffer on a buffer from a pool without RESET_COMMAND_BUFFER:", [] {
        Gpu gpu;
        Target t(gpu);
        const VkCommandPool pool = Pool(gpu, 0u);
        const VkCommandBuffer cb = Fill(gpu, pool, t, 17u, 0u);
        const size_t mark = g_ids.size();
        const VkResult r = vkResetCommandBuffer(cb, 0u);
        Said(mark);
        std::printf("    vkResetCommandBuffer: %s\n", Name(r));
        vkDestroyCommandPool(gpu.device, pool, nullptr);
    });

    Case("a timeline waited on by the GPU before anything signals it:", [] {
        Gpu gpu;
        Target t(gpu);
        const VkCommandPool pool = Pool(gpu, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
        const VkCommandBuffer cb = Fill(gpu, pool, t, 19u, 0u);
        const VkSemaphore timeline = Timeline(gpu, 0u);
        const size_t mark = g_ids.size();
        Submit(gpu, cb, timeline, 10u, timeline, 11u);   // waits for 10, signals 11 when done
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        std::printf("    200 ms after the submit: the word is %u, the timeline %llu\n", t.Word(),
                    static_cast<unsigned long long>(Value(gpu, timeline)));
        HostSignal(gpu, timeline, 10u);
        VkSemaphoreWaitInfo wi{VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO};
        const uint64_t eleven = 11u;
        wi.semaphoreCount = 1u;
        wi.pSemaphores = &timeline;
        wi.pValues = &eleven;
        const VkResult r = vkWaitSemaphores(gpu.device, &wi, 5'000'000'000ull);
        std::printf("    the host signals 10; waiting for 11: %s; the word is %u, the timeline %llu\n", Name(r), t.Word(),
                    static_cast<unsigned long long>(Value(gpu, timeline)));
        Said(mark);
        vkDestroySemaphore(gpu.device, timeline, nullptr);
        vkDestroyCommandPool(gpu.device, pool, nullptr);
    });

    for (const uint64_t v : {5u, 7u})
        Case(v == 5u ? "a timeline at 7, signalled from the host with 5:" : "a timeline at 7, signalled from the host with 7:", [v] {
            Gpu gpu;
            const VkSemaphore timeline = Timeline(gpu, 7u);
            const size_t mark = g_ids.size();
            VkSemaphoreSignalInfo si{VK_STRUCTURE_TYPE_SEMAPHORE_SIGNAL_INFO};
            si.semaphore = timeline;
            si.value = v;
            const VkResult r = vkSignalSemaphore(gpu.device, &si);
            Said(mark);
            std::printf("    vkSignalSemaphore: %s\n", Name(r));
            std::printf("    the timeline afterwards: %llu\n", static_cast<unsigned long long>(Value(gpu, timeline)));
            vkDestroySemaphore(gpu.device, timeline, nullptr);
        });

    Case("a host wait of 1 ms for value 4, on a timeline at 3:", [] {
        Gpu gpu;
        const VkSemaphore timeline = Timeline(gpu, 3u);
        VkSemaphoreWaitInfo wi{VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO};
        const uint64_t four = 4u;
        wi.semaphoreCount = 1u;
        wi.pSemaphores = &timeline;
        wi.pValues = &four;
        const auto start = std::chrono::steady_clock::now();
        const VkResult r = vkWaitSemaphores(gpu.device, &wi, 1'000'000u);
        const auto took = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        std::printf("    vkWaitSemaphores: %s, after %s 1 ms\n", Name(r), took >= 1.0 ? "at least" : "less than");
        Said(0u);
        vkDestroySemaphore(gpu.device, timeline, nullptr);
    });

    Case("a binary semaphore waited on, with no signal submitted for it (5 s allowed):", [] {
        Gpu gpu;
        Target t(gpu);
        const VkCommandPool pool = Pool(gpu, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
        const VkCommandBuffer cb = Fill(gpu, pool, t, 21u, 0u);
        VkSemaphoreCreateInfo ci{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        VkSemaphore binary{};
        vkCreateSemaphore(gpu.device, &ci, nullptr, &binary);
        const VkFence fence = MakeFence(gpu, false);
        const size_t mark = g_ids.size();
        const VkResult r = Submit(gpu, cb, binary, 0u, VK_NULL_HANDLE, 0u, fence);
        Said(mark);
        std::printf("    vkQueueSubmit2: %s\n", Name(r));
        std::fflush(stdout);
        const VkResult w = vkWaitForFences(gpu.device, 1u, &fence, VK_TRUE, 1'000'000'000ull);
        std::printf("    its fence, waited on for 1 s: %s; the word is %u\n", Name(w), t.Word());
        std::fflush(stdout);
    }, 5u);

    Case("vkQueueSubmit2 with a fence that is already signalled:", [] {
        Gpu gpu;
        const VkFence fence = MakeFence(gpu, true);
        const size_t mark = g_ids.size();
        const VkResult r = Submit(gpu, VK_NULL_HANDLE, VK_NULL_HANDLE, 0u, VK_NULL_HANDLE, 0u, fence);
        Said(mark);
        std::printf("    vkQueueSubmit2: %s\n", Name(r));
        vkQueueWaitIdle(gpu.queue);
        vkDestroyFence(gpu.device, fence, nullptr);
    });
    return 0;
}
