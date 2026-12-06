// Lesson 86's measurements, in plain Vulkan with the validation layer: one workgroup of 64 builds a depth pyramid
// in shared memory from a 32 x 32 depth buffer with an occluder and a hole in it, and tests six objects against it:
// the pyramid of the farthest depths and of the nearest; the level each test reads; the comparison turned round; and
// the barriers between the levels left out; and one texel read instead of every texel at the level. Object C lies
// partly over the hole (texels 12 to 15 across, 14 to 17 down; 11 November, job D: it was 14 to 17 on both axes), and
// a sixth object, F, at texels 17 and 18 across, 14 to 16 down: all occluder at level 0, but beside the hole.
#include <vulkan/vulkan.h>
#include <shaderc/shaderc.h>

#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace
{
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


// How the pyramid is built and read. op: what a texel keeps of the four below it. level: -1 the finest level at which
// the object spans at most two texels on each axis; another number, that level for every object. barriers: 2 after
// level 0 and after every level, the last before the test; 1 after level 0 only; 0 none. flipped: an object culled
// when it is nearer.
struct Way
{
    const char* op = "max";
    int level = -1;
    int barriers = 2;
    bool flipped = false;
    bool one = false;   // one texel read, the rectangle's first, instead of every texel at the level
};

std::string Glsl(const Way& w)
{
    const std::string bar0 = w.barriers >= 1 ? "barrier();" : "";
    const std::string barL = w.barriers >= 2 ? "barrier();" : "";
    return std::string(R"(#version 450
layout(local_size_x = 64) in;
layout(set = 0, binding = 0) buffer Out { uint words[]; } o;

// A 32 x 32 depth buffer, 0 near and 1 far: an occluder at 0.3 over texels 8 to 23, with a 2 x 2 hole at 15 and 16.
float SceneDepth(uint x, uint y)
{
    const bool occluder = x >= 8u && x < 24u && y >= 8u && y < 24u;
    const bool hole = x >= 15u && x < 17u && y >= 15u && y < 17u;
    return (occluder && !hole) ? 0.3 : 1.0;
}
// Objects: a rectangle of level-0 texels (x0, y0, x1, y1, inclusive) and the object's nearest depth.
const uvec4 kRect[6] = uvec4[6](uvec4(10, 10, 13, 13), uvec4(10, 18, 13, 21), uvec4(12, 14, 15, 17),
                                uvec4(0, 0, 3, 3), uvec4(18, 10, 21, 13), uvec4(17, 14, 18, 16));
const float kDepth[6] = float[6](0.6, 0.2, 0.6, 0.9, 0.5, 0.5);

// Levels 0 to 5, 32 x 32 down to 1 x 1, one after another.
shared float d[1365];
uint Base(uint l) { uint b = 0u; for (uint k = 0u; k < l; ++k) b += (32u >> k) * (32u >> k); return b; }

void main()
{
    const uint t = gl_LocalInvocationID.x;
    for (uint i = t; i < 1024u; i += 64u) d[i] = SceneDepth(i % 32u, i / 32u);
    )") + bar0 + R"(
    for (uint l = 1u; l <= 5u; ++l)
    {
        const uint s = 32u >> l, ps = 2u * s, b = Base(l), pb = Base(l - 1u);
        for (uint i = t; i < s * s; i += 64u)
        {
            const uint x = i % s, y = i / s;
            const uint p = pb + 2u * y * ps + 2u * x;
            d[b + i] = )" + w.op + "(" + w.op + "(d[p], d[p + 1u]), " + w.op + R"((d[p + ps], d[p + ps + 1u]));
        }
        )" + barL + R"(
    }
    if (t < 6u)
    {
        const uvec4 r = kRect[t];
        uint l = )" + (w.level < 0 ? std::string("0u;\n        while (((r.z >> l) - (r.x >> l)) > 1u || ((r.w >> l) - (r.y >> l)) > 1u) ++l;")
                                 : std::to_string(w.level) + "u;") + R"(
        const uint s = 32u >> l, b = Base(l);
        float farthest = 0.0;
        uint reads = 0u;
        )" + (w.one ? std::string("farthest = d[b + (r.y >> l) * s + (r.x >> l)]; reads = 1u;\n")
                    : std::string("for (uint y = r.y >> l; y <= (r.w >> l); ++y)\n"
                                  "            for (uint x = r.x >> l; x <= (r.z >> l); ++x) { farthest = max(farthest, d[b + y * s + x]); ++reads; }\n")) + R"(
        const bool culled = )" + (w.flipped ? "kDepth[t] < farthest" : "kDepth[t] > farthest") + R"(;
        o.words[1400u + 4u * t] = culled ? 0u : 1u;
        o.words[1401u + 4u * t] = l;
        o.words[1402u + 4u * t] = reads;
        o.words[1403u + 4u * t] = uint(farthest * 1000.0 + 0.5);
    }
    barrier();   // the measurement's own: the pyramid as it ended, every invocation's writes made
    for (uint i = t; i < 1365u; i += 64u) o.words[i] = uint(d[i] * 1000.0 + 0.5);
}
)";
}

// The pyramid and the five verdicts, from one run.
struct Result
{
    std::vector<uint32_t> words;
};

std::vector<uint32_t> Run(const Way& w)
{
    Gpu gpu(Want{});
    Buf out(gpu, 1424u * 4u);
    std::memset(out.words, 0xFF, 1424u * 4u);
    Kernel k(gpu, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER}, Glsl(w).c_str());
    k.Buffer(0u, out.buffer, 0u, VK_WHOLE_SIZE);
    k.Run([](VkCommandBuffer) {});
    return std::vector<uint32_t>(out.words, out.words + 1424u);
}

const uint32_t kBase[6] = {0u, 1024u, 1280u, 1344u, 1360u, 1364u};

char Mark(uint32_t v)
{
    return v == 300u ? '#' : v == 1000u ? '.' : v == 0u ? '0' : '?';
}

// Level l of two pyramids side by side, row 0 first.
void Levels(const std::vector<uint32_t>& a, const char* an, const std::vector<uint32_t>& b, const char* bn, uint32_t l)
{
    const uint32_t s = 32u >> l;
    std::printf("    level %u, %u x %u; %s, then %s (# 0.3, . 1.0):\n", l, s, s, an, bn);
    for (uint32_t y = 0; y < s; ++y)
    {
        std::string line = "      ";
        for (uint32_t x = 0; x < s; ++x) line += Mark(a[kBase[l] + y * s + x]);
        line += "    ";
        for (uint32_t x = 0; x < s; ++x) line += Mark(b[kBase[l] + y * s + x]);
        std::printf("%s\n", line.c_str());
    }
}

void Verdicts(const std::vector<uint32_t>& w)
{
    const char* name[6] = {"A, behind the occluder", "B, in front of it", "C, partly over the hole", "D, in the open",
                           "E, behind the occluder", "F, next to the hole"};
    const double depth[6] = {0.6, 0.2, 0.6, 0.9, 0.5, 0.5};
    for (uint32_t k = 0; k < 6u; ++k)
    {
        const uint32_t* v = &w[1400u + 4u * k];
        const std::string farthest = v[3] <= 1000u ? "farthest " + std::to_string(v[3] / 100u / 10u) + "." + std::to_string(v[3] / 100u % 10u)
                                                   : std::string("no depth at all");
        std::printf("    %-23s at %.1f: level %u, %2u texels, %s: %s\n", name[k], depth[k], v[1], v[2], farthest.c_str(),
                    v[0] ? "kept" : "culled");
    }
}

// How many texels of each level above 0 differ from the right pyramid's.
void Differences(const std::vector<uint32_t>& got, const std::vector<uint32_t>& right)
{
    std::string s;
    for (uint32_t l = 0; l <= 5u; ++l)
    {
        const uint32_t n = (32u >> l) * (32u >> l);
        uint32_t diff = 0u;
        for (uint32_t i = 0; i < n; ++i) diff += got[kBase[l] + i] != right[kBase[l] + i] ? 1u : 0u;
        s += std::string(l ? ", " : "") + std::to_string(diff);
    }
    std::printf("    texels unlike the right pyramid's, levels 0 to 5: %s\n", s.c_str());
}
// Five runs with fewer barriers: the texels each gets wrong; then, for the first run that got any wrong, its levels 1
// and 2 beside the right ones, and its verdicts.
void Racing(int barriers)
{
    const size_t mark = g_ids.size();
    const std::vector<uint32_t> right = Run(Way{});
    Way w;
    w.barriers = barriers;
    std::vector<uint32_t> first;
    for (int r = 0; r < 5; ++r)
    {
        const std::vector<uint32_t> got = Run(w);
        Differences(got, right);
        if (first.empty() && !std::equal(got.begin(), got.begin() + 1365, right.begin())) first = got;
    }
    if (!first.empty())
    {
        std::printf("    the first run with texels wrong (0: a texel that read 0; ?: another value):\n");
        Levels(first, "that run", right, "the right pyramid", 1u);
        Levels(first, "that run", right, "the right pyramid", 2u);
        Verdicts(first);
    }
    Said(mark);
}
} // namespace

int main()
{
    std::printf("a 32 x 32 depth buffer: an occluder at 0.3, a 2 x 2 hole in it, the rest 1.0\n");
    Case("1. each texel the farthest of four, then the nearest:", [] {
        const size_t mark = g_ids.size();
        const std::vector<uint32_t> far = Run(Way{});
        Way n; n.op = "min";
        const std::vector<uint32_t> near = Run(n);
        Levels(far, "the farthest", near, "the nearest", 1u);
        Levels(far, "the farthest", near, "the nearest", 2u);
        Said(mark);
    }, 120u);
    Case("2. the farthest; each object at the finest level where it spans two texels or fewer:", [] {
        const size_t mark = g_ids.size(); Verdicts(Run(Way{})); Said(mark); }, 60u);
    Case("3. the nearest; the same levels:", [] {
        const size_t mark = g_ids.size(); Way w; w.op = "min"; Verdicts(Run(w)); Said(mark); }, 60u);
    Case("4. the farthest; every object at level 5, the top:", [] {
        const size_t mark = g_ids.size(); Way w; w.level = 5; Verdicts(Run(w)); Said(mark); }, 60u);
    Case("5. the farthest; every object at level 0, every texel it covers:", [] {
        const size_t mark = g_ids.size(); Way w; w.level = 0; Verdicts(Run(w)); Said(mark); }, 60u);
    Case("6. as 2, an object culled when it is nearer, not farther:", [] {
        const size_t mark = g_ids.size(); Way w; w.flipped = true; Verdicts(Run(w)); Said(mark); }, 60u);
    Case("7. as 2, the barrier after level 0 only, none after the levels above it, five runs:", [] { Racing(1); }, 180u);
    Case("8. as 2, no barrier at all, five runs:", [] { Racing(0); }, 180u);
    Case("9. as 2, one texel read, the rectangle's first, instead of every texel at the level:", [] {
        const size_t mark = g_ids.size(); Way w; w.one = true; Verdicts(Run(w)); Said(mark); }, 60u);
    return 0;
}
