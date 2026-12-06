// Lesson 55's measurements, in plain Vulkan (none of this lesson's code): the course's GPU's compute limits; a dispatch
// rounded down and rounded up, with and without a bounds check; the textbook rounding near 2^32; and what the validation
// layer says, and what the driver returns without it, when a dispatch or a pipeline exceeds a limit.
#include <shaderc/shaderc.h>
#include <vulkan/vulkan.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace
{
std::vector<std::string> g_messages;
std::string Wrap(const std::string& words, int indent);
bool g_stop = false;   // "stop" on the command line: the messenger returns VK_TRUE, as the tests' does, and the layer stops each reported call
bool g_whole = false;  // "whole" on the command line: each message is printed whole (pMessage), not only its VUID
std::vector<std::pair<std::string, std::string>> g_states;   // each VUID once, with the specification's words the layer quotes

VKAPI_ATTR VkBool32 VKAPI_CALL OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
    {
        const std::string id = data->pMessageIdName ? data->pMessageIdName : "?";
        const std::string text = data->pMessage ? data->pMessage : "";
        std::string whole = "\n      " + id + ":\n" + Wrap(text, 8);
        whole.pop_back();   // Wrap ends with a newline; the line that prints the message adds its own
        g_messages.push_back(g_whole ? whole : id);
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
    return g_stop ? VK_TRUE : VK_FALSE;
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

const char* k_count = R"(#version 450
layout(local_size_x = 64) in;
layout(constant_id = 0) const uint CHECK = 0u;
layout(push_constant) uniform Push { uint count; } pc;
layout(set = 0, binding = 0) buffer Out { uint v[]; } o;
void main()
{
    const uint i = gl_GlobalInvocationID.x;
    if (CHECK != 0u && i >= pc.count) return;   // the bounds check
    o.v[i] = i + 1u;
}
)";

const char* k_sized = R"(#version 450
layout(local_size_x_id = 0, local_size_y_id = 1, local_size_z_id = 2) in;
layout(set = 0, binding = 0) buffer Out { uint v[]; } o;
void main() { o.v[0] = 1u; }
)";

const char* k_shared = R"(#version 450
layout(local_size_x = 64) in;
layout(constant_id = 0) const uint WORDS = 1u;
shared uint tile[WORDS];
layout(set = 0, binding = 0) buffer Out { uint v[]; } o;
void main()
{
    tile[gl_LocalInvocationIndex % WORDS] = gl_LocalInvocationIndex;
    barrier();
    o.v[gl_LocalInvocationIndex] = tile[(gl_LocalInvocationIndex + 1u) % WORDS];
}
)";

template <typename... A>
std::string Text(const char* format, A... a)
{
    char b[160];
    std::snprintf(b, sizeof b, format, a...);
    return b;
}

// @p words in lines of at most 92 characters, each indented by @p indent spaces.
std::string Wrap(const std::string& words, int indent)
{
    std::string out, line;
    size_t at = 0u;
    while (at < words.size())
    {
        size_t end = words.find(' ', at);
        if (end == std::string::npos) end = words.size();
        const std::string word = words.substr(at, end - at);
        if (!line.empty() && line.size() + 1u + word.size() > 92u - size_t(indent))
        {
            out += std::string(size_t(indent), ' ') + line + "\n";
            line.clear();
        }
        line += (line.empty() ? "" : " ") + word;
        at = end + 1u;
    }
    if (!line.empty()) out += std::string(size_t(indent), ' ') + line + "\n";
    return out;
}

std::string Code(VkResult r)
{
    return r == VK_SUCCESS ? "VK_SUCCESS" : r == VK_ERROR_VALIDATION_FAILED ? "VK_ERROR_VALIDATION_FAILED" : std::to_string(int(r));
}

std::string Taken()
{
    std::string s;
    for (const std::string& m : g_messages) s += (s.empty() || g_whole ? "" : ", ") + m;
    g_messages.clear();
    return s.empty() ? "nothing" : s;
}
} // namespace

int main(int argc, char** argv)
{
    for (int i = 1; i < argc; ++i)
    {
        g_stop = g_stop || std::strcmp(argv[i], "stop") == 0;
        g_whole = g_whole || std::strcmp(argv[i], "whole") == 0;
    }
    {
        const Gpu gpu(false);
        const VkPhysicalDeviceLimits& l = gpu.limits;
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(gpu.physical, &props);
        std::printf("the compute limits of %s:\n", props.deviceName);
        std::printf("  maxComputeWorkGroupCount       %u, %u, %u\n", l.maxComputeWorkGroupCount[0], l.maxComputeWorkGroupCount[1], l.maxComputeWorkGroupCount[2]);
        std::printf("  maxComputeWorkGroupSize        %u, %u, %u\n", l.maxComputeWorkGroupSize[0], l.maxComputeWorkGroupSize[1], l.maxComputeWorkGroupSize[2]);
        std::printf("  maxComputeWorkGroupInvocations %u\n", l.maxComputeWorkGroupInvocations);
        std::printf("  maxComputeSharedMemorySize     %u bytes\n", l.maxComputeSharedMemorySize);

        // 1000 items, 64 to a group, into a buffer of 1100 words: rounded down, rounded up, with and without the check.
        std::printf("1000 items, 64 to a group, in a buffer of 1100 words:\n");
        const struct { const char* what; uint32_t groups; uint32_t check; } runs[] = {
            {"rounded down, 1000 / 64          ", 1000u / 64u, 1u},
            {"rounded up, no bounds check      ", (1000u + 63u) / 64u, 0u},
            {"rounded up, with the bounds check", (1000u + 63u) / 64u, 1u}};
        for (const auto& r : runs)
        {
            const Kernel k(gpu, k_count, {r.check});
            const HostBuffer out(gpu, 1100u);
            Dispatch(gpu, k, out, 1000u, r.groups, true);
            uint32_t inside = 0u, past = 0u;
            for (uint32_t i = 0; i < 1100u; ++i)
                if (out.words[i] != 0u) (i < 1000u ? inside : past) += 1u;
            std::printf("  %s %2u groups: %4u of the 1000 written, %2u words past them\n", r.what, r.groups, inside, past);
        }
    }

    // The textbook rounding near the top of uint32_t, on the CPU.
    const uint32_t big = 0xFFFFFFFFu, local = 64u;
    std::printf("4294967295 items, 64 to a group:\n");
    std::printf("  (n + 63) / 64          = %u\n", (big + local - 1u) / local);
    std::printf("  n / 64 + (n %% 64 != 0) = %u\n", big / local + (big % local != 0u ? 1u : 0u));

    // Exceeding each limit, with the validation layer: what it says.
    {
        const Gpu gpu(true);
        const VkPhysicalDeviceLimits& l = gpu.limits;
        std::printf("with the validation layer:\n");
        {
            const Kernel k(gpu, k_count, {1u});
            const HostBuffer out(gpu, 64u);
            Taken();
            Dispatch(gpu, k, out, 0u, l.maxComputeWorkGroupCount[0] + 1u, false);   // recorded, never submitted
            std::printf("  vkCmdDispatch of %u groups (x), recorded: %s\n", l.maxComputeWorkGroupCount[0] + 1u, Taken().c_str());
        }
        {
            const Kernel k(gpu, k_sized, {l.maxComputeWorkGroupSize[0] + 1u, 1u, 1u});
            std::printf("  %s:\n    the layer: %s\n    vkCreateComputePipelines: %s\n", Text("a pipeline of %u x 1 invocations", l.maxComputeWorkGroupSize[0] + 1u).c_str(), Taken().c_str(), Code(k.created).c_str());
        }
        {
            const Kernel k(gpu, k_sized, {1u, l.maxComputeWorkGroupSize[1] + 1u, 1u});
            std::printf("  %s:\n    the layer: %s\n    vkCreateComputePipelines: %s\n", Text("a pipeline of 1 x %u invocations", l.maxComputeWorkGroupSize[1] + 1u).c_str(), Taken().c_str(), Code(k.created).c_str());
        }
        {
            const Kernel k(gpu, k_sized, {1u, 1u, l.maxComputeWorkGroupSize[2] + 1u});
            std::printf("  %s:\n    the layer: %s\n    vkCreateComputePipelines: %s\n", Text("a pipeline of 1 x 1 x %u invocations", l.maxComputeWorkGroupSize[2] + 1u).c_str(), Taken().c_str(), Code(k.created).c_str());
        }
        {
            const uint32_t x = l.maxComputeWorkGroupSize[0], y = l.maxComputeWorkGroupInvocations / x * 2u;
            const Kernel k(gpu, k_sized, {x, y, 1u});
            std::printf("  %s:\n    the layer: %s\n    vkCreateComputePipelines: %s\n", Text("a pipeline of %u x %u = %u invocations", x, y, x * y).c_str(), Taken().c_str(), Code(k.created).c_str());
        }
        {
            const Kernel k(gpu, k_shared, {l.maxComputeSharedMemorySize / 4u + 1u});
            std::printf("  %s:\n    the layer: %s\n    vkCreateComputePipelines: %s\n", Text("a pipeline of %u bytes of shared memory", l.maxComputeSharedMemorySize + 4u).c_str(), Taken().c_str(), Code(k.created).c_str());
        }
        {
            const Kernel k(gpu, k_shared, {l.maxComputeSharedMemorySize / 4u});
            std::printf("  %s:\n    the layer: %s\n    vkCreateComputePipelines: %s\n", Text("a pipeline of %u bytes of shared memory, the limit", l.maxComputeSharedMemorySize).c_str(), Taken().c_str(), Code(k.created).c_str());
        }
    }
    // A workgroup size from specialization constants, within every limit, on a device without maintenance4.
    {
        const Gpu gpu(true, false);
        const Kernel k(gpu, k_sized, {64u, 1u, 1u});
        std::printf("with the validation layer, maintenance4 not enabled:\n");
        std::printf("  a pipeline of 64 x 1 invocations, its size from local_size_x_id:\n    the layer: %s\n", Taken().c_str());
    }
    std::printf("what the specification states, as the validation layer quotes it:\n");
    for (const auto& [id, words] : g_states) std::printf("  %s:\n%s", id.c_str(), Wrap(words, 4).c_str());
    // The same pipelines without it: what the driver returns.
    {
        const Gpu gpu(false);
        const VkPhysicalDeviceLimits& l = gpu.limits;
        std::printf("without the validation layer:\n");
        {
            const Kernel k(gpu, k_sized, {l.maxComputeWorkGroupSize[0] + 1u, 1u, 1u});
            std::printf("  a pipeline of %u x 1 invocations:\n    vkCreateComputePipelines: %s\n", l.maxComputeWorkGroupSize[0] + 1u, Code(k.created).c_str());
        }
        {
            const Kernel k(gpu, k_shared, {l.maxComputeSharedMemorySize / 4u + 1u});
            std::printf("  a pipeline of %u bytes of shared memory:\n    vkCreateComputePipelines: %s\n", l.maxComputeSharedMemorySize + 4u, Code(k.created).c_str());
        }
    }
    return 0;
}
