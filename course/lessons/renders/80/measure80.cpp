// Lesson 80's measurements, in plain Vulkan with the validation layer: the device's timer, the same dispatch timed
// again and again, results read before the work is done, results read in 32 bits, the stage a timestamp is written at,
// a query written without a reset, two dispatches with no barrier between them, and the first dispatch of a pipeline.
// Each case runs in a child process (childprobe.hpp, beside this file), which has the seconds it is given to finish.
#include <vulkan/vulkan.h>
#include "childprobe.hpp"
#include <shaderc/shaderc.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace
{
bool g_layer = true;                                             // the validation layer on; case 4 runs once without
std::vector<std::string> g_ids;                                  // the layer's errors in this process, in order
std::vector<std::pair<std::string, std::string>> g_words;        // each VUID once, with the specification's words
size_t g_from = 0u;                                              // where the errors of the write being checked begin

VKAPI_ATTR VkBool32 VKAPI_CALL OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
    {
        const std::string id = data->pMessageIdName ? data->pMessageIdName : "?";
        const std::string text = data->pMessage ? data->pMessage : "";
        // A hazard names the buffer it is on, by the name it was given: "for VkBuffer 0x...[totals]".
        std::string on;
        const size_t buffer = text.find("for VkBuffer ");
        const size_t open = buffer == std::string::npos ? buffer : text.find('[', buffer);
        const size_t close = open == std::string::npos ? open : text.find(']', open);
        if (close != std::string::npos && close > open + 1u) on = text.substr(open + 1u, close - open - 1u);
        const std::string key = on.empty() ? id : id + ", on " + on;
        bool before = false;
        for (size_t k = g_from; k < g_ids.size(); ++k) before = before || g_ids[k] == key;
        g_ids.push_back(key);
        if (!before)                                             // each kind once, as it first comes; Said counts them
        {
            std::printf("    the layer: %s\n", key.c_str());
            std::fflush(stdout);
        }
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

// What a device is made with: Vulkan 1.0's robustBufferAccess, Vulkan 1.3's robustImageAccess, and
// VK_EXT_robustness2's three features, its structure and extension chained when any of them is asked for.
struct Want
{
    bool rba{}, rba2{}, ria{}, ria2{}, nullDescriptor{};
};

struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};

    explicit Gpu(Want want)
    {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        const char* layer = "VK_LAYER_KHRONOS_validation";
        const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pApplicationInfo = &app;
        ici.enabledLayerCount = g_layer ? 1u : 0u;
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
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueCount = 1u;
        qi.pQueuePriorities = &priority;
        VkPhysicalDeviceRobustness2FeaturesEXT r2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT};
        r2.robustBufferAccess2 = want.rba2 ? VK_TRUE : VK_FALSE;
        r2.robustImageAccess2 = want.ria2 ? VK_TRUE : VK_FALSE;
        r2.nullDescriptor = want.nullDescriptor ? VK_TRUE : VK_FALSE;
        const bool ext2 = want.rba2 || want.ria2 || want.nullDescriptor;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        v13.robustImageAccess = want.ria ? VK_TRUE : VK_FALSE;
        v13.synchronization2 = VK_TRUE;   // vkCmdWriteTimestamp2
        v13.pNext = ext2 ? &r2 : nullptr;
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        f2.features.robustBufferAccess = want.rba ? VK_TRUE : VK_FALSE;
        f2.pNext = &v13;
        const char* robustness2 = VK_EXT_ROBUSTNESS_2_EXTENSION_NAME;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        di.pNext = &f2;
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        di.enabledExtensionCount = ext2 ? 1u : 0u;
        di.ppEnabledExtensionNames = &robustness2;
        if (vkCreateDevice(physical, &di, nullptr, &device) != VK_SUCCESS) std::exit(1);
        vkGetDeviceQueue(device, 0u, 0u, &queue);
    }
    ~Gpu()
    {
        vkDeviceWaitIdle(device);
        vkDestroyDevice(device, nullptr);
        reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"))(
            instance, messenger, nullptr);
        vkDestroyInstance(instance, nullptr);
    }
    Gpu(const Gpu&) = delete;
    Gpu& operator=(const Gpu&) = delete;
};

using childprobe::Case;


uint32_t TypeFor(const Gpu& gpu, uint32_t bits, VkMemoryPropertyFlags want)
{
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(gpu.physical, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
        if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
    return 0u;
}

std::vector<uint32_t> CompileWith(const char* glsl, const std::vector<const char*>& defines)
{
    shaderc_compiler_t c = shaderc_compiler_initialize();
    shaderc_compile_options_t o = shaderc_compile_options_initialize();
    shaderc_compile_options_set_target_env(o, shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_3);
    for (const char* d : defines) shaderc_compile_options_add_macro_definition(o, d, std::strlen(d), "1", 1u);
    shaderc_compilation_result_t r = shaderc_compile_into_spv(c, glsl, std::strlen(glsl), shaderc_compute_shader, "d.comp", "main", o);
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





struct Buf
{
    const Gpu* gpu{};
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    uint32_t* words{};
    Buf(const Gpu& g, VkDeviceSize bytes) : gpu(&g)
    {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = bytes;
        bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        vkCreateBuffer(g.device, &bi, nullptr, &buffer);
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(g.device, buffer, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = TypeFor(g, r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        vkAllocateMemory(g.device, &ai, nullptr, &memory);
        vkBindBufferMemory(g.device, buffer, memory, 0u);
        void* p = nullptr;
        vkMapMemory(g.device, memory, 0u, VK_WHOLE_SIZE, 0u, &p);
        words = static_cast<uint32_t*>(p);
    }
    ~Buf()
    {
        vkDestroyBuffer(gpu->device, buffer, nullptr);
        vkFreeMemory(gpu->device, memory, nullptr);
    }
    Buf(const Buf&) = delete;
    Buf& operator=(const Buf&) = delete;
};

// A compute pipeline over one set of descriptors, recorded and run once; pre records commands before the dispatch.
struct Kernel
{
    const Gpu& gpu;
    VkDescriptorSetLayout setLayout{};
    VkPipelineLayout layout{};
    VkDescriptorPool dpool{};
    VkDescriptorSet set{};
    VkShaderModule module{};
    VkPipeline pipeline{};
    VkCommandPool pool{};

    Kernel(const Gpu& g, const std::vector<VkDescriptorType>& types, const char* glsl) : gpu(g)
    {
        std::vector<VkDescriptorSetLayoutBinding> bind;
        std::vector<VkDescriptorPoolSize> sizes;
        for (uint32_t k = 0; k < types.size(); ++k)
        {
            bind.push_back({k, types[k], 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr});
            sizes.push_back({types[k], 1u});
        }
        VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        li.bindingCount = uint32_t(bind.size());
        li.pBindings = bind.data();
        vkCreateDescriptorSetLayout(g.device, &li, nullptr, &setLayout);
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pli.setLayoutCount = 1u;
        pli.pSetLayouts = &setLayout;
        vkCreatePipelineLayout(g.device, &pli, nullptr, &layout);
        VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        dpi.maxSets = 1u;
        dpi.poolSizeCount = uint32_t(sizes.size());
        dpi.pPoolSizes = sizes.data();
        vkCreateDescriptorPool(g.device, &dpi, nullptr, &dpool);
        VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        dai.descriptorPool = dpool;
        dai.descriptorSetCount = 1u;
        dai.pSetLayouts = &setLayout;
        vkAllocateDescriptorSets(g.device, &dai, &set);
        const std::vector<uint32_t> words = CompileWith(glsl, {});
        VkShaderModuleCreateInfo mci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        mci.codeSize = words.size() * 4u;
        mci.pCode = words.data();
        vkCreateShaderModule(g.device, &mci, nullptr, &module);
        VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, module, "main", nullptr};
        cpi.layout = layout;
        vkCreateComputePipelines(g.device, VK_NULL_HANDLE, 1u, &cpi, nullptr, &pipeline);
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        vkCreateCommandPool(g.device, &pci, nullptr, &pool);
    }
    void Buffer(uint32_t binding, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize range)
    {
        VkDescriptorBufferInfo info{buffer, offset, range};
        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.dstSet = set;
        w.dstBinding = binding;
        w.descriptorCount = 1u;
        w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        w.pBufferInfo = &info;
        vkUpdateDescriptorSets(gpu.device, 1u, &w, 0u, nullptr);
    }
    template <typename Pre>
    void Run(Pre pre)
    {
        VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cai.commandPool = pool;
        cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cai.commandBufferCount = 1u;
        VkCommandBuffer cb{};
        vkAllocateCommandBuffers(gpu.device, &cai, &cb);
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(cb, &begin);
        pre(cb);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0u, 1u, &set, 0u, nullptr);
        vkCmdDispatch(cb, 1u, 1u, 1u);
        VkMemoryBarrier host{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT};
        vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0u, 1u, &host, 0u, nullptr, 0u, nullptr);
        vkEndCommandBuffer(cb);
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1u;
        si.pCommandBuffers = &cb;
        vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(gpu.queue);
    }
    ~Kernel()
    {
        vkDestroyCommandPool(gpu.device, pool, nullptr);
        vkDestroyPipeline(gpu.device, pipeline, nullptr);
        vkDestroyShaderModule(gpu.device, module, nullptr);
        vkDestroyDescriptorPool(gpu.device, dpool, nullptr);
        vkDestroyPipelineLayout(gpu.device, layout, nullptr);
        vkDestroyDescriptorSetLayout(gpu.device, setLayout, nullptr);
    }
};


// A kernel of one storage buffer of floats: each invocation runs iter steps of a*0.999+0.001 on its own float.
std::string Glsl(uint32_t iter)
{
    return "#version 450\nlayout(local_size_x = 64) in;\nlayout(set = 0, binding = 0) buffer Data { float v[]; } data;\n"
           "void main()\n{\n    const uint i = gl_GlobalInvocationID.x;\n    float a = data.v[i];\n"
           "    for (int k = 0; k < " + std::to_string(iter) + "; ++k) a = a * 0.999 + 0.001;\n    data.v[i] = a;\n}\n";
}

const uint32_t kGroups = 4096u;   // 262144 invocations

struct Timing
{
    Gpu gpu{Want{}};
    Buf data{gpu, kGroups * 64u * 4u};
    VkQueryPool pool{};
    VkCommandPool commands{};
    float period{};
    Timing(uint32_t queries)
    {
        VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        qi.queryType = VK_QUERY_TYPE_TIMESTAMP;
        qi.queryCount = queries;
        vkCreateQueryPool(gpu.device, &qi, nullptr, &pool);
        VkCommandPoolCreateInfo ci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        ci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        vkCreateCommandPool(gpu.device, &ci, nullptr, &commands);
        VkPhysicalDeviceProperties p;
        vkGetPhysicalDeviceProperties(gpu.physical, &p);
        period = p.limits.timestampPeriod;
    }
    ~Timing()
    {
        vkDeviceWaitIdle(gpu.device);
        vkDestroyCommandPool(gpu.device, commands, nullptr);
        vkDestroyQueryPool(gpu.device, pool, nullptr);
    }
    // Records with rec and submits; waits when wait is set.
    template <typename Rec>
    void Submit(Rec rec, bool wait = true)
    {
        VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cai.commandPool = commands;
        cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cai.commandBufferCount = 1u;
        VkCommandBuffer cb{};
        vkAllocateCommandBuffers(gpu.device, &cai, &cb);
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(cb, &begin);
        rec(cb);
        vkEndCommandBuffer(cb);
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1u;
        si.pCommandBuffers = &cb;
        vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
        if (wait) vkQueueWaitIdle(gpu.queue);
    }
    std::vector<uint64_t> Read(uint32_t first, uint32_t count)
    {
        std::vector<uint64_t> v(count);
        vkGetQueryPoolResults(gpu.device, pool, first, count, count * 8u, v.data(), 8u, VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
        return v;
    }
};

struct Pipe
{
    Kernel k;
    Pipe(Timing& t, uint32_t iter) : k(t.gpu, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER}, Glsl(iter).c_str())
    {
        k.Buffer(0u, t.data.buffer, 0u, VK_WHOLE_SIZE);
    }
    void Dispatch(VkCommandBuffer cb, uint32_t groups = kGroups)
    {
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, k.pipeline);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, k.layout, 0u, 1u, &k.set, 0u, nullptr);
        vkCmdDispatch(cb, groups, 1u, 1u);
    }
};

std::string Ms(double ns)
{
    char b[32];
    std::snprintf(b, sizeof(b), "%.2f", ns / 1.0e6);
    return b;
}

void Device()
{
    Gpu gpu(Want{});
    VkPhysicalDeviceProperties p;
    vkGetPhysicalDeviceProperties(gpu.physical, &p);
    uint32_t n = 0u;
    vkGetPhysicalDeviceQueueFamilyProperties(gpu.physical, &n, nullptr);
    std::vector<VkQueueFamilyProperties> f(n);
    vkGetPhysicalDeviceQueueFamilyProperties(gpu.physical, &n, f.data());
    std::printf("    timestampPeriod %g ns a tick; timestampComputeAndGraphics %u\n", p.limits.timestampPeriod,
                p.limits.timestampComputeAndGraphics);
    for (uint32_t i = 0; i < n; ++i) std::printf("    queue family %u: timestampValidBits %u\n", i, f[i].timestampValidBits);
}

void Repeats()
{
    const size_t mark = g_ids.size();
    {
        Timing t(2u);
        Pipe pipe(t, 1000u);
        std::string line = "   ";
        for (int r = 0; r < 10; ++r)
        {
            t.Submit([&](VkCommandBuffer cb) {
                vkCmdResetQueryPool(cb, t.pool, 0u, 2u);
                vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, t.pool, 0u);
                pipe.Dispatch(cb);
                vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, t.pool, 1u);
            });
            const std::vector<uint64_t> v = t.Read(0u, 2u);
            line += " " + Ms(double(v[1] - v[0]) * t.period);
            if (r == 0) std::printf("    the first stamp: %llu ticks\n", (unsigned long long)v[0]);
            if (r == 4 || r == 9)
            {
                std::printf("    ms, runs %d to %d:%s\n", r - 3, r + 1, line.c_str());
                line = "   ";
            }
        }
    }
    Said(mark);
}

void Sizes()
{
    const size_t mark = g_ids.size();
    {
        Timing t(2u);
        for (const uint32_t iter : {250u, 500u, 1000u, 2000u})
        {
            Pipe pipe(t, iter);
            double best = 1e30;
            for (int r = 0; r < 5; ++r)
            {
                t.Submit([&](VkCommandBuffer cb) {
                    vkCmdResetQueryPool(cb, t.pool, 0u, 2u);
                    vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, t.pool, 0u);
                    pipe.Dispatch(cb);
                    vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, t.pool, 1u);
                });
                const std::vector<uint64_t> v = t.Read(0u, 2u);
                best = std::min(best, double(v[1] - v[0]) * t.period);
            }
            std::printf("    %4u steps an invocation: %s ms, the fastest of 5\n", iter, Ms(best).c_str());
        }
    }
    Said(mark);
}

void NotReady(bool layer)
{
    g_layer = layer;
    const size_t mark = g_ids.size();
    {
        Timing t(2u);
        Pipe pipe(t, 5000u);
        const auto start = std::chrono::steady_clock::now();
        t.Submit([&](VkCommandBuffer cb) {
            vkCmdResetQueryPool(cb, t.pool, 0u, 2u);
            vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, t.pool, 0u);
            pipe.Dispatch(cb);
            vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, t.pool, 1u);
        }, false);
        std::printf("    vkQueueSubmit returned after %.0f ms\n",
                    std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
        uint64_t v[2] = {7u, 7u};
        const auto asked = std::chrono::steady_clock::now();
        const VkResult r = vkGetQueryPoolResults(t.gpu.device, t.pool, 0u, 2u, sizeof(v), v, 8u, VK_QUERY_RESULT_64_BIT);
        std::printf("    at once, no wait: %s after %.0f ms; the values left as they were: %s\n", Name(r),
                    std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - asked).count(),
                    v[1] == 7u ? "yes" : "no");
        uint64_t a[4] = {7u, 7u, 7u, 7u};
        const VkResult ra = vkGetQueryPoolResults(t.gpu.device, t.pool, 0u, 2u, sizeof(a), a, 16u,
                                                  VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
        std::printf("    with availability: %s; available: begin %llu, end %llu\n", Name(ra), (unsigned long long)a[1],
                    (unsigned long long)a[3]);
        vkQueueWaitIdle(t.gpu.queue);
        const VkResult rb = vkGetQueryPoolResults(t.gpu.device, t.pool, 0u, 2u, sizeof(a), a, 16u,
                                                  VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
        std::printf("    after the queue is idle: %s; available: begin %llu, end %llu; %s ms\n", Name(rb), (unsigned long long)a[1],
                    (unsigned long long)a[3], Ms(double(a[2] - a[0]) * t.period).c_str());
    }
    if (layer) Said(mark);
}

void Bits32()
{
    const size_t mark = g_ids.size();
    {
        Timing t(2u);
        Pipe pipe(t, 1000u);
        // The low 32 bits of a counter of 1 ns a tick wrap every 4.29 s, and this region of about 0.2 s crosses that
        // top in about one run in twenty: it is run again until one does (at most 600 times), so that the 32-bit read
        // shows what a wrap does, and the number of runs is printed.
        std::vector<uint64_t> v;
        uint32_t w[2] = {};
        VkResult r = VK_SUCCESS;
        unsigned runs = 0u;
        do
        {
            ++runs;
            t.Submit([&](VkCommandBuffer cb) {
                vkCmdResetQueryPool(cb, t.pool, 0u, 2u);
                vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, t.pool, 0u);
                pipe.Dispatch(cb);
                vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, t.pool, 1u);
            });
            v = t.Read(0u, 2u);
            r = vkGetQueryPoolResults(t.gpu.device, t.pool, 0u, 2u, sizeof(w), w, 4u, VK_QUERY_RESULT_WAIT_BIT);
        } while (uint32_t(v[1]) >= uint32_t(v[0]) && runs < 600u);
        std::printf("    runs until the low 32 bits crossed their top inside the region: %u%s\n", runs,
                    uint32_t(v[1]) < uint32_t(v[0]) ? "" : " (they never did)");
        std::printf("    64 bits: %llu, %llu\n", (unsigned long long)v[0], (unsigned long long)v[1]);
        std::printf("    32 bits (%s): %u, %u\n", Name(r), w[0], w[1]);
        std::printf("    the low 32 bits of the 64: %u, %u\n", uint32_t(v[0]), uint32_t(v[1]));
    }
    Said(mark);
}

void Stages()
{
    const size_t mark = g_ids.size();
    {
        Timing t(4u);
        Pipe heavy(t, 4000u), light(t, 10u);
        t.Submit([&](VkCommandBuffer cb) {
            vkCmdResetQueryPool(cb, t.pool, 0u, 4u);
            vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, t.pool, 0u);
            heavy.Dispatch(cb);
            vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, t.pool, 1u);
            vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, t.pool, 2u);
            light.Dispatch(cb, 1u);
            vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, t.pool, 3u);
        });
        const std::vector<uint64_t> v = t.Read(0u, 4u);
        std::printf("    after the heavy dispatch, written at TOP_OF_PIPE: %s ms from the first stamp\n",
                    Ms(double(v[1] - v[0]) * t.period).c_str());
        std::printf("    after the heavy dispatch, at ALL_COMMANDS: %s ms\n", Ms(double(v[2] - v[0]) * t.period).c_str());
        std::printf("    after a light dispatch, at BOTTOM_OF_PIPE: %s ms\n", Ms(double(v[3] - v[0]) * t.period).c_str());
    }
    Said(mark);
}

void NoReset()
{
    const size_t mark = g_ids.size();
    {
        Timing t(2u);
        Pipe pipe(t, 10u);
        t.Submit([&](VkCommandBuffer cb) {
            vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, t.pool, 0u);
            pipe.Dispatch(cb, 1u);
            vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, t.pool, 1u);
        });
        uint64_t v[2] = {};
        const VkResult r = vkGetQueryPoolResults(t.gpu.device, t.pool, 0u, 2u, sizeof(v), v, 8u, VK_QUERY_RESULT_64_BIT);
        std::printf("    read without waiting: %s\n", Name(r));
    }
    Said(mark);
}

void NeverWritten()
{
    const size_t mark = g_ids.size();
    {
        Timing t(4u);
        Pipe pipe(t, 10u);
        t.Submit([&](VkCommandBuffer cb) {
            vkCmdResetQueryPool(cb, t.pool, 0u, 4u);
            vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, t.pool, 0u);
            pipe.Dispatch(cb, 1u);
            vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, t.pool, 1u);
        });
        uint64_t a[8] = {7u, 7u, 7u, 7u, 7u, 7u, 7u, 7u};
        const VkResult r = vkGetQueryPoolResults(t.gpu.device, t.pool, 0u, 4u, sizeof(a), a, 16u,
                                                 VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);
        std::printf("    queries 0 to 3, 2 and 3 reset and never written: %s\n", Name(r));
        std::printf("    available: %llu %llu %llu %llu; values of 2 and 3: %llu %llu\n", (unsigned long long)a[1],
                    (unsigned long long)a[3], (unsigned long long)a[5], (unsigned long long)a[7], (unsigned long long)a[4],
                    (unsigned long long)a[6]);
    }
    Said(mark);
}

void Overlap()
{
    const size_t mark = g_ids.size();
    {
        Timing t(4u);
        Pipe a(t, 2000u), b(t, 2000u);
        t.Submit([&](VkCommandBuffer cb) {
            vkCmdResetQueryPool(cb, t.pool, 0u, 4u);
            vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, t.pool, 0u);
            a.Dispatch(cb, kGroups / 2u);
            vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, t.pool, 1u);
            vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, t.pool, 2u);
            b.Dispatch(cb, kGroups / 2u);
            vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, t.pool, 3u);
        });
        const std::vector<uint64_t> v = t.Read(0u, 4u);
        auto at = [&](int k) { return Ms(double(v[k] - v[0]) * t.period); };
        std::printf("    the first: %s to %s ms; the second: %s to %s ms\n", at(0).c_str(), at(1).c_str(), at(2).c_str(),
                    at(3).c_str());
    }
    Said(mark);
}
// Three regions: one group, then 65,535 groups, then one group again, each between a TOP_OF_PIPE and a BOTTOM_OF_PIPE
// stamp, in one command buffer, with a pipeline never dispatched before; then the same three regions in a second
// submission. What it shows is why Test80Timestamps.cpp's test of a region dispatches its pipeline once, untimed,
// before its regions.
void FirstDispatch()
{
    const size_t mark = g_ids.size();
    {
        Timing t(6u);
        Buf big{t.gpu, VkDeviceSize(65535u) * 64u * 4u};
        Kernel k(t.gpu, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER}, Glsl(1u).c_str());
        k.Buffer(0u, big.buffer, 0u, VK_WHOLE_SIZE);
        auto region = [&](VkCommandBuffer cb, uint32_t q, uint32_t groups) {
            vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, t.pool, q);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, k.pipeline);
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, k.layout, 0u, 1u, &k.set, 0u, nullptr);
            vkCmdDispatch(cb, groups, 1u, 1u);
            vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, t.pool, q + 1u);
        };
        for (const char* which : {"the first submission", "the second"})
        {
            t.Submit([&](VkCommandBuffer cb) {
                vkCmdResetQueryPool(cb, t.pool, 0u, 6u);
                region(cb, 0u, 1u);
                region(cb, 2u, 65535u);
                region(cb, 4u, 1u);
            });
            const std::vector<uint64_t> v = t.Read(0u, 6u);
            std::printf("    %s: 1 group %s ms; 65535 groups %s ms; 1 group again %s ms\n", which,
                        Ms(double(v[1] - v[0]) * t.period).c_str(), Ms(double(v[3] - v[2]) * t.period).c_str(),
                        Ms(double(v[5] - v[4]) * t.period).c_str());
        }
    }
    Said(mark);
}
} // namespace

int main()
{
    Case("1. the device's timer:", [] { Device(); });
    std::printf("one dispatch, 262144 invocations, timed from TOP_OF_PIPE to BOTTOM_OF_PIPE:\n");
    Case("2. the same dispatch, ten times:", [] { Repeats(); }, 120u);
    Case("3. more work an invocation:", [] { Sizes(); }, 120u);
    Case("4. results read before the work is done:", [] { NotReady(true); }, 120u);
    Case("4b. the same without the validation layer:", [] { NotReady(false); }, 120u);
    Case("5. results read in 32 bits:", [] { Bits32(); }, 300u);
    Case("6. the stage a timestamp is written at:", [] { Stages(); }, 120u);
    Case("7. timestamps written without a reset:", [] { NoReset(); }, 60u);
    Case("8. queries reset and never written:", [] { NeverWritten(); }, 60u);
    Case("9. two dispatches, no barrier between them:", [] { Overlap(); }, 120u);
    Case("10. the first dispatch of a pipeline, timed in a region of one group:", [] { FirstDispatch(); }, 120u);
    return 0;
}
