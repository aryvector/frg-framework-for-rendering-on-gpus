// Lesson 63's measurements, in plain Vulkan: what a ballot, its bit counts, clustered sums and shuffles give in the
// course GPU's first subgroup, on Lesson 58's values; and a stream compaction (the places whose value is 3, packed in
// order), right and with each likely mistake, against the same compaction worked out on the CPU.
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



// One group of 64, Lesson 58's values for group 0. Each invocation writes 12 words: the ballot of v == 3 (.x, .y), its
// bit count, exclusive and inclusive bit counts, clustered sums of 2, 4 and 8, and the values XOR-shuffled by 1, 2, 4.
const char* k_each = R"(#version 450
#extension GL_KHR_shader_subgroup_arithmetic : require
#extension GL_KHR_shader_subgroup_ballot : require
#extension GL_KHR_shader_subgroup_clustered : require
#extension GL_KHR_shader_subgroup_shuffle : require
layout(local_size_x = 64) in;
layout(set = 0, binding = 0) buffer Out { uint v[]; } o;
void main()
{
    const uint place = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID;
    const uint v = 1u + place % 3u;
    const uvec4 mask = subgroupBallot(v == 3u);
    const uint at = place * 12u;
    o.v[at + 0u] = mask.x;
    o.v[at + 1u] = mask.y;
    o.v[at + 2u] = subgroupBallotBitCount(mask);
    o.v[at + 3u] = subgroupBallotExclusiveBitCount(mask);
    o.v[at + 4u] = subgroupBallotInclusiveBitCount(mask);
    o.v[at + 5u] = subgroupClusteredAdd(v, 2u);
    o.v[at + 6u] = subgroupClusteredAdd(v, 4u);
    o.v[at + 7u] = subgroupClusteredAdd(v, 8u);
    o.v[at + 8u] = subgroupShuffleXor(v, 1u);
    o.v[at + 9u] = subgroupShuffleXor(v, 2u);
    o.v[at + 10u] = subgroupShuffleXor(v, 4u);
    o.v[at + 11u] = v;
}
)";

// 4 groups of 64: the places whose value is 3, packed in order from o.v[group * 64], each as place + 1. MODE: 0 right;
// 1 the inclusive bit count for the slot; 2 without the counts of the subgroups before; 3 without the barrier.
const char* k_compact = R"(#version 450
#extension GL_KHR_shader_subgroup_ballot : require
layout(local_size_x = 64) in;
layout(constant_id = 0) const uint MODE = 0u;
layout(set = 0, binding = 0) buffer Out { uint v[]; } o;
shared uint kept[64];
void main()
{
    const uint group = gl_WorkGroupID.x;
    const uint place = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID;
    const uint v = 1u + (place + group) % 3u;
    const bool keep = v == 3u;
    const uvec4 mask = subgroupBallot(keep);
    const uint slot = MODE == 1u ? subgroupBallotInclusiveBitCount(mask) : subgroupBallotExclusiveBitCount(mask);
    if (subgroupElect()) kept[gl_SubgroupID] = subgroupBallotBitCount(mask);
    if (MODE != 3u) barrier();
    uint before = 0u;
    if (MODE != 2u)
        for (uint k = 0u; k < gl_SubgroupID; ++k) before += kept[k];
    if (keep) o.v[group * 64u + before + slot] = place + 1u;
}
)";
} // namespace

int main()
{
    Gpu g(true);
    {
        Kernel k(g, k_each, {});
        HostBuffer b(g, 64u * 12u);
        Dispatch(g, k, b, 0u, 1u, true);
        auto row = [&](const char* name, uint32_t j) {
            std::printf("  %-26s", name);
            for (uint32_t p = 0; p < 8u; ++p) std::printf(" %3u", b.words[p * 12u + j]);
            std::printf("\n");
        };
        std::printf("the first subgroup of group 0, places 0 to 7:\n");
        row("the value v", 11u);
        bool same = true;
        for (uint32_t p = 1; p < 8u; ++p) same = same && b.words[p * 12u] == b.words[0] && b.words[p * 12u + 1u] == b.words[1];
        std::printf("  %-26s 0x%X (.y %u), %s\n", "subgroupBallot(v == 3).x", b.words[0], b.words[1],
                    same ? "the same in all 8" : "NOT the same in all 8");
        row("subgroupBallotBitCount", 2u);
        row("...ExclusiveBitCount", 3u);
        row("...InclusiveBitCount", 4u);
        row("subgroupClusteredAdd, 2", 5u);
        row("subgroupClusteredAdd, 4", 6u);
        row("subgroupClusteredAdd, 8", 7u);
        row("subgroupShuffleXor, 1", 8u);
        row("subgroupShuffleXor, 2", 9u);
        row("subgroupShuffleXor, 4", 10u);
    }
    uint32_t cpu[256]{}, kept[4]{};
    for (uint32_t group = 0; group < 4u; ++group)
        for (uint32_t p = 0; p < 64u; ++p)
            if (1u + (p + group) % 3u == 3u) cpu[group * 64u + kept[group]++] = p + 1u;
    std::printf("the CPU's compaction: %u, %u, %u and %u kept; columns 0 to 2: %u %u %u\n", kept[0], kept[1], kept[2], kept[3],
                cpu[0], cpu[1], cpu[2]);
    const char* names[4]{"exclusive count, counts before", "inclusive count for the slot", "no counts of subgroups before",
                         "no barrier"};
    for (uint32_t mode = 0; mode < 4u; ++mode)
    {
        Kernel k(g, k_compact, {mode});
        HostBuffer b(g, 256u);
        Dispatch(g, k, b, 0u, 4u, true);
        uint32_t wrong = 0u;
        for (uint32_t x = 0; x < 256u; ++x) wrong += b.words[x] != cpu[x];
        std::printf("  %-32s wrong of 256: %3u; columns 0 to 2: %u %u %u\n", names[mode], wrong, b.words[0], b.words[1], b.words[2]);
    }
    std::printf("validation errors: %zu\n", g_messages.size());
    return 0;
}
