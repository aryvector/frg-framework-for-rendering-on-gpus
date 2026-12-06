// Lesson 99, Step 3: measure99.cpp with its messenger listening to warnings and information too, and to messages of the
// general and performance types as well as the validation type, not only to validation errors: anything that is not an
// error is printed as "[severity ...]". Built as make.sh builds measure99.cpp; its output, with the loader's own
// "Loader Message" lines taken out as make.sh takes them out, is all.out (22 November 2026, and again 23 November,
// validation layer 1.4.357 on lavapipe): the same lines as make.out. all.unfiltered.out: a run with them left in.
// Lesson 99's measurements, in plain Vulkan with the validation layer: one compute shader with eight bool specialization
// constants, each written out as the shader sees it; the specialization data as four-byte VkBool32s at their own
// offsets, numbered from 0; numbered from 1; and packed as C++ bools, one byte each.
// STOP=1 bash make.sh > stop.out: the messenger returns VK_TRUE, as the tests' does, and each case prints what
// vkCreateComputePipelines returned; without a pipeline nothing is dispatched.
#include <vulkan/vulkan.h>
#include <shaderc/shaderc.h>

#include <sys/wait.h>
#include <unistd.h>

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
std::vector<std::string> g_ids;                                  // the layer's errors in this process, in order
std::vector<std::pair<std::string, std::string>> g_words;        // each VUID once, with the specification's words

VKAPI_ATTR VkBool32 VKAPI_CALL OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) { std::printf("    [severity %x] %s: %.300s\n", unsigned(severity), data->pMessageIdName ? data->pMessageIdName : "?", data->pMessage ? data->pMessage : ""); return VK_FALSE; }
    {
        const std::string id = data->pMessageIdName ? data->pMessageIdName : "?";
        const std::string text = data->pMessage ? data->pMessage : "";
        bool before = false;
        for (const std::string& k : g_ids) before = before || k == id;
        g_ids.push_back(id);
        if (!before)                                             // each kind once, as it first comes; Said counts them
        {
            std::printf("    the layer: %s\n", id.c_str());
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
    return std::getenv("STOP") ? VK_TRUE : VK_FALSE;   // VK_TRUE asks the layer to stop the call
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
        case VK_ERROR_VALIDATION_FAILED_EXT: return "VK_ERROR_VALIDATION_FAILED";
        default: return "another VkResult";
    }
}

// A device with synchronization2 (the barrier is vkCmdPipelineBarrier2).
struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};

    Gpu()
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
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        mi.pfnUserCallback = OnMessage;
        reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"))(
            instance, &mi, nullptr, &messenger);
        uint32_t n = 1u;
        vkEnumeratePhysicalDevices(instance, &n, &physical);
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueCount = 1u;
        qi.pQueuePriorities = &priority;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, nullptr};
        v13.synchronization2 = VK_TRUE;
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &v13};
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f2};
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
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


uint32_t TypeFor(const Gpu& gpu, uint32_t bits, VkMemoryPropertyFlags want)
{
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(gpu.physical, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
        if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
    return 0u;
}

std::vector<uint32_t> Compile(const char* glsl, shaderc_shader_kind kind)
{
    shaderc_compiler_t c = shaderc_compiler_initialize();
    shaderc_compile_options_t o = shaderc_compile_options_initialize();
    shaderc_compile_options_set_target_env(o, shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_3);
    shaderc_compilation_result_t r = shaderc_compile_into_spv(c, glsl, std::strlen(glsl), kind, "s.glsl", "main", o);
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

VkShaderModule Module(VkDevice d, const std::vector<uint32_t>& w)
{
    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = w.size() * 4u;
    ci.pCode = w.data();
    VkShaderModule m{};
    vkCreateShaderModule(d, &ci, nullptr, &m);
    return m;
}

struct Buf
{
    const Gpu& gpu;
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    void* data{};
    Buf(const Gpu& g, VkDeviceSize bytes, VkBufferUsageFlags usage) : gpu(g)
    {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = bytes;
        bi.usage = usage;
        vkCreateBuffer(g.device, &bi, nullptr, &buffer);
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(g.device, buffer, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = TypeFor(g, r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        vkAllocateMemory(g.device, &ai, nullptr, &memory);
        vkBindBufferMemory(g.device, buffer, memory, 0u);
        vkMapMemory(g.device, memory, 0u, VK_WHOLE_SIZE, 0u, &data);
    }
    ~Buf()
    {
        vkDeviceWaitIdle(gpu.device);
        vkDestroyBuffer(gpu.device, buffer, nullptr);
        vkFreeMemory(gpu.device, memory, nullptr);
    }
    Buf(const Buf&) = delete;
    Buf& operator=(const Buf&) = delete;
};

void Barrier(VkCommandBuffer cb, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage,
             VkAccessFlags2 dstAccess)
{
    VkMemoryBarrier2 b{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    b.srcStageMask = srcStage;
    b.srcAccessMask = srcAccess;
    b.dstStageMask = dstStage;
    b.dstAccessMask = dstAccess;
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.memoryBarrierCount = 1u;
    d.pMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cb, &d);
}

// A set layout with one storage buffer binding for each buffer given, all for the one stage, and its pool and set, written with the buffers.
struct Set
{
    const Gpu& gpu;
    VkDescriptorSetLayout layout{};
    VkDescriptorPool pool{};
    VkDescriptorSet set{};
    Set(const Gpu& g, VkShaderStageFlags stage, const std::vector<VkBuffer>& buffers) : gpu(g)
    {
        std::vector<VkDescriptorSetLayoutBinding> b;
        for (uint32_t k = 0; k < buffers.size(); ++k) b.push_back({k, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, stage, nullptr});
        VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        li.bindingCount = uint32_t(b.size());
        li.pBindings = b.data();
        vkCreateDescriptorSetLayout(g.device, &li, nullptr, &layout);
        VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, uint32_t(b.size())};
        VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        dpi.maxSets = 1u;
        dpi.poolSizeCount = 1u;
        dpi.pPoolSizes = &size;
        vkCreateDescriptorPool(g.device, &dpi, nullptr, &pool);
        VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        dai.descriptorPool = pool;
        dai.descriptorSetCount = 1u;
        dai.pSetLayouts = &layout;
        vkAllocateDescriptorSets(g.device, &dai, &set);
        std::vector<VkDescriptorBufferInfo> bi(buffers.size());
        std::vector<VkWriteDescriptorSet> wr(buffers.size());
        for (uint32_t k = 0; k < buffers.size(); ++k)
        {
            bi[k] = {buffers[k], 0u, VK_WHOLE_SIZE};
            wr[k] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
            wr[k].dstSet = set;
            wr[k].dstBinding = k;
            wr[k].descriptorCount = 1u;
            wr[k].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            wr[k].pBufferInfo = &bi[k];
        }
        vkUpdateDescriptorSets(g.device, uint32_t(wr.size()), wr.data(), 0u, nullptr);
    }
    ~Set()
    {
        vkDestroyDescriptorPool(gpu.device, pool, nullptr);
        vkDestroyDescriptorSetLayout(gpu.device, layout, nullptr);
    }
    Set(const Set&) = delete;
    Set& operator=(const Set&) = delete;
};

const char* kSeen = R"(#version 450
layout(local_size_x = 1) in;
layout(constant_id = 0) const bool k0 = false;
layout(constant_id = 1) const bool k1 = false;
layout(constant_id = 2) const bool k2 = false;
layout(constant_id = 3) const bool k3 = false;
layout(constant_id = 4) const bool k4 = false;
layout(constant_id = 5) const bool k5 = false;
layout(constant_id = 6) const bool k6 = false;
layout(constant_id = 7) const bool k7 = false;
layout(set = 0, binding = 0) writeonly buffer Seen { uint seen[8]; };
void main()
{
    seen[0] = k0 ? 1u : 0u; seen[1] = k1 ? 1u : 0u; seen[2] = k2 ? 1u : 0u; seen[3] = k3 ? 1u : 0u;
    seen[4] = k4 ? 1u : 0u; seen[5] = k5 ? 1u : 0u; seen[6] = k6 ? 1u : 0u; seen[7] = k7 ? 1u : 0u;
}
)";
const char* kNames[8] = {"normal map", "tangents", "alpha test", "alpha blend", "shadows", "soft shadows", "fog", "height fog"};

// The shader run once with this specialization; what it saw, constant by constant.
void Run(const VkSpecializationInfo& spec)
{
    const size_t mark = g_ids.size();
    {
        Gpu gpu;
        Buf out(gpu, 32u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        std::memset(out.data, 0xFF, 32u);
        Set set(gpu, VK_SHADER_STAGE_COMPUTE_BIT, {out.buffer});
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pli.setLayoutCount = 1u;
        pli.pSetLayouts = &set.layout;
        VkPipelineLayout layout{};
        vkCreatePipelineLayout(gpu.device, &pli, nullptr, &layout);
        const VkShaderModule m = Module(gpu.device, Compile(kSeen, shaderc_compute_shader));
        VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, m, "main", &spec};
        cpi.layout = layout;
        VkPipeline pipeline{};
        std::printf("    making the pipeline\n");
        std::fflush(stdout);
        const VkResult made = vkCreateComputePipelines(gpu.device, VK_NULL_HANDLE, 1u, &cpi, nullptr, &pipeline);
        if (std::getenv("STOP"))
            std::printf("    vkCreateComputePipelines: %s, pipeline %s\n", Name(made), pipeline ? "made" : "VK_NULL_HANDLE");
        if (!pipeline) { vkDestroyShaderModule(gpu.device, m, nullptr); vkDestroyPipelineLayout(gpu.device, layout, nullptr); Said(mark); return; }
        vkDestroyShaderModule(gpu.device, m, nullptr);
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        VkCommandPool cpool{};
        vkCreateCommandPool(gpu.device, &pci, nullptr, &cpool);
        VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cai.commandPool = cpool;
        cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cai.commandBufferCount = 1u;
        VkCommandBuffer cb{};
        vkAllocateCommandBuffers(gpu.device, &cai, &cb);
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(cb, &begin);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0u, 1u, &set.set, 0u, nullptr);
        vkCmdDispatch(cb, 1u, 1u, 1u);
        Barrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
        vkEndCommandBuffer(cb);
        VkSubmitInfo sub{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        sub.commandBufferCount = 1u;
        sub.pCommandBuffers = &cb;
        vkQueueSubmit(gpu.queue, 1u, &sub, VK_NULL_HANDLE);
        vkQueueWaitIdle(gpu.queue);
        const auto* seen = static_cast<const uint32_t*>(out.data);
        std::string on;
        for (int k = 0; k < 8; ++k)
            if (seen[k] == 1u) on += std::string(on.empty() ? "" : ", ") + kNames[k];
        std::printf("    the shader saw on: %s\n", on.empty() ? "nothing" : on.c_str());
        vkDestroyCommandPool(gpu.device, cpool, nullptr);
        vkDestroyPipeline(gpu.device, pipeline, nullptr);
        vkDestroyPipelineLayout(gpu.device, layout, nullptr);
    }
    Said(mark);
}

// Asked for: tangents and fog, bits 1 and 6.
constexpr uint32_t kKey = (1u << 1) | (1u << 6);
} // namespace

int main()
{
    std::printf("eight bool specialization constants, ids 0 to 7; asked for: tangents and fog\n");
    Case("1. VkBool32 data, four bytes a constant, at offset 4 * i, ids 0 to 7:", [] {
        static VkBool32 data[8];
        static VkSpecializationMapEntry entries[8];
        for (uint32_t i = 0; i < 8u; ++i)
        {
            data[i] = (kKey >> i) & 1u;
            entries[i] = {i, 4u * i, 4u};
        }
        Run({8u, entries, sizeof data, data});
    }, 60u);
    Case("2. the same, the ids numbered from 1:", [] {
        static VkBool32 data[8];
        static VkSpecializationMapEntry entries[8];
        for (uint32_t i = 0; i < 8u; ++i)
        {
            data[i] = (kKey >> i) & 1u;
            entries[i] = {i + 1u, 4u * i, 4u};
        }
        Run({8u, entries, sizeof data, data});
    }, 60u);
    Case("3. C++ bool data, one byte a constant, offsets counted in bools, each entry 4 bytes:", [] {
        static bool data[8];
        static VkSpecializationMapEntry entries[8];
        for (uint32_t i = 0; i < 8u; ++i)
        {
            data[i] = ((kKey >> i) & 1u) != 0u;
            entries[i] = {i, i, uint32_t(sizeof(VkBool32))};
        }
        Run({8u, entries, sizeof data, data});
    }, 60u);
    Case("4. C++ bool data, each entry 1 byte:", [] {
        static bool data[8];
        static VkSpecializationMapEntry entries[8];
        for (uint32_t i = 0; i < 8u; ++i)
        {
            data[i] = ((kKey >> i) & 1u) != 0u;
            entries[i] = {i, i, 1u};
        }
        Run({8u, entries, sizeof data, data});
    }, 60u);
    return 0;
}
