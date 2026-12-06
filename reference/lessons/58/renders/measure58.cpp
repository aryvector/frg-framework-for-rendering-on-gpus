// Lesson 58's measurements, in plain Vulkan: a workgroup's sum and its prefix sums, the right way and with each likely
// mistake, against the same sums worked out on the CPU, each in new devices; and a sum of floats in two orders.
#include <shaderc/shaderc.h>
#include <vulkan/vulkan.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>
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

// 4 groups of 64. MODE: 0 the tree, 1 the tree without its loop barrier, 2 one shared total added to by all, unsynchronised,
// 3 the same with atomicAdd, 4 the prefix sum, 5 the prefix sum without its middle barrier, 6 without its last barrier,
// 7 the tree with its barrier inside the if (only the invocations that added reach it), 8 the prefix sum without the
// barrier before its loop. MODE is a specialization constant, so a branch on it is the same for every invocation.
// o.v[x]: the prefix sum of x, or for the sums, the group's total at its group's first column.
const char* k_sums = R"(#version 450
layout(local_size_x = 64) in;
layout(constant_id = 0) const uint MODE = 0u;
layout(set = 0, binding = 0) buffer Out { uint v[]; } o;
shared uint partial[64];
shared uint total;
uint Value(uint lx, uint group) { return 1u + (lx + group) % 3u; }
void main()
{
    const uint lx = gl_LocalInvocationID.x, group = gl_WorkGroupID.x, x = gl_GlobalInvocationID.x;
    const uint v = Value(lx, group);
    if (MODE <= 1u || MODE == 7u)
    {
        partial[lx] = v;
        barrier();
        for (uint stride = 32u; stride > 0u; stride /= 2u)
        {
            if (MODE == 7u)
            {
                if (lx < stride)
                {
                    partial[lx] += partial[lx + stride];
                    barrier();
                }
            }
            else
            {
                if (lx < stride) partial[lx] += partial[lx + stride];
                if (MODE == 0u) barrier();
            }
        }
        if (lx == 0u) o.v[x] = partial[0];
    }
    else if (MODE <= 3u)
    {
        if (lx == 0u) total = 0u;
        barrier();
        if (MODE == 2u) total = total + v; else atomicAdd(total, v);
        barrier();
        if (lx == 0u) o.v[x] = total;
    }
    else
    {
        partial[lx] = v;
        if (MODE != 8u) barrier();
        for (uint d = 1u; d < 64u; d *= 2u)
        {
            const uint left = lx >= d ? partial[lx - d] : 0u;
            if (MODE != 5u) barrier();
            partial[lx] += left;
            if (MODE != 6u) barrier();
        }
        o.v[x] = partial[lx];
    }
}
)";

// The same 64 floats summed by the tree, in one group.
const char* k_floats = R"(#version 450
layout(local_size_x = 64) in;
layout(set = 0, binding = 0) buffer Out { float v[]; } o;
shared float partial[64];
void main()
{
    const uint lx = gl_LocalInvocationID.x;
    partial[lx] = 0.1 * float(1u + lx % 3u);
    barrier();
    for (uint stride = 32u; stride > 0u; stride /= 2u)
    {
        if (lx < stride) partial[lx] += partial[lx + stride];
        barrier();
    }
    if (lx == 0u) o.v[0] = partial[0];
}
)";

template <typename... A>
std::string Text(const char* format, A... a)
{
    char b[200];
    std::snprintf(b, sizeof b, format, a...);
    return b;
}

uint32_t ValueCpu(uint32_t lx, uint32_t group) { return 1u + (lx + group) % 3u; }
} // namespace

int main()
{
    const char* names[] = {"the tree", "the tree, no barrier in its loop", "one shared total, +=", "one shared total, atomicAdd",
                           "the prefix sum", "prefix, no barrier after the read", "prefix, no barrier after the write",
                           "the tree, its barrier inside the if", "prefix, no barrier before its loop"};
    const uint32_t order[] = {0u, 1u, 2u, 3u, 7u, 4u, 8u, 5u, 6u};   // the printed order: the sums, then the prefix sums
    uint32_t want[256];
    for (uint32_t g = 0; g < 4u; ++g)
    {
        uint32_t run = 0u;
        for (uint32_t lx = 0; lx < 64u; ++lx) want[g * 64u + lx] = run += ValueCpu(lx, g);
    }
    std::printf("the CPU's: group sums %u %u %u %u; prefix sums of group 0: %u %u %u ... %u\n", want[63], want[127],
                want[191], want[255], want[0], want[1], want[2], want[63]);
    for (int device = 0; device < 2; ++device)
    {
        const Gpu gpu(true);                                     // a new device each time
        std::printf("in a new device (%d of 2), each way five times:\n", device + 1);
        for (const uint32_t mode : order)
        {
            const bool sums = mode < 4u || mode == 7u;
            std::vector<std::string> each;
            for (int r = 0; r < 5; ++r)
            {
                std::string runs;
                const Kernel k(gpu, k_sums, {mode});
                const HostBuffer out(gpu, 256u);
                Dispatch(gpu, k, out, 0u, 4u, true);
                if (sums)
                    runs += Text(" %u, %u, %u, %u", out.words[0], out.words[64], out.words[128], out.words[192]);
                else
                {
                    uint32_t wrong = 0u;
                    for (uint32_t x = 0; x < 256u; ++x) wrong += out.words[x] != want[x];
                    runs += Text(" %u", wrong);
                }
                each.push_back(runs);
            }
            bool same = true;
            for (const std::string& e : each) same = same && e == each[0];
            std::string shown = same ? each[0] + ", all five runs" : "";
            if (!same) for (const std::string& e : each) shown += e + ";";
            std::printf("  %-36s %s%s\n", names[mode], sums ? "sums" : "wrong of 256:", shown.c_str());
        }
    }
    {
        const Gpu gpu(true);
        const Kernel k(gpu, k_floats, {});
        const HostBuffer out(gpu, 1u);
        Dispatch(gpu, k, out, 0u, 1u, true);
        float tree;
        std::memcpy(&tree, out.words, 4);
        float inOrder = 0.0f;
        for (uint32_t lx = 0; lx < 64u; ++lx) inOrder += 0.1f * float(1u + lx % 3u);
        std::printf("64 floats, 0.1, 0.2, 0.3 in turn: the tree %.9g, the CPU in order %.9g,\n  %s\n", double(tree), double(inOrder),
                    tree == inOrder ? "the same" : "not the same");
    }
    std::printf("validation errors: %zu\n", g_messages.size());
    return 0;
}
