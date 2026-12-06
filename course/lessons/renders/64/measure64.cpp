// Lesson 64's measurements, in plain Vulkan: a group's 64 keys sorted by a radix sort of three stable splits, each
// counted with subgroup ballots, right and with each likely mistake, against the same sort done on the CPU
// (std::stable_sort): how many of the 256 sorted keys, and of the places they came from, differ.
#include <shaderc/shaderc.h>
#include <vulkan/vulkan.h>

#include <algorithm>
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




// 4 groups of 64. o.v[group * 64 + i]: the i-th sorted key; o.v[256 + group * 64 + i]: the place it came from. MODE: 0
// right; 1 the highest bit first; 2 the ones in reverse order; 3 one pass only; 4 no barrier at the end of a pass;
// 5 the ones placed from 0, not after the zeros.
const char* k_sort = R"(#version 450
#extension GL_KHR_shader_subgroup_ballot : require
layout(local_size_x = 64) in;
layout(constant_id = 0) const uint MODE = 0u;
layout(set = 0, binding = 0) buffer Out { uint v[]; } o;
shared uint keyAt[64];
shared uint fromAt[64];
shared uint zeros[64];
void main()
{
    const uint group = gl_WorkGroupID.x;
    const uint place = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID;
    keyAt[place] = (place * 11u + group * 5u) % 7u;
    fromAt[place] = place;
    const uint passes = MODE == 3u ? 1u : 3u;
    for (uint p = 0u; p < passes; ++p)
    {
        const uint b = MODE == 1u ? 2u - p : p;
        const uint key = keyAt[place];
        const uint from = fromAt[place];
        const bool zero = ((key >> b) & 1u) == 0u;
        const uvec4 mask = subgroupBallot(zero);
        const uint inSubgroup = subgroupBallotExclusiveBitCount(mask);
        if (subgroupElect()) zeros[gl_SubgroupID] = subgroupBallotBitCount(mask);
        barrier();
        uint zerosBefore = inSubgroup, allZeros = 0u;
        for (uint k = 0u; k < gl_NumSubgroups; ++k) { if (k < gl_SubgroupID) zerosBefore += zeros[k]; allZeros += zeros[k]; }
        const uint onesBefore = place - zerosBefore;
        uint to = zero ? zerosBefore : allZeros + onesBefore;
        if (MODE == 2u && !zero) to = 63u - onesBefore;
        if (MODE == 5u && !zero) to = onesBefore;
        keyAt[to] = key;
        fromAt[to] = from;
        if (MODE != 4u) barrier();
    }
    o.v[group * 64u + place] = keyAt[place];
    o.v[256u + group * 64u + place] = fromAt[place];
}
)";
} // namespace

int main()
{
    Gpu g(true);
    std::vector<uint32_t> keys(256), from(256);
    for (uint32_t group = 0; group < 4u; ++group)
    {
        std::vector<uint32_t> order(64);
        for (uint32_t p = 0; p < 64u; ++p) order[p] = p;
        std::stable_sort(order.begin(), order.end(), [&](uint32_t a, uint32_t b) { return (a * 11u + group * 5u) % 7u < (b * 11u + group * 5u) % 7u; });
        for (uint32_t i = 0; i < 64u; ++i) { keys[group * 64u + i] = (order[i] * 11u + group * 5u) % 7u; from[group * 64u + i] = order[i]; }
    }
    std::printf("the CPU's (std::stable_sort), group 0: keys %u %u %u ... %u; from places %u %u ... %u\n", keys[0], keys[1], keys[2],
                keys[63], from[0], from[1], from[63]);
    const char* names[6]{"right", "the highest bit first", "the ones in reverse order", "one pass only",
                         "no barrier at the end of a pass", "the ones from 0, not after the zeros"};
    for (uint32_t mode = 0; mode < 6u; ++mode)
    {
        Kernel k(g, k_sort, {mode});
        HostBuffer b(g, 512u);
        Dispatch(g, k, b, 0u, 4u, true);
        uint32_t wrongKey = 0u, wrongFrom = 0u;
        for (uint32_t x = 0; x < 256u; ++x) { wrongKey += b.words[x] != keys[x]; wrongFrom += b.words[256u + x] != from[x]; }
        std::printf("  %-38s keys wrong %3u of 256, places wrong %3u\n", names[mode], wrongKey, wrongFrom);
    }
    std::printf("validation errors: %zu\n", g_messages.size());
    return 0;
}
