// Lesson 62's measurements, in plain Vulkan: the course GPU's subgroups (their size and operations, and which
// invocations of a group of 64 each subgroup holds); a group's sum and prefix sums done with subgroup operations, right
// and with each likely mistake, against the same sums worked out on the CPU.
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


// One group of 64: each invocation writes its subgroup built-ins, four words each.
const char* k_ids = R"(#version 450
#extension GL_KHR_shader_subgroup_basic : require
layout(local_size_x = 64) in;
layout(set = 0, binding = 0) buffer Out { uint v[]; } o;
void main()
{
    const uint lx = gl_LocalInvocationID.x;
    o.v[lx * 4u + 0u] = gl_SubgroupSize;
    o.v[lx * 4u + 1u] = gl_NumSubgroups;
    o.v[lx * 4u + 2u] = gl_SubgroupID;
    o.v[lx * 4u + 3u] = gl_SubgroupInvocationID;
}
)";

// 4 groups of 64, the values of Lesson 58. MODE: 0 subgroupAdd alone, written by invocation 0; 1 the two levels; 2 the
// two levels with the subgroups counted as if 32 wide, 64 / 32 = 2; 3 subgroupInclusiveAdd alone; 4 the two-level prefix sum; 5 the
// same with the local index lx as each value's place, not the one worked out from the subgroup's built-ins; 6 the two
// levels without their barrier (invocation 0 also writes the totals[0..7] it read, at o.v[group * 64 + 1..8]); 7 the
// two levels with subgroupAdd called inside the subgroupElect branch.
// Sums go to o.v[group * 64], prefix sums to o.v[group * 64 + place].
const char* k_sums = R"(#version 450
#extension GL_KHR_shader_subgroup_arithmetic : require
layout(local_size_x = 64) in;
layout(constant_id = 0) const uint MODE = 0u;
layout(set = 0, binding = 0) buffer Out { uint v[]; } o;
shared uint totals[64];
uint Value(uint place, uint group) { return 1u + (place + group) % 3u; }
void main()
{
    const uint group = gl_WorkGroupID.x;
    const uint place = MODE == 5u ? gl_LocalInvocationID.x : gl_SubgroupInvocationID + gl_SubgroupID * gl_SubgroupSize;
    const uint v = Value(place, group);
    const uint sum = subgroupAdd(v);
    const uint upTo = subgroupInclusiveAdd(v);
    if (MODE == 0u) { if (gl_LocalInvocationID.x == 0u) o.v[group * 64u] = sum; return; }
    if (MODE == 3u) { o.v[group * 64u + place] = upTo; return; }
    if (MODE == 7u) { if (subgroupElect()) totals[gl_SubgroupID] = subgroupAdd(v); }
    else if (subgroupElect()) totals[gl_SubgroupID] = sum;
    if (MODE != 6u) barrier();
    if (MODE <= 2u || MODE >= 6u)
    {
        if (gl_LocalInvocationID.x == 0u)
        {
            uint all = 0u;
            const uint count = MODE == 2u ? 64u / 32u : gl_NumSubgroups;
            for (uint k = 0u; k < count; ++k)
            {
                const uint got = totals[k];
                all += got;
                if (MODE == 6u && k < 8u) o.v[group * 64u + 1u + k] = got;    // what it read, to print
            }
            o.v[group * 64u] = all;
        }
        return;
    }
    uint before = 0u;
    for (uint k = 0u; k < gl_SubgroupID; ++k) before += totals[k];
    o.v[group * 64u + place] = before + upTo;
}
)";
} // namespace

int main()
{
    Gpu g(true);
    {
        VkPhysicalDeviceSubgroupProperties sp{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES};
        VkPhysicalDeviceVulkan13Properties p13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_PROPERTIES};
        sp.pNext = &p13;
        VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
        p2.pNext = &sp;
        vkGetPhysicalDeviceProperties2(g.physical, &p2);
        std::printf("subgroupSize %u (min %u, max %u); compute among its stages: %s\n", sp.subgroupSize, p13.minSubgroupSize,
                    p13.maxSubgroupSize, (sp.supportedStages & VK_SHADER_STAGE_COMPUTE_BIT) ? "yes" : "no");
        const std::pair<VkSubgroupFeatureFlags, const char*> ops[]{
            {VK_SUBGROUP_FEATURE_BASIC_BIT, "BASIC"}, {VK_SUBGROUP_FEATURE_VOTE_BIT, "VOTE"}, {VK_SUBGROUP_FEATURE_ARITHMETIC_BIT, "ARITHMETIC"},
            {VK_SUBGROUP_FEATURE_BALLOT_BIT, "BALLOT"}, {VK_SUBGROUP_FEATURE_SHUFFLE_BIT, "SHUFFLE"},
            {VK_SUBGROUP_FEATURE_SHUFFLE_RELATIVE_BIT, "SHUFFLE_RELATIVE"}, {VK_SUBGROUP_FEATURE_CLUSTERED_BIT, "CLUSTERED"},
            {VK_SUBGROUP_FEATURE_QUAD_BIT, "QUAD"}, {VK_SUBGROUP_FEATURE_ROTATE_BIT, "ROTATE"},
            {VK_SUBGROUP_FEATURE_ROTATE_CLUSTERED_BIT, "ROTATE_CLUSTERED"}};
        std::string names;
        for (const auto& [bit, name] : ops)
            if (sp.supportedOperations & bit) names += (names.empty() ? "" : " ") + std::string(name);
        std::printf("operations: %s\n", names.c_str());
    }
    {
        Kernel k(g, k_ids, {});
        HostBuffer b(g, 256u);
        Dispatch(g, k, b, 0u, 1u, true);
        uint32_t consecutive = 0u;
        for (uint32_t lx = 0; lx < 64u; ++lx)
            consecutive += b.words[lx * 4u + 2u] * b.words[lx * 4u] + b.words[lx * 4u + 3u] == lx;
        std::printf("a group of 64: gl_SubgroupSize %u, gl_NumSubgroups %u\n", b.words[0], b.words[1]);
        std::printf("  local index = SubgroupID x SubgroupSize + SubgroupInvocationID for %u of 64\n", consecutive);
    }
    // The CPU's answers.
    uint32_t sums[4]{}, prefix[256]{};
    for (uint32_t group = 0; group < 4u; ++group)
    {
        uint32_t running = 0u;
        for (uint32_t i = 0; i < 64u; ++i)
        {
            running += 1u + (i + group) % 3u;
            prefix[group * 64u + i] = running;
        }
        sums[group] = running;
    }
    std::printf("the CPU's: group sums %u %u %u %u\n", sums[0], sums[1], sums[2], sums[3]);
    const char* names[8]{"subgroupAdd alone, written by invocation 0", "the two levels", "the two levels, subgroups counted as 32 wide",
                         "subgroupInclusiveAdd alone", "the two-level prefix sum", "the prefix sum, each value at the local index",
                         "the two levels, no barrier",
                         "subgroupAdd inside if (subgroupElect())"};
    for (uint32_t mode = 0; mode < 8u; ++mode)
    {
        Kernel k(g, k_sums, {mode});
        HostBuffer b(g, 256u);
        Dispatch(g, k, b, 0u, 4u, true);
        if (mode <= 2u || mode >= 6u)
        {
            std::printf("  %-48s sums %u, %u, %u, %u\n", names[mode], b.words[0], b.words[64], b.words[128], b.words[192]);
            for (uint32_t group = 0; mode == 6u && group < 4u; ++group)   // the totals[0..7] its place-0 invocation read
            {
                std::printf("    group %u read totals:", group);
                for (uint32_t k = 0; k < 8u; ++k) std::printf(" %u", b.words[group * 64u + 1u + k]);
                std::printf("\n");
            }
        }
        else
        {
            uint32_t wrong = 0u;
            for (uint32_t x = 0; x < 256u; ++x) wrong += b.words[x] != prefix[x];
            std::printf("  %-48s wrong of 256: %u\n", names[mode], wrong);
        }
    }
    std::printf("validation errors: %zu\n", g_messages.size());
    return 0;
}
