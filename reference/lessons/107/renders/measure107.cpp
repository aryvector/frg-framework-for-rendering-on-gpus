// Lesson 107's measurements, in plain Vulkan with the validation layer: a compute pass that checks eight draw commands a
// culling pass might have generated, the test card (card.txt, written out as bytes by make.sh), and reports each rule
// each breaks as one pixel of an 8 x 4 image; the checks as the lesson writes them and changed one way at a time; the
// report worked out on the CPU, for comparison; and the same checks with debugPrintfEXT, the layer's debug printf
// switched on, its lines as the layer delivered them, alone and with synchronization validation beside it.
#include <vulkan/vulkan.h>
#include <shaderc/shaderc.h>

#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace
{
bool g_geometry = true;                                          // the geometryShader feature, when the device is made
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
        std::string key = on.empty() ? id : id + ", on " + on;
        // A hazard says at which command, and which access came after which: "vkCmdX():  Hazard ... (usage: A,
        // prior_usage: B, ...".
        const size_t cmd = text.find("| vkCmd");
        const size_t usage = text.find("(usage: ");
        const size_t prior = text.find(", prior_usage: ");
        if (cmd != std::string::npos && usage != std::string::npos && prior != std::string::npos)
        {
            const size_t paren = text.find("()", cmd);
            const size_t comma = text.find(',', prior + 15u);
            key += ", at " + text.substr(cmd + 2u, paren - cmd - 2u) + ":\n      " + text.substr(usage + 8u, prior - usage - 8u) +
                   ",\n      after " + text.substr(prior + 15u, comma - prior - 15u);
        }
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

// A device with dynamic rendering, synchronization2 and drawIndirectCount; multiDrawIndirect and drawIndirectFirstInstance
// when asked, and the layer's synchronization validation when sync is set.
struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};

    explicit Gpu(bool multi = true, bool firstInstance = true, bool sync = false)
    {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        const char* layer = "VK_LAYER_KHRONOS_validation";
        const char* exts[2] = {VK_EXT_DEBUG_UTILS_EXTENSION_NAME, "VK_EXT_validation_features"};
        VkValidationFeatureEnableEXT syncv = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
        VkValidationFeaturesEXT vf{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT};
        vf.enabledValidationFeatureCount = 1u;
        vf.pEnabledValidationFeatures = &syncv;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pNext = sync ? &vf : nullptr;
        ici.pApplicationInfo = &app;
        ici.enabledLayerCount = 1u;
        ici.ppEnabledLayerNames = &layer;
        ici.enabledExtensionCount = sync ? 2u : 1u;
        ici.ppEnabledExtensionNames = exts;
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
        VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        v12.drawIndirectCount = VK_TRUE;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, &v12};
        v13.synchronization2 = VK_TRUE;
        v13.dynamicRendering = VK_TRUE;
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &v13};
        f2.features.multiDrawIndirect = multi ? VK_TRUE : VK_FALSE;
        f2.features.pipelineStatisticsQuery = VK_TRUE;
        f2.features.geometryShader = g_geometry ? VK_TRUE : VK_FALSE;
        f2.features.drawIndirectFirstInstance = firstInstance ? VK_TRUE : VK_FALSE;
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

// A set layout of storage buffers, one for each stage given, and its pool and set, written with the buffers.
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

struct Image
{
    const Gpu& gpu;
    VkImage image{};
    VkDeviceMemory memory{};
    VkImageView view{};
    Image(const Gpu& g, uint32_t w, uint32_t h, VkImageUsageFlags usage, VkFormat format = VK_FORMAT_R8G8B8A8_UNORM,
          VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT) : gpu(g)
    {
        VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ii.imageType = VK_IMAGE_TYPE_2D;
        ii.format = format;
        ii.extent = {w, h, 1u};
        ii.mipLevels = ii.arrayLayers = 1u;
        ii.samples = VK_SAMPLE_COUNT_1_BIT;
        ii.usage = usage;
        vkCreateImage(g.device, &ii, nullptr, &image);
        VkMemoryRequirements r;
        vkGetImageMemoryRequirements(g.device, image, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = TypeFor(g, r.memoryTypeBits, 0u);
        vkAllocateMemory(g.device, &ai, nullptr, &memory);
        vkBindImageMemory(g.device, image, memory, 0u);
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = image;
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = ii.format;
        vi.subresourceRange = {aspect, 0u, 1u, 0u, 1u};
        vkCreateImageView(g.device, &vi, nullptr, &view);
    }
    ~Image()
    {
        vkDeviceWaitIdle(gpu.device);
        vkDestroyImageView(gpu.device, view, nullptr);
        vkDestroyImage(gpu.device, image, nullptr);
        vkFreeMemory(gpu.device, memory, nullptr);
    }
    Image(const Image&) = delete;
    Image& operator=(const Image&) = delete;
};

void Layout(VkCommandBuffer cb, VkImage image, VkImageLayout from, VkImageLayout to, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
            VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess, VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT)
{
    VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    b.srcStageMask = srcStage;
    b.srcAccessMask = srcAccess;
    b.dstStageMask = dstStage;
    b.dstAccessMask = dstAccess;
    b.oldLayout = from;
    b.newLayout = to;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = image;
    b.subresourceRange = {aspect, 0u, 1u, 0u, 1u};
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.imageMemoryBarrierCount = 1u;
    d.pImageMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cb, &d);
}

std::string File(const std::string& path)
{
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) std::exit(1);
    std::string s;
    char buf[4096];
    size_t n;
    while ((n = std::fread(buf, 1u, sizeof buf, f)) > 0u) s.append(buf, n);
    std::fclose(f);
    return s;
}

// ---- the frames ----
struct Pool
{
    const Gpu& gpu;
    VkCommandPool pool{};
    VkCommandBuffer cb{};
    explicit Pool(const Gpu& g) : gpu(g)
    {
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        vkCreateCommandPool(g.device, &pci, nullptr, &pool);
        VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cai.commandPool = pool;
        cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cai.commandBufferCount = 1u;
        vkAllocateCommandBuffers(g.device, &cai, &cb);
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(cb, &begin);
    }
    void Submit()
    {
        vkEndCommandBuffer(cb);
        VkSubmitInfo sub{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        sub.commandBufferCount = 1u;
        sub.pCommandBuffers = &cb;
        vkQueueSubmit(gpu.queue, 1u, &sub, VK_NULL_HANDLE);
        vkQueueWaitIdle(gpu.queue);
    }
    ~Pool() { vkDestroyCommandPool(gpu.device, pool, nullptr); }
};

const char* kCheck = R"(#version 450
#extension GL_EXT_debug_printf : enable
layout(local_size_x = 8, local_size_y = 8) in;
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D report;
layout(std430, set = 0, binding = 1) readonly buffer Draws {
    uint commandCount; uint listSize; uint objectCount; uint pad;
    uvec4 cmd[8];                                                // vertexCount, instanceCount, firstVertex, firstInstance
    uint instances[];
};
const vec4 kFine = vec4(0.0, 0.8, 0.0, 1.0), kRange = vec4(0.9, 0.0, 0.0, 1.0);
const vec4 kOverlap = vec4(0.9, 0.8, 0.0, 1.0), kIds = vec4(0.8, 0.0, 0.8, 1.0);

bool RangeOk(uint c)
{
#ifndef EMPTY_CHECKED
    if (cmd[c].y == 0u) return true;                             // an empty draw reads nothing
#endif
#ifdef STRICT
    return cmd[c].w + cmd[c].y < listSize;
#else
    return cmd[c].w + cmd[c].y <= listSize;
#endif
}
bool Overlaps(uint a, uint b)
{
#ifndef EMPTY_OVERLAP
    if (cmd[a].y == 0u || cmd[b].y == 0u) return false;          // an empty draw draws no slot
#endif
    return cmd[a].w < cmd[b].w + cmd[b].y && cmd[b].w < cmd[a].w + cmd[a].y;
}
bool OverlapOk(uint c)
{
    for (uint o = 0u; o < commandCount; ++o)
    {
#ifdef NEIGHBOURS_ONLY
        if (o != c + 1u && o + 1u != c) continue;
#endif
        if (o != c && Overlaps(c, o)) return false;
    }
    return true;
}
bool IdsOk(uint c)
{
#ifdef IDS_TO_END
    const uint end = cmd[c].w + cmd[c].y;                        // read past the list, into the buffer's room after it
#else
    const uint end = min(cmd[c].w + cmd[c].y, listSize);         // read only inside the list
#endif
    for (uint i = cmd[c].w; i < end; ++i)
#ifdef IDS_AGAINST_LIST
        if (instances[i] >= listSize) return false;
#else
        if (instances[i] >= objectCount) return false;
#endif
    return true;
}
void main()
{
    const uvec2 p = gl_GlobalInvocationID.xy;
    if (p.x >= 8u || p.y >= 4u) return;
    const uint c = p.x;
    const bool range = RangeOk(c), overlap = OverlapOk(c), ids = IdsOk(c);
    vec4 colour = kFine;
    if (p.y == 0u) colour = range && overlap && ids ? kFine : kRange;
    if (p.y == 1u && !range) colour = kRange;
    if (p.y == 2u && !overlap) colour = kOverlap;
    if (p.y == 3u && !ids) colour = kIds;
#ifdef PRINTF
#ifdef PRINT_ALL
    debugPrintfEXT("pixel (%u, %u): range %u, overlap %u, ids %u", p.x, p.y, uint(range), uint(overlap), uint(ids));
#else
    if (p.y == 0u && !(range && overlap && ids))
        debugPrintfEXT("command %u: range %u, overlap %u, ids %u", c, uint(range), uint(overlap), uint(ids));
#endif
#endif
    imageStore(report, ivec2(p), colour);
}
)";

std::string g_draws;                                              // the test card's 240 bytes
std::vector<std::string> g_prints;                                // what debug printf delivered
std::vector<std::string> g_settings;                              // what the layer said of its own settings

VKAPI_ATTR VkBool32 VKAPI_CALL OnPrint(VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT,
                                       const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    const std::string id = data->pMessageIdName ? data->pMessageIdName : "";
    if (id.find("DEBUG-PRINTF") != std::string::npos) g_prints.push_back(data->pMessage ? data->pMessage : "");
    else if (id == "VALIDATION-SETTINGS" || id == "CURRENT-VALIDATION-ENABLED")   // what layer 1.4.357 says as the instance is made
        g_settings.push_back(data->pMessage ? data->pMessage : "");
    else if (id.find("VUID") != std::string::npos || id.find("UNASSIGNED") != std::string::npos)
        g_prints.push_back("[" + id + "] " + (data->pMessage ? std::string(data->pMessage).substr(0, 160) : std::string()));
    return VK_FALSE;
}

// The report as the shader writes it, one letter a pixel: G fine, R range or verdict, Y overlap, M ids.
std::vector<std::string> Run(const std::vector<const char*>& defines, bool printf = false, bool sync = false)
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};
    {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        const char* layer = "VK_LAYER_KHRONOS_validation";
        const char* exts[2] = {VK_EXT_DEBUG_UTILS_EXTENSION_NAME, "VK_EXT_validation_features"};
        // The messenger's create info is chained into the instance's too, so that what the layer says while the
        // instance is made reaches OnPrint and not the layer's own printing.
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                             VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT;
        mi.pfnUserCallback = OnPrint;
        const VkValidationFeatureEnableEXT enables[2] = {VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT,
                                                         VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT};
        VkValidationFeaturesEXT vf{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT, &mi};
        vf.enabledValidationFeatureCount = sync ? 2u : 1u;
        vf.pEnabledValidationFeatures = enables;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pNext = printf ? static_cast<const void*>(&vf) : static_cast<const void*>(&mi);
        ici.pApplicationInfo = &app;
        ici.enabledLayerCount = 1u;
        ici.ppEnabledLayerNames = &layer;
        ici.enabledExtensionCount = 2u;
        ici.ppEnabledExtensionNames = exts;
        if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) std::exit(1);
        mi.pNext = nullptr;
        reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"))(
            instance, &mi, nullptr, &messenger);
        uint32_t n = 1u;
        vkEnumeratePhysicalDevices(instance, &n, &physical);
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueCount = 1u;
        qi.pQueuePriorities = &priority;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        v13.synchronization2 = VK_TRUE;
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &v13};
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f2};
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        if (vkCreateDevice(physical, &di, nullptr, &device) != VK_SUCCESS) std::exit(1);
        vkGetDeviceQueue(device, 0u, 0u, &queue);
    }
    std::vector<std::string> rows(4, std::string(8, '?'));
    {
        // The few helpers of this file take a Gpu; this case makes its own instance, so it is done by hand here.
        auto type = [&](uint32_t bits, VkMemoryPropertyFlags want) {
            VkPhysicalDeviceMemoryProperties mp;
            vkGetPhysicalDeviceMemoryProperties(physical, &mp);
            for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
                if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
            return 0u;
        };
        auto buffer = [&](VkDeviceSize size, VkBufferUsageFlags usage, VkBuffer& b, VkDeviceMemory& m, void*& data) {
            VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
            bi.size = size;
            bi.usage = usage;
            vkCreateBuffer(device, &bi, nullptr, &b);
            VkMemoryRequirements r;
            vkGetBufferMemoryRequirements(device, b, &r);
            VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
            ai.allocationSize = r.size;
            ai.memoryTypeIndex = type(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
            vkAllocateMemory(device, &ai, nullptr, &m);
            vkBindBufferMemory(device, b, m, 0u);
            vkMapMemory(device, m, 0u, VK_WHOLE_SIZE, 0u, &data);
        };
        VkBuffer draws{}, readback{};
        VkDeviceMemory drawsMem{}, readMem{};
        void* drawsData = nullptr;
        void* readData = nullptr;
        buffer(g_draws.size(), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, draws, drawsMem, drawsData);
        std::memcpy(drawsData, g_draws.data(), g_draws.size());
        buffer(8u * 4u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, readback, readMem, readData);
        VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ii.imageType = VK_IMAGE_TYPE_2D;
        ii.format = VK_FORMAT_R8G8B8A8_UNORM;
        ii.extent = {8u, 4u, 1u};
        ii.mipLevels = ii.arrayLayers = 1u;
        ii.samples = VK_SAMPLE_COUNT_1_BIT;
        ii.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        VkImage image{};
        vkCreateImage(device, &ii, nullptr, &image);
        VkMemoryRequirements ir;
        vkGetImageMemoryRequirements(device, image, &ir);
        VkMemoryAllocateInfo iai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        iai.allocationSize = ir.size;
        iai.memoryTypeIndex = type(ir.memoryTypeBits, 0u);
        VkDeviceMemory imageMem{};
        vkAllocateMemory(device, &iai, nullptr, &imageMem);
        vkBindImageMemory(device, image, imageMem, 0u);
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = image;
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = ii.format;
        vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        VkImageView view{};
        vkCreateImageView(device, &vi, nullptr, &view);
        const VkDescriptorSetLayoutBinding b[2] = {{0u, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                                   {1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
        VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        li.bindingCount = 2u;
        li.pBindings = b;
        VkDescriptorSetLayout setLayout{};
        vkCreateDescriptorSetLayout(device, &li, nullptr, &setLayout);
        const VkDescriptorPoolSize sizes[2] = {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u}};
        VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        dpi.maxSets = 1u;
        dpi.poolSizeCount = 2u;
        dpi.pPoolSizes = sizes;
        VkDescriptorPool dpool{};
        vkCreateDescriptorPool(device, &dpi, nullptr, &dpool);
        VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        dai.descriptorPool = dpool;
        dai.descriptorSetCount = 1u;
        dai.pSetLayouts = &setLayout;
        VkDescriptorSet set{};
        vkAllocateDescriptorSets(device, &dai, &set);
        const VkDescriptorImageInfo dii{VK_NULL_HANDLE, view, VK_IMAGE_LAYOUT_GENERAL};
        const VkDescriptorBufferInfo dbi{draws, 0u, VK_WHOLE_SIZE};
        VkWriteDescriptorSet w[2] = {{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}, {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}};
        w[0].dstSet = w[1].dstSet = set;
        w[0].dstBinding = 0u;
        w[0].descriptorCount = 1u;
        w[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        w[0].pImageInfo = &dii;
        w[1].dstBinding = 1u;
        w[1].descriptorCount = 1u;
        w[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        w[1].pBufferInfo = &dbi;
        vkUpdateDescriptorSets(device, 2u, w, 0u, nullptr);
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pli.setLayoutCount = 1u;
        pli.pSetLayouts = &setLayout;
        VkPipelineLayout layout{};
        vkCreatePipelineLayout(device, &pli, nullptr, &layout);
        std::vector<const char*> d = defines;
        if (printf) d.push_back("PRINTF");
        const std::vector<uint32_t> words = CompileWith(kCheck, d);
        VkShaderModuleCreateInfo mci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        mci.codeSize = words.size() * 4u;
        mci.pCode = words.data();
        VkShaderModule m{};
        vkCreateShaderModule(device, &mci, nullptr, &m);
        VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, m, "main", nullptr};
        cpi.layout = layout;
        VkPipeline pipeline{};
        vkCreateComputePipelines(device, VK_NULL_HANDLE, 1u, &cpi, nullptr, &pipeline);
        vkDestroyShaderModule(device, m, nullptr);
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        VkCommandPool cpool{};
        vkCreateCommandPool(device, &pci, nullptr, &cpool);
        VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cai.commandPool = cpool;
        cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cai.commandBufferCount = 1u;
        VkCommandBuffer cb{};
        vkAllocateCommandBuffers(device, &cai, &cb);
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(cb, &begin);
        Layout(cb, image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_NONE, 0u, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
               VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0u, 1u, &set, 0u, nullptr);
        vkCmdDispatch(cb, 1u, 1u, 1u);
        Layout(cb, image, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
               VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        copy.imageExtent = {8u, 4u, 1u};
        vkCmdCopyImageToBuffer(cb, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback, 1u, &copy);
        Barrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
        vkEndCommandBuffer(cb);
        VkSubmitInfo sub{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        sub.commandBufferCount = 1u;
        sub.pCommandBuffers = &cb;
        vkQueueSubmit(queue, 1u, &sub, VK_NULL_HANDLE);
        vkQueueWaitIdle(queue);
        const auto* px = static_cast<const uint8_t*>(readData);
        for (uint32_t y = 0; y < 4u; ++y)
            for (uint32_t x = 0; x < 8u; ++x)
            {
                const uint8_t* c = px + (y * 8u + x) * 4u;
                rows[y][x] = c[0] == 0 && c[1] == 204 && c[2] == 0 ? 'G' : c[0] == 230 && c[1] == 0 && c[2] == 0 ? 'R'
                           : c[0] == 230 && c[1] == 204 && c[2] == 0 ? 'Y' : c[0] == 204 && c[1] == 0 && c[2] == 204 ? 'M' : '?';
            }
        vkDestroyCommandPool(device, cpool, nullptr);
        vkDestroyPipeline(device, pipeline, nullptr);
        vkDestroyPipelineLayout(device, layout, nullptr);
        vkDestroyDescriptorPool(device, dpool, nullptr);
        vkDestroyDescriptorSetLayout(device, setLayout, nullptr);
        vkDestroyImageView(device, view, nullptr);
        vkDestroyImage(device, image, nullptr);
        vkFreeMemory(device, imageMem, nullptr);
        vkDestroyBuffer(device, draws, nullptr);
        vkFreeMemory(device, drawsMem, nullptr);
        vkDestroyBuffer(device, readback, nullptr);
        vkFreeMemory(device, readMem, nullptr);
    }
    vkDestroyDevice(device, nullptr);
    reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"))(instance, messenger,
                                                                                                                              nullptr);
    vkDestroyInstance(instance, nullptr);
    return rows;
}

void Show(const char* title, const std::vector<std::string>& rows)
{
    std::printf("%s\n", title);
    const char* names[4] = {"verdict", "range", "overlap", "ids"};
    for (int y = 0; y < 4; ++y) std::printf("    %-8s %s\n", names[y], rows[size_t(y)].c_str());
}

// The rules worked out on the CPU from the test card, for comparison.
std::vector<std::string> OnCpu()
{
    uint32_t h[4];
    std::memcpy(h, g_draws.data(), 16u);
    uint32_t cmd[8][4];
    std::memcpy(cmd, g_draws.data() + 16, sizeof cmd);
    std::vector<uint32_t> list(h[1]);
    std::memcpy(list.data(), g_draws.data() + 16 + sizeof cmd, list.size() * 4u);
    std::vector<std::string> rows(4, std::string(8, 'G'));
    for (uint32_t c = 0; c < 8u; ++c)
    {
        const uint32_t n = cmd[c][1], first = cmd[c][3];
        const bool range = n == 0u || first + n <= h[1];
        bool overlap = true;
        for (uint32_t o = 0; o < 8u; ++o)
            if (o != c && n && cmd[o][1] && first < cmd[o][3] + cmd[o][1] && cmd[o][3] < first + n) overlap = false;
        bool ids = true;
        for (uint32_t i = first; i < std::min(first + n, h[1]); ++i) ids = ids && list[i] < h[2];
        rows[0][c] = range && overlap && ids ? 'G' : 'R';
        if (!range) rows[1][c] = 'R';
        if (!overlap) rows[2][c] = 'Y';
        if (!ids) rows[3][c] = 'M';
    }
    return rows;
}
} // namespace

int main(int argc, char** argv)
{
    g_draws = File(argv[1]);
    std::printf("the test card: 8 commands, a list of 20 instances in room for 24, 64 objects\n");
    std::printf("a column a command; G fine, R range or verdict, Y overlap, M ids\n");
    Show("worked out on the CPU:", OnCpu());
    Show("1. the checks as the lesson writes them:", Run({}));
    Show("2. the range's end compared with <:", Run({"STRICT"}));
    Show("3. an empty draw's range checked too:", Run({"EMPTY_CHECKED"}));
    Show("4. each command compared with its neighbours only:", Run({"NEIGHBOURS_ONLY"}));
    Show("5. the ids compared with the list's size, 20:", Run({"IDS_AGAINST_LIST"}));
    Show("6. an empty draw's overlap tested too:", Run({"EMPTY_OVERLAP"}));
    Show("7. the ids read to the range's end, past the list:", Run({"IDS_TO_END"}));
    // Each message as the layer gave it, a line of it a line here.
    const auto lines = [](const std::string& text, const char* indent) {
        size_t from = 0u;
        while (from < text.size())
        {
            size_t to = text.find('\n', from);
            if (to == std::string::npos) to = text.size();
            if (to > from) std::printf("%s%s\n", indent, text.substr(from, to - from).c_str());
            from = to + 1u;
        }
    };
    g_prints.clear();
    g_settings.clear();
    (void)Run({}, true);
    std::printf("8. debugPrintfEXT for each failing command, the layer's debug printf on: %zu messages\n", g_prints.size());
    std::printf("    the layer, as the instance is made:\n");
    for (const std::string& p : g_settings) lines(p, "        ");
    std::printf("    the layer, at the submit:\n");
    for (const std::string& p : g_prints) lines(p, "        ");
    g_prints.clear();
    g_settings.clear();
    (void)Run({}, true, true);
    std::printf("9. as 8, with synchronization validation asked for beside it: %zu messages\n", g_prints.size());
    std::printf("    the layer, as the instance is made:\n");
    for (const std::string& p : g_settings) lines(p, "        ");
    g_prints.clear();
    g_settings.clear();
    (void)Run({"PRINT_ALL"}, true);
    size_t pixels = 0u;
    for (const std::string& p : g_prints) pixels += p.find("pixel (") != std::string::npos ? 1u : 0u;
    std::printf("10. as 8, a line for every pixel of the report, 32 of them: %zu messages, %zu of them a pixel's\n", g_prints.size(), pixels);
    std::printf("    the layer's last message:\n");
    if (!g_prints.empty()) lines(g_prints.back(), "        ");
    return 0;
}
