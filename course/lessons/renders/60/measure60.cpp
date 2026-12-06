// Lesson 60's measurements, in plain Vulkan: two threads recording from one command pool and from a pool each, with the
// validation layer's thread checks on; a pool reset while a buffer from it is pending; how long recording takes on one
// thread and on two; and a thousand buffers reset one by one against their pool reset once. Each case runs in a child
// process of its own, in a new device, so that a crash or a hang is reported as one and the next case starts clean.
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
bool g_quiet = false;                                            // repeat.sh's runs: count the errors, print nothing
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
        if (g_quiet) return VK_FALSE;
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
        // Layer 1.4.357 reports any one message at most 10 times by default (its duplicate_message_limit); Step 1
        // counts every report of the race, so this program turns that limit off.
        const VkBool32 off = VK_FALSE;
        const VkLayerSettingEXT noLimit{"VK_LAYER_KHRONOS_validation", "enable_message_limit",
                                        VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &off};
        const VkLayerSettingsCreateInfoEXT settings{VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT, nullptr, 1u, &noLimit};
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pNext = validation ? &settings : nullptr;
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

// Records `fills` fills of t into cb, begun with no flags.
void Record(VkCommandBuffer cb, const Target& t, uint32_t fills)
{
    Begin(cb, 0u);
    for (uint32_t i = 0; i < fills; ++i) vkCmdFillBuffer(cb, t.buffer, 0u, 64u, i);
    vkEndCommandBuffer(cb);
}

double Milliseconds(std::chrono::steady_clock::time_point since)
{
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - since).count();
}
} // namespace

// Two threads, each resetting and recording a buffer of one pool 200 times, at once, with the layer on.
void OnePoolRace()
{
    Gpu gpu;
    Target t(gpu);
    const VkCommandPool pool = Pool(gpu, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
    const VkCommandBuffer a = Allocate(gpu, pool), b = Allocate(gpu, pool);
    std::thread first([&] { for (int k = 0; k < 200; ++k) { vkResetCommandBuffer(a, 0u); Record(a, t, 200u); } });
    std::thread second([&] { for (int k = 0; k < 200; ++k) { vkResetCommandBuffer(b, 0u); Record(b, t, 200u); } });
    first.join();
    second.join();
    vkDestroyCommandPool(gpu.device, pool, nullptr);
}

// repeat.sh: the one-pool race five more times, each in a child process of its own with a new device. Each child sends
// its count of the layer's errors through a pipe, and whether every one was the thread error. The counts themselves
// change from run to run, which is the point, so what is printed is what stays the same: whether every run reported
// the error, and only it, and whether the count changed between runs. (How much it changes depends on how busy the
// machine is.)
int Repeat()
{
    std::printf("two threads recording at once from one pool, five more times, each in a new process:\n");
    std::vector<size_t> counts;
    bool everyRun = true, onlyThat = true;
    for (int run = 0; run < 5; ++run)
    {
        int fd[2];
        if (pipe(fd) != 0) return 1;
        std::fflush(stdout);
        const pid_t child = fork();
        if (child == 0)
        {
            close(fd[0]);
            alarm(60u);
            g_quiet = true;
            OnePoolRace();
            size_t n = g_ids.size();
            bool same = true;
            for (const std::string& id : g_ids) same = same && id == "UNASSIGNED-Threading-MultipleThreads-Write";
            const char flag = same ? 1 : 0;
            if (write(fd[1], &n, sizeof n) != ssize_t(sizeof n) || write(fd[1], &flag, 1) != 1) _exit(1);
            _exit(0);
        }
        close(fd[1]);
        size_t n = 0u;
        char flag = 0;
        const bool got = read(fd[0], &n, sizeof n) == ssize_t(sizeof n) && read(fd[0], &flag, 1) == 1;
        close(fd[0]);
        int status = 0;
        waitpid(child, &status, 0);
        if (!got || !WIFEXITED(status) || WEXITSTATUS(status) != 0) { std::printf("    run %d did not finish\n", run + 1); return 1; }
        counts.push_back(n);
        everyRun = everyRun && n > 0u;
        onlyThat = onlyThat && flag == 1;
    }
    bool allSame = true;
    for (size_t c : counts) allSame = allSame && c == counts[0];
    std::printf("    the layer reported the error in %s of the five runs%s\n", everyRun ? "every one" : "not every one",
                onlyThat ? ", and no other" : ", and others too");
    std::printf("    its count: %s\n", allSame ? "the same in all five runs" : "not the same in all five runs");
    return 0;
}

int main(int argc, char** argv)
{
    if (argc > 1 && std::string(argv[1]) == "repeat") return Repeat();
    std::printf("hardware threads: %u\n", std::thread::hardware_concurrency());

    Case("two threads recording at once into buffers of one pool:", [] {
        const size_t mark = g_ids.size();
        OnePoolRace();
        Said(mark);
    }, 60u);

    Case("two threads recording at once, each into a buffer of its own pool:", [] {
        Gpu gpu;
        Target t(gpu);
        const VkCommandPool p1 = Pool(gpu, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
        const VkCommandPool p2 = Pool(gpu, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
        const VkCommandBuffer a = Allocate(gpu, p1), b = Allocate(gpu, p2);
        const size_t mark = g_ids.size();
        std::thread first([&] { for (int k = 0; k < 200; ++k) { vkResetCommandBuffer(a, 0u); Record(a, t, 200u); } });
        std::thread second([&] { for (int k = 0; k < 200; ++k) { vkResetCommandBuffer(b, 0u); Record(b, t, 200u); } });
        first.join();
        second.join();
        Said(mark);
        vkDestroyCommandPool(gpu.device, p1, nullptr);
        vkDestroyCommandPool(gpu.device, p2, nullptr);
    }, 60u);

    Case("vkResetCommandPool while a buffer from it is pending (held by a timeline wait):", [] {
        Gpu gpu;
        Target t(gpu);
        const VkCommandPool pool = Pool(gpu, 0u);
        const VkCommandBuffer cb = Fill(gpu, pool, t, 5u, 0u);
        const VkSemaphore timeline = Timeline(gpu, 0u);
        Submit(gpu, cb, timeline, 1u);
        const size_t mark = g_ids.size();
        const VkResult r = vkResetCommandPool(gpu.device, pool, 0u);
        Said(mark);
        std::printf("    vkResetCommandPool: %s\n", Name(r));
        HostSignal(gpu, timeline, 1u);
        vkQueueWaitIdle(gpu.queue);
        vkDestroySemaphore(gpu.device, timeline, nullptr);
        vkDestroyCommandPool(gpu.device, pool, nullptr);
    });

    Case("a buffer begun again after vkResetCommandPool, its pool without RESET_COMMAND_BUFFER:", [] {
        Gpu gpu;
        Target t(gpu);
        const VkCommandPool pool = Pool(gpu, 0u);
        const VkCommandBuffer cb = Fill(gpu, pool, t, 5u, 0u);
        vkResetCommandPool(gpu.device, pool, 0u);
        const size_t mark = g_ids.size();
        const VkResult r = Begin(cb, 0u);
        Said(mark);
        std::printf("    vkBeginCommandBuffer: %s\n", Name(r));
        vkEndCommandBuffer(cb);
        vkDestroyCommandPool(gpu.device, pool, nullptr);
    });

    // Timing: without the validation layer, which would add its own checks to every command recorded.
    Case("4 buffers of 400000 fills recorded, no layer (ms, the median of five runs):", [] {
        Gpu gpu(1u, false);
        Target t(gpu);
        for (const uint32_t threads : {1u, 2u, 4u})
        {
            std::vector<VkCommandPool> pools;
            std::vector<VkCommandBuffer> buffers;
            for (uint32_t i = 0; i < 4u; ++i)
            {
                pools.push_back(Pool(gpu, VK_COMMAND_POOL_CREATE_TRANSIENT_BIT));
                buffers.push_back(Allocate(gpu, pools.back()));
            }
            std::vector<double> runs;
            for (int run = 0; run < 5; ++run)
            {
                for (VkCommandPool p : pools) vkResetCommandPool(gpu.device, p, 0u);
                const auto start = std::chrono::steady_clock::now();
                std::vector<std::thread> workers;
                for (uint32_t w = 0; w < threads; ++w)
                    workers.emplace_back([&, w] { for (uint32_t i = w; i < 4u; i += threads) Record(buffers[i], t, 400000u); });
                for (auto& w : workers) w.join();
                runs.push_back(Milliseconds(start));
            }
            std::sort(runs.begin(), runs.end());
            std::printf("    %u thread%s, a pool for each buffer: %.0f\n", threads, threads == 1u ? "" : "s", runs[2]);
            for (VkCommandPool p : pools) vkDestroyCommandPool(gpu.device, p, nullptr);
        }
    }, 120u);

    Case("1000 buffers of 1000 fills reset, no layer (ms, the median of five runs):", [] {
        Gpu gpu(1u, false);
        Target t(gpu);
        const VkCommandPool pool = Pool(gpu, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT);
        std::vector<VkCommandBuffer> buffers(1000u);
        VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        ai.commandPool = pool;
        ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        ai.commandBufferCount = 1000u;
        vkAllocateCommandBuffers(gpu.device, &ai, buffers.data());
        std::vector<double> each, whole;
        for (int run = 0; run < 5; ++run)
        {
            for (VkCommandBuffer cb : buffers) Record(cb, t, 1000u);
            auto start = std::chrono::steady_clock::now();
            for (VkCommandBuffer cb : buffers) vkResetCommandBuffer(cb, 0u);
            each.push_back(Milliseconds(start));
            for (VkCommandBuffer cb : buffers) Record(cb, t, 1000u);
            start = std::chrono::steady_clock::now();
            vkResetCommandPool(gpu.device, pool, 0u);
            whole.push_back(Milliseconds(start));
        }
        std::sort(each.begin(), each.end());
        std::sort(whole.begin(), whole.end());
        std::printf("    one by one: %.2f; the pool once: %.2f\n", each[2], whole[2]);
        vkDestroyCommandPool(gpu.device, pool, nullptr);
    }, 120u);
    return 0;
}
