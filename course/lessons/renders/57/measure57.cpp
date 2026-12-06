// Lesson 57's measurements, in plain Vulkan: one row of the halo blur, the right way and with each likely mistake, against
// the blur worked out on the CPU; what shared memory holds before it is written; and the course's GPU's subgroup size.
#include <shaderc/shaderc.h>
#include <vulkan/vulkan.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <atomic>
#include <cmath>
#include <thread>
#include <vector>

namespace
{
std::vector<std::string> g_messages;
std::vector<std::pair<std::string, std::string>> g_states;   // each VUID once, with the specification's words the layer quotes

VKAPI_ATTR VkBool32 VKAPI_CALL OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
    {
        const std::string id = data->pMessageIdName ? data->pMessageIdName : "?";
        g_messages.push_back(id);
        const std::string text = data->pMessage ? data->pMessage : "";
        const size_t at = text.find("The Vulkan spec states: ");
        bool seen = false;
        for (const auto& st : g_states) seen = seen || st.first == id;
        if (!seen && at != std::string::npos)
        {
            std::string words = text.substr(at + 24u);
            const size_t link = words.find(" (https://");
            if (link != std::string::npos) words.resize(link);
            g_states.emplace_back(id, words);
        }
    }
    return VK_FALSE;
}

std::vector<uint32_t> Compile(const char* glsl)
{
    shaderc_compiler_t c = shaderc_compiler_initialize();
    shaderc_compile_options_t o = shaderc_compile_options_initialize();
    shaderc_compile_options_set_target_env(o, shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_3);
    shaderc_compilation_result_t r = shaderc_compile_into_spv(c, glsl, std::strlen(glsl), shaderc_compute_shader, "m.comp", "main", o);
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

struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};
    uint32_t family{};
    VkPhysicalDeviceLimits limits{};

    explicit Gpu(bool validation, bool maintenance4 = true)
    {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        const char* layer = "VK_LAYER_KHRONOS_validation";
        const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pApplicationInfo = &app;
        if (validation)
        {
            ici.enabledLayerCount = 1u;
            ici.ppEnabledLayerNames = &layer;
            ici.enabledExtensionCount = 1u;
            ici.ppEnabledExtensionNames = &ext;
        }
        if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) std::exit(1);
        if (validation)
        {
            VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
            mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
            mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
            mi.pfnUserCallback = OnMessage;
            auto make = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
            make(instance, &mi, nullptr, &messenger);
        }
        uint32_t n = 1u;
        vkEnumeratePhysicalDevices(instance, &n, &physical);
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(physical, &props);
        limits = props.limits;
        uint32_t qn = 0u;
        vkGetPhysicalDeviceQueueFamilyProperties(physical, &qn, nullptr);
        std::vector<VkQueueFamilyProperties> qf(qn);
        vkGetPhysicalDeviceQueueFamilyProperties(physical, &qn, qf.data());
        for (uint32_t i = 0; i < qn; ++i)
            if (qf[i].queueFlags & VK_QUEUE_COMPUTE_BIT) { family = i; break; }
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueFamilyIndex = family;
        qi.queueCount = 1u;
        qi.pQueuePriorities = &priority;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        v13.maintenance4 = maintenance4 ? VK_TRUE : VK_FALSE;   // LocalSizeId needs it (below)
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        di.pNext = &v13;
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        if (vkCreateDevice(physical, &di, nullptr, &device) != VK_SUCCESS) std::exit(1);
        vkGetDeviceQueue(device, family, 0u, &queue);
    }
    ~Gpu()
    {
        vkDestroyDevice(device, nullptr);
        if (messenger)
            reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"))(instance, messenger, nullptr);
        vkDestroyInstance(instance, nullptr);
    }
};

// One pipeline: a storage buffer at set 0 binding 0, a 4-byte push constant, the shader's specialization constants 0, 1, 2.
struct Kernel
{
    const Gpu& gpu;
    VkDescriptorSetLayout setLayout{};
    VkPipelineLayout layout{};
    VkPipeline pipeline{};
    VkResult created{};

    Kernel(const Gpu& g, const char* glsl, std::vector<uint32_t> constants) : gpu(g)
    {
        VkDescriptorSetLayoutBinding b{0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
        VkDescriptorSetLayoutCreateInfo si{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        si.bindingCount = 1u;
        si.pBindings = &b;
        vkCreateDescriptorSetLayout(g.device, &si, nullptr, &setLayout);
        VkPushConstantRange push{VK_SHADER_STAGE_COMPUTE_BIT, 0u, 4u};
        VkPipelineLayoutCreateInfo li{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        li.setLayoutCount = 1u;
        li.pSetLayouts = &setLayout;
        li.pushConstantRangeCount = 1u;
        li.pPushConstantRanges = &push;
        vkCreatePipelineLayout(g.device, &li, nullptr, &layout);
        const std::vector<uint32_t> words = Compile(glsl);
        VkShaderModuleCreateInfo mi{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        mi.codeSize = words.size() * 4u;
        mi.pCode = words.data();
        VkShaderModule module{};
        vkCreateShaderModule(g.device, &mi, nullptr, &module);
        std::vector<VkSpecializationMapEntry> entries;
        for (uint32_t i = 0; i < constants.size(); ++i) entries.push_back({i, i * 4u, 4u});
        VkSpecializationInfo spec{uint32_t(entries.size()), entries.data(), constants.size() * 4u, constants.data()};
        VkComputePipelineCreateInfo ci{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        ci.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, module, "main",
                    constants.empty() ? nullptr : &spec};
        ci.layout = layout;
        created = vkCreateComputePipelines(g.device, VK_NULL_HANDLE, 1u, &ci, nullptr, &pipeline);
        vkDestroyShaderModule(g.device, module, nullptr);
    }
    ~Kernel()
    {
        if (pipeline) vkDestroyPipeline(gpu.device, pipeline, nullptr);
        vkDestroyPipelineLayout(gpu.device, layout, nullptr);
        vkDestroyDescriptorSetLayout(gpu.device, setLayout, nullptr);
    }
};

struct HostBuffer
{
    const Gpu& gpu;
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    uint32_t* words{};

    HostBuffer(const Gpu& g, uint32_t count) : gpu(g)
    {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = count * 4u;
        bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        vkCreateBuffer(g.device, &bi, nullptr, &buffer);
        VkMemoryRequirements req;
        vkGetBufferMemoryRequirements(g.device, buffer, &req);
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(g.physical, &mp);
        const VkMemoryPropertyFlags want = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        uint32_t type = 0u;
        for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
            if ((req.memoryTypeBits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) { type = i; break; }
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = req.size;
        ai.memoryTypeIndex = type;
        vkAllocateMemory(g.device, &ai, nullptr, &memory);
        vkBindBufferMemory(g.device, buffer, memory, 0u);
        vkMapMemory(g.device, memory, 0u, VK_WHOLE_SIZE, 0u, reinterpret_cast<void**>(&words));
        std::memset(words, 0, count * 4u);
    }
    ~HostBuffer()
    {
        vkDestroyBuffer(gpu.device, buffer, nullptr);
        vkFreeMemory(gpu.device, memory, nullptr);
    }
};

// Records (and, when @p submit, runs) one dispatch of @p kernel over @p buffer, with @p push as its push constant.
void Dispatch(const Gpu& g, const Kernel& k, const HostBuffer& buffer, uint32_t push, uint32_t groupsX, bool submit)
{
    VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u};
    VkDescriptorPoolCreateInfo pi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    pi.maxSets = 1u;
    pi.poolSizeCount = 1u;
    pi.pPoolSizes = &size;
    VkDescriptorPool pool{};
    vkCreateDescriptorPool(g.device, &pi, nullptr, &pool);
    VkDescriptorSetAllocateInfo sa{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    sa.descriptorPool = pool;
    sa.descriptorSetCount = 1u;
    sa.pSetLayouts = &k.setLayout;
    VkDescriptorSet set{};
    vkAllocateDescriptorSets(g.device, &sa, &set);
    VkDescriptorBufferInfo info{buffer.buffer, 0u, VK_WHOLE_SIZE};
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    w.dstSet = set;
    w.descriptorCount = 1u;
    w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    w.pBufferInfo = &info;
    vkUpdateDescriptorSets(g.device, 1u, &w, 0u, nullptr);
    VkCommandPoolCreateInfo ci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    ci.queueFamilyIndex = g.family;
    VkCommandPool cpool{};
    vkCreateCommandPool(g.device, &ci, nullptr, &cpool);
    VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cai.commandPool = cpool;
    cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cai.commandBufferCount = 1u;
    VkCommandBuffer cb{};
    vkAllocateCommandBuffers(g.device, &cai, &cb);
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    vkBeginCommandBuffer(cb, &bi);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, k.pipeline);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, k.layout, 0u, 1u, &set, 0u, nullptr);
    vkCmdPushConstants(cb, k.layout, VK_SHADER_STAGE_COMPUTE_BIT, 0u, 4u, &push);
    vkCmdDispatch(cb, groupsX, 1u, 1u);
    VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT};
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0u, 1u, &mb, 0u, nullptr, 0u, nullptr);
    vkEndCommandBuffer(cb);
    if (submit)
    {
        VkSubmitInfo s{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        s.commandBufferCount = 1u;
        s.pCommandBuffers = &cb;
        vkQueueSubmit(g.queue, 1u, &s, VK_NULL_HANDLE);
        vkQueueWaitIdle(g.queue);
    }
    vkDestroyCommandPool(g.device, cpool, nullptr);
    vkDestroyDescriptorPool(g.device, pool, nullptr);
}

// One row of 256 columns, 4 groups of 64: each invocation's blurred value into o.v[x]. MODE picks the mistake.
const char* k_blur = R"(#version 450
layout(local_size_x = 64) in;
layout(constant_id = 0) const uint MODE = 0u;
layout(set = 0, binding = 0) buffer Out { float v[]; } o;
shared float tile[66];
float Source(int x) { return (x < 0 || x >= 256) ? 0.0 : (((x / 8) % 2) == 0 ? 1.0 : 0.0); }
void main()
{
    const int lx = int(gl_LocalInvocationID.x);
    const int x = int(gl_GlobalInvocationID.x);
    tile[lx + 1] = Source(x);
    if (lx == 0 && MODE != 2u && MODE != 4u) tile[0] = Source(x - 1);    // the left halo
    if (lx == 63 && MODE != 3u && MODE != 4u) tile[65] = Source(x + 1);  // the right halo
    if (MODE != 1u) barrier();
    o.v[x] = (tile[lx] + tile[lx + 1] + tile[lx + 2]) / 3.0;
}
)";

// Each invocation writes its own entry, then reads the entry of the invocation at the other end of its group.
const char* k_mirror_unused = R"(#version 450
layout(local_size_x = 64) in;
layout(constant_id = 0) const uint BARRIER = 1u;
layout(set = 0, binding = 0) buffer Out { float v[]; } o;
shared float tile[64];
void main()
{
    const uint lx = gl_LocalInvocationID.x;
    tile[lx] = float(lx) + 1.0;
    if (BARRIER != 0u) barrier();
    o.v[gl_GlobalInvocationID.x] = tile[63u - lx];
}
)";

// Shared memory read before anything writes it.
const char* k_unwritten = R"(#version 450
layout(local_size_x = 64) in;
layout(set = 0, binding = 0) buffer Out { float v[]; } o;
shared uint tile[64];
void main() { o.v[gl_GlobalInvocationID.x] = float(tile[gl_LocalInvocationID.x]); }
)";

template <typename... A>
std::string Text(const char* format, A... a)
{
    char b[200];
    std::snprintf(b, sizeof b, format, a...);
    return b;
}

float SourceCpu(int x) { return (x < 0 || x >= 256) ? 0.0f : (((x / 8) % 2) == 0 ? 1.0f : 0.0f); }
} // namespace

int main()
{
    const Gpu gpu(true);
    VkPhysicalDeviceSubgroupProperties sub{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES};
    VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &sub};
    vkGetPhysicalDeviceProperties2(gpu.physical, &p2);
    std::printf("%s: subgroup size %u, %u bytes of shared memory a group\n", p2.properties.deviceName, sub.subgroupSize,
                gpu.limits.maxComputeSharedMemorySize);
    // The blur without its barrier, before anything else has run on this device, ten times; then ten times more with two
    // other threads keeping the CPU busy, as another program would.
    auto noBarrier = [&](const char* heading) {
    const Gpu fresh(true);                                         // a new device, which has run nothing yet
    std::printf("%s\n", heading);
    for (int run = 0; run < 10; ++run)
    {
        const Kernel k(fresh, k_blur, {1u});
        const HostBuffer out(fresh, 256u);
        Dispatch(fresh, k, out, 0u, 4u, true);
        std::string wrong;
        for (int x = 0; x < 256; ++x)
        {
            const float want = (SourceCpu(x - 1) + SourceCpu(x) + SourceCpu(x + 1)) / 3.0f;
            if (std::abs(reinterpret_cast<const float*>(out.words)[x] - want) > 1e-6f) wrong += Text(" %d", x);
        }
        std::printf("  run %2d: columns wrong:%s\n", run + 1, wrong.empty() ? " none" : wrong.c_str());
    }
    };
    noBarrier("the blur without its barrier, ten times, in a new device:");
    {
        std::atomic<bool> stop{false};
        std::vector<std::thread> busy;
        for (int t = 0; t < 2; ++t)
            busy.emplace_back([&] { volatile uint64_t n = 0; while (!stop.load()) n = n + 1; });
        noBarrier("the same in another new device, ten times, with two other threads keeping the CPU busy:");
        stop = true;
        for (std::thread& t : busy) t.join();
    }
    std::printf("the blur of one row, 256 columns in 4 groups of 64, against the CPU's:\n");
    const char* modes[] = {"correct: halos and barrier", "no barrier", "no left halo", "no right halo", "neither halo"};
    for (uint32_t mode = 0; mode < 5u; ++mode)
    {
        const Kernel k(gpu, k_blur, {mode});
        const HostBuffer out(gpu, 256u);
        Dispatch(gpu, k, out, 0u, 4u, true);
        std::string wrong, value;
        uint32_t count = 0u;
        for (int x = 0; x < 256; ++x)
        {
            const float want = (SourceCpu(x - 1) + SourceCpu(x) + SourceCpu(x + 1)) / 3.0f;
            const float got = reinterpret_cast<const float*>(out.words)[x];
            if (std::abs(got - want) > 1e-6f)
            {
                ++count;
                if (count <= 6u) wrong += Text(" %d", x);
                if (count == 1u) value = Text(" (%.3f, not %.3f)", double(got), double(want));
            }
        }
        std::printf("  %-28s %3u columns wrong%s\n", modes[mode], count, count ? (":" + wrong + (count > 6u ? " ..." : "") + value).c_str() : "");
    }
    {
        const Kernel k(gpu, k_unwritten, {});
        const HostBuffer out(gpu, 256u);
        Dispatch(gpu, k, out, 0u, 4u, true);
        uint32_t earlier = 0u;
        for (uint32_t x = 0; x < 256u; ++x)
        {
            const uint32_t bits = uint32_t(reinterpret_cast<const float*>(out.words)[x]);
            float f;
            std::memcpy(&f, &bits, 4);
            earlier += f == 0.0f || f == 1.0f;   // what the blurs above put in their tiles: the source, 0 or 1
        }
        std::printf("shared memory read before this shader writes it, as the bits of a float,\n  the first 4 of group 0: %u %u %u %u\n",
                    uint32_t(reinterpret_cast<const float*>(out.words)[0]), uint32_t(reinterpret_cast<const float*>(out.words)[1]),
                    uint32_t(reinterpret_cast<const float*>(out.words)[2]), uint32_t(reinterpret_cast<const float*>(out.words)[3]));
        std::printf("  of all 256, %u are values the blurs above put in shared memory: 0 or 1\n", earlier);
    }
    std::printf("validation errors: %zu\n", g_messages.size());
    return 0;
}
