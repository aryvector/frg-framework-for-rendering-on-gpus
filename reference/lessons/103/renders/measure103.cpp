// Lesson 103's measurements, in plain Vulkan with the validation layer: the three triangles of triangles.bin over a
// 32 x 32 grid, covered conservatively by a compute shader, the separating axis test of each pixel's square, as the
// lesson writes it and changed one way at a time; the GPU's own rasterizer drawing them, which tests each pixel's centre;
// and a check on the CPU by another method, each triangle clipped to each square. The course's GPU has no
// VK_EXT_conservative_rasterization: the hardware's conservative mode is not measured.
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

// ---- coverage ----
const char* kCover = R"(#version 450
layout(local_size_x = 8, local_size_y = 8) in;
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D coverage;
layout(std430, set = 0, binding = 1) readonly buffer Triangles { vec2 v[]; };

float Cross(vec2 a, vec2 b) { return a.x * b.y - a.y * b.x; }

// Whether triangle a, b, c and the square lo to hi overlap by more than an edge or a corner.
bool Overlaps(vec2 a, vec2 b, vec2 c, vec2 lo, vec2 hi)
{
#ifndef EDGES_ONLY
    if (max(max(a.x, b.x), c.x) <= lo.x || min(min(a.x, b.x), c.x) >= hi.x) return false;   // the square's x axis
    if (max(max(a.y, b.y), c.y) <= lo.y || min(min(a.y, b.y), c.y) >= hi.y) return false;   // its y axis
#endif
    const float s = sign(Cross(b - a, c - a));                                               // the winding
    const vec2 p[3] = vec2[3](a, b, c);
    for (int k = 0; k < 3; ++k)
    {
        const vec2 e0 = p[k], e1 = p[(k + 1) % 3];
        const vec2 inward = s * vec2(-(e1.y - e0.y), e1.x - e0.x);                           // toward the triangle's inside
#if defined(CENTRE)
        const vec2 q = (lo + hi) * 0.5;
        if (dot(q - e0, inward) <= 0.0) return false;
#elif defined(CENTRE_WITHIN_HALF)
        const vec2 q = (lo + hi) * 0.5;
        if (dot(q - e0, inward) / length(inward) < -0.5) return false;
#else
        const vec2 q = vec2(inward.x > 0.0 ? hi.x : lo.x, inward.y > 0.0 ? hi.y : lo.y);     // the corner furthest inward
        if (dot(q - e0, inward) <= 0.0) return false;
#endif
    }
    return true;
}

void main()
{
    const ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);
    const vec2 lo = vec2(pixel), hi = lo + 1.0;
    bool covered = false;
    for (int t = 0; t + 2 < v.length(); t += 3)
        covered = covered || Overlaps(v[t], v[t + 1], v[t + 2], lo, hi);
    imageStore(coverage, pixel, covered ? vec4(1.0) : vec4(0.0, 0.0, 0.0, 1.0));
}
)";

const char* kVert = R"(#version 450
layout(location = 0) in vec2 position;                          // in pixels of the 32 x 32 grid
void main() { gl_Position = vec4(position / 16.0 - 1.0, 0.0, 1.0); }
)";
const char* kFrag = R"(#version 450
layout(location = 0) out vec4 o;
void main() { o = vec4(1.0); }
)";

constexpr uint32_t kN = 32u;
using Picture = std::vector<uint8_t>;                             // one byte a pixel: 1 covered
std::vector<float> g_tris;                                        // triangles.bin: 9 vec2s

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

// The 32 x 32 RGBA8 image read back: a pixel is covered when its red is 255.
Picture ReadBack(const Gpu& gpu, Pool& p, const Image& image, VkImageLayout from, VkPipelineStageFlags2 stage, VkAccessFlags2 access)
{
    Buf readback(gpu, kN * kN * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
    Layout(p.cb, image.image, from, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, stage, access, VK_PIPELINE_STAGE_2_COPY_BIT,
           VK_ACCESS_2_TRANSFER_READ_BIT);
    VkBufferImageCopy c{};
    c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    c.imageExtent = {kN, kN, 1u};
    vkCmdCopyImageToBuffer(p.cb, image.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.buffer, 1u, &c);
    Barrier(p.cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
    p.Submit();
    Picture out(kN * kN);
    for (uint32_t i = 0; i < kN * kN; ++i) out[i] = static_cast<const uint8_t*>(readback.data)[i * 4u] == 255u;
    return out;
}

// The compute shader's coverage of these triangles.
Picture Compute(const std::vector<float>& tris, const std::vector<const char*>& defines)
{
    Gpu gpu;
    Buf triangles(gpu, tris.size() * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    std::memcpy(triangles.data, tris.data(), tris.size() * 4u);
    Image image(gpu, kN, kN, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    const VkDescriptorSetLayoutBinding b[2] = {{0u, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                               {1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 2u;
    li.pBindings = b;
    VkDescriptorSetLayout setLayout{};
    vkCreateDescriptorSetLayout(gpu.device, &li, nullptr, &setLayout);
    const VkDescriptorPoolSize sizes[2] = {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u}};
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpi.maxSets = 1u;
    dpi.poolSizeCount = 2u;
    dpi.pPoolSizes = sizes;
    VkDescriptorPool dpool{};
    vkCreateDescriptorPool(gpu.device, &dpi, nullptr, &dpool);
    VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dai.descriptorPool = dpool;
    dai.descriptorSetCount = 1u;
    dai.pSetLayouts = &setLayout;
    VkDescriptorSet set{};
    vkAllocateDescriptorSets(gpu.device, &dai, &set);
    const VkDescriptorImageInfo ii{VK_NULL_HANDLE, image.view, VK_IMAGE_LAYOUT_GENERAL};
    const VkDescriptorBufferInfo bi{triangles.buffer, 0u, VK_WHOLE_SIZE};
    VkWriteDescriptorSet w[2] = {{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}, {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}};
    w[0].dstSet = w[1].dstSet = set;
    w[0].dstBinding = 0u;
    w[0].descriptorCount = 1u;
    w[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
    w[0].pImageInfo = &ii;
    w[1].dstBinding = 1u;
    w[1].descriptorCount = 1u;
    w[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    w[1].pBufferInfo = &bi;
    vkUpdateDescriptorSets(gpu.device, 2u, w, 0u, nullptr);
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.setLayoutCount = 1u;
    pli.pSetLayouts = &setLayout;
    VkPipelineLayout layout{};
    vkCreatePipelineLayout(gpu.device, &pli, nullptr, &layout);
    const VkShaderModule m = Module(gpu.device, CompileWith(kCover, defines));
    VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, m, "main", nullptr};
    cpi.layout = layout;
    VkPipeline pipeline{};
    vkCreateComputePipelines(gpu.device, VK_NULL_HANDLE, 1u, &cpi, nullptr, &pipeline);
    vkDestroyShaderModule(gpu.device, m, nullptr);
    Pool p(gpu);
    Layout(p.cb, image.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_NONE, 0u,
           VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    vkCmdBindPipeline(p.cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
    vkCmdBindDescriptorSets(p.cb, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0u, 1u, &set, 0u, nullptr);
    vkCmdDispatch(p.cb, kN / 8u, kN / 8u, 1u);
    Picture out = ReadBack(gpu, p, image, VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    vkDestroyPipeline(gpu.device, pipeline, nullptr);
    vkDestroyPipelineLayout(gpu.device, layout, nullptr);
    vkDestroyDescriptorPool(gpu.device, dpool, nullptr);
    vkDestroyDescriptorSetLayout(gpu.device, setLayout, nullptr);
    return out;
}

// The GPU's rasterizer drawing these triangles, one sample a pixel: the pixels whose centre it covers.
Picture Raster(const std::vector<float>& tris)
{
    Gpu gpu;
    Buf vertices(gpu, tris.size() * 4u, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    std::memcpy(vertices.data, tris.data(), tris.size() * 4u);
    Image image(gpu, kN, kN, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    VkPipelineLayout layout{};
    vkCreatePipelineLayout(gpu.device, &pli, nullptr, &layout);
    const VkShaderModule vs = Module(gpu.device, Compile(kVert, shaderc_vertex_shader));
    const VkShaderModule fs = Module(gpu.device, Compile(kFrag, shaderc_fragment_shader));
    VkPipelineShaderStageCreateInfo stages[2] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr}};
    const VkVertexInputBindingDescription binding{0u, 8u, VK_VERTEX_INPUT_RATE_VERTEX};
    const VkVertexInputAttributeDescription attr{0u, 0u, VK_FORMAT_R32G32_SFLOAT, 0u};
    VkPipelineVertexInputStateCreateInfo vin{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vin.vertexBindingDescriptionCount = 1u;
    vin.pVertexBindingDescriptions = &binding;
    vin.vertexAttributeDescriptionCount = 1u;
    vin.pVertexAttributeDescriptions = &attr;
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    const VkViewport vp{0.0f, 0.0f, float(kN), float(kN), 0.0f, 1.0f};
    const VkRect2D sc{{0, 0}, {kN, kN}};
    VkPipelineViewportStateCreateInfo vps{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vps.viewportCount = vps.scissorCount = 1u;
    vps.pViewports = &vp;
    vps.pScissors = &sc;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo msi{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    msi.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState cba{};
    cba.colorWriteMask = 0xFu;
    VkPipelineColorBlendStateCreateInfo cbs{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cbs.attachmentCount = 1u;
    cbs.pAttachments = &cba;
    const VkFormat format = VK_FORMAT_R8G8B8A8_UNORM;
    VkPipelineRenderingCreateInfo ri{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    ri.colorAttachmentCount = 1u;
    ri.pColorAttachmentFormats = &format;
    VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &ri};
    gp.stageCount = 2u;
    gp.pStages = stages;
    gp.pVertexInputState = &vin;
    gp.pInputAssemblyState = &ia;
    gp.pViewportState = &vps;
    gp.pRasterizationState = &rs;
    gp.pMultisampleState = &msi;
    gp.pColorBlendState = &cbs;
    gp.layout = layout;
    VkPipeline pipeline{};
    vkCreateGraphicsPipelines(gpu.device, VK_NULL_HANDLE, 1u, &gp, nullptr, &pipeline);
    vkDestroyShaderModule(gpu.device, vs, nullptr);
    vkDestroyShaderModule(gpu.device, fs, nullptr);
    Pool p(gpu);
    Layout(p.cb, image.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, 0u,
           VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    ca.imageView = image.view;
    ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    ca.clearValue.color = {{0.0f, 0.0f, 0.0f, 1.0f}};
    ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo rinfo{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rinfo.renderArea = {{0, 0}, {kN, kN}};
    rinfo.layerCount = 1u;
    rinfo.colorAttachmentCount = 1u;
    rinfo.pColorAttachments = &ca;
    vkCmdBeginRendering(p.cb, &rinfo);
    vkCmdBindPipeline(p.cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    const VkDeviceSize zero = 0u;
    vkCmdBindVertexBuffers(p.cb, 0u, 1u, &vertices.buffer, &zero);
    vkCmdDraw(p.cb, uint32_t(tris.size() / 2u), 1u, 0u, 0u);
    vkCmdEndRendering(p.cb);
    Picture out = ReadBack(gpu, p, image, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                           VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    vkDestroyPipeline(gpu.device, pipeline, nullptr);
    vkDestroyPipelineLayout(gpu.device, layout, nullptr);
    return out;
}

// The other method, on the CPU in double: each triangle clipped to each square (Sutherland and Hodgman), and the
// square covered when what is left has an area.
Picture Clipped(const std::vector<float>& tris)
{
    Picture out(kN * kN, 0u);
    using P = std::pair<double, double>;
    for (size_t t = 0; t + 5 < tris.size(); t += 6)
        for (uint32_t y = 0; y < kN; ++y)
            for (uint32_t x = 0; x < kN; ++x)
            {
                std::vector<P> poly = {{tris[t], tris[t + 1]}, {tris[t + 2], tris[t + 3]}, {tris[t + 4], tris[t + 5]}};
                // Each of the square's four sides: keep what is on the square's side of it.
                for (int side = 0; side < 4; ++side)
                {
                    auto inside = [&](const P& q) {
                        return side == 0 ? q.first >= x : side == 1 ? q.first <= x + 1.0 : side == 2 ? q.second >= y : q.second <= y + 1.0;
                    };
                    auto cut = [&](const P& a, const P& b) {
                        const double at = side < 2 ? (side == 0 ? x : x + 1.0) : (side == 2 ? y : y + 1.0);
                        const double s = side < 2 ? (at - a.first) / (b.first - a.first) : (at - a.second) / (b.second - a.second);
                        return P{a.first + s * (b.first - a.first), a.second + s * (b.second - a.second)};
                    };
                    std::vector<P> next;
                    for (size_t k = 0; k < poly.size(); ++k)
                    {
                        const P& a = poly[k];
                        const P& b = poly[(k + 1) % poly.size()];
                        if (inside(b))
                        {
                            if (!inside(a)) next.push_back(cut(a, b));
                            next.push_back(b);
                        }
                        else if (inside(a))
                            next.push_back(cut(a, b));
                    }
                    poly = next;
                    if (poly.empty()) break;
                }
                double area = 0.0;
                for (size_t k = 0; k < poly.size(); ++k)
                    area += poly[k].first * poly[(k + 1) % poly.size()].second - poly[(k + 1) % poly.size()].first * poly[k].second;
                if (std::fabs(area) / 2.0 > 1e-9) out[y * kN + x] = 1u;
            }
    return out;
}

std::vector<float> Triangle(int t) { return std::vector<float>(g_tris.begin() + t * 6, g_tris.begin() + t * 6 + 6); }
int Count(const Picture& p) { return int(std::count(p.begin(), p.end(), uint8_t(1u))); }

// How many pixels each triangle covers alone, and the three together.
template <typename F>
void Counts(const char* title, F cover)
{
    const size_t mark = g_ids.size();
    const Picture all = cover(g_tris);
    std::printf("%s\n    the needle %d, the triangle %d, the spike %d; all three %d\n", title, Count(cover(Triangle(0))),
                Count(cover(Triangle(1))), Count(cover(Triangle(2))), Count(all));
    Said(mark);
}

// Against the clipping's: which pixels this rule adds, and which it misses.
void Against(const Picture& p, const Picture& truth)
{
    std::string extra, missed;
    int ne = 0, nm = 0;
    for (uint32_t i = 0; i < kN * kN; ++i)
    {
        const std::string at = "(" + std::to_string(i % kN) + ", " + std::to_string(i / kN) + ")";
        if (p[i] && !truth[i]) { ++ne; if (ne <= 4) extra += (extra.empty() ? "" : " ") + at; }
        if (!p[i] && truth[i]) { ++nm; if (nm <= 4) missed += (missed.empty() ? "" : " ") + at; }
    }
    std::printf("    against the clipping: %d extra%s%s, %d missed%s%s\n", ne, ne ? ", " : "", extra.c_str(), nm, nm ? ", " : "",
                missed.c_str());
}

// How far square (x, y) is from triangle t, in double: the nearest of each square corner to each edge, and of each
// triangle corner to the square. For a square that overlaps the triangle nothing here is meant; a touch is 0.
double Distance(const std::vector<float>& t, uint32_t x, uint32_t y)
{
    double best = 1e9;
    for (int k = 0; k < 3; ++k)
    {
        const double ax = t[2 * k], ay = t[2 * k + 1], bx = t[(2 * k + 2) % 6], by = t[(2 * k + 3) % 6];
        for (int c = 0; c < 4; ++c)
        {
            const double px = x + (c & 1), py = y + (c >> 1);
            const double ex = bx - ax, ey = by - ay;
            const double s = std::clamp(((px - ax) * ex + (py - ay) * ey) / (ex * ex + ey * ey), 0.0, 1.0);
            best = std::min(best, std::hypot(px - ax - s * ex, py - ay - s * ey));
        }
        const double dx = std::max({double(x) - ax, 0.0, ax - double(x) - 1.0});
        const double dy = std::max({double(y) - ay, 0.0, ay - double(y) - 1.0});
        best = std::min(best, std::hypot(dx, dy));
    }
    return best;
}

// The test on the CPU in double, with the square's axes or the edges alone, as the shader writes it.
bool PassesCpu(const double* t, double lx, double ly, bool box)
{
    const double hx = lx + 1.0, hy = ly + 1.0;
    if (box && (std::max({t[0], t[2], t[4]}) <= lx || std::min({t[0], t[2], t[4]}) >= hx ||
                std::max({t[1], t[3], t[5]}) <= ly || std::min({t[1], t[3], t[5]}) >= hy))
        return false;
    const double area = (t[2] - t[0]) * (t[5] - t[1]) - (t[3] - t[1]) * (t[4] - t[0]);
    const double s = area > 0.0 ? 1.0 : (area < 0.0 ? -1.0 : 0.0);
    for (int k = 0; k < 3; ++k)
    {
        const double ax = t[2 * k], ay = t[2 * k + 1], bx = t[(2 * k + 2) % 6], by = t[(2 * k + 3) % 6];
        const double nx = s * -(by - ay), ny = s * (bx - ax);
        const double qx = nx > 0.0 ? hx : lx, qy = ny > 0.0 ? hy : ly;
        if ((qx - ax) * nx + (qy - ay) * ny <= 0.0) return false;
    }
    return true;
}
} // namespace

int main(int argc, char** argv)
{
    const std::string raw = File(argv[1]);                       // triangles.bin
    if (raw.size() != 72u) return 1;
    g_tris.resize(18u);
    std::memcpy(g_tris.data(), raw.data(), 72u);
    std::printf("triangles.bin: the needle, an ordinary triangle and the spike, over a 32 x 32 grid\n");
    const Picture truth = Clipped(g_tris);
    Counts("1. each triangle clipped to each square, on the CPU:", Clipped);
    Counts("2. the separating axis test, as the lesson writes it:", [](const std::vector<float>& t) { return Compute(t, {}); });
    Against(Compute(g_tris, {}), truth);
    Counts("3. the GPU's rasterizer, one sample a pixel:", Raster);
    Against(Raster(g_tris), truth);
    Counts("4. the triangle's edges only, not the square's axes:", [](const std::vector<float>& t) { return Compute(t, {"EDGES_ONLY"}); });
    Against(Compute(g_tris, {"EDGES_ONLY"}), truth);
    {
        // Each extra square, against the triangle whose edges took it: the farthest of them from that triangle.
        static const char* const kName[3] = {"needle", "triangle", "spike"};
        double far = -1.0;
        uint32_t fx = 0u, fy = 0u;
        int ft = 0;
        for (int t = 0; t < 3; ++t)
        {
            const Picture edges = Compute(Triangle(t), {"EDGES_ONLY"}), clip = Clipped(Triangle(t));
            for (uint32_t i = 0; i < kN * kN; ++i)
                if (edges[i] && !truth[i] && !clip[i] && Distance(Triangle(t), i % kN, i / kN) > far)
                {
                    far = Distance(Triangle(t), i % kN, i / kN);
                    fx = i % kN, fy = i / kN, ft = t;
                }
        }
        std::printf("    the farthest extra from the triangle that took it: (%u, %u), %.2f from the %s\n", fx, fy, far, kName[ft]);
        // The same test on the CPU in double: with the coordinates as the floats of triangles.bin, and rounded to tenths.
        for (int rounded = 0; rounded < 2; ++rounded)
        {
            double t[18];
            for (int k = 0; k < 18; ++k) t[k] = rounded ? std::round(double(g_tris[k]) * 10.0) / 10.0 : double(g_tris[k]);
            int extra = 0;
            for (uint32_t y = 0; y < kN; ++y)
                for (uint32_t x = 0; x < kN; ++x)
                {
                    bool edges = false, both = false;
                    for (int k = 0; k < 3; ++k)
                    {
                        edges = edges || PassesCpu(t + 6 * k, x, y, false);
                        both = both || PassesCpu(t + 6 * k, x, y, true);
                    }
                    extra += edges && !both;
                }
            std::printf("    on the CPU in double, %s: %d extra\n", rounded ? "the coordinates rounded to tenths" : "the floats of triangles.bin", extra);
        }
    }
    Counts("5. the centre within half a pixel of each edge:", [](const std::vector<float>& t) { return Compute(t, {"CENTRE_WITHIN_HALF"}); });
    Against(Compute(g_tris, {"CENTRE_WITHIN_HALF"}), truth);
    Counts("6. the centre tested in the shader, not the square:", [](const std::vector<float>& t) { return Compute(t, {"CENTRE"}); });
    {
        const Picture centre = Compute(g_tris, {"CENTRE"}), raster = Raster(g_tris);
        int differ = 0;
        for (uint32_t i = 0; i < kN * kN; ++i) differ += centre[i] != raster[i];
        std::printf("    against the rasterizer's: %d pixels differ\n", differ);
    }
    // The squares RunApps checks are black: how near each triangle comes to each, in double (0: a touch, no area).
    std::printf("7. the black squares RunApps checks, and how near each triangle comes:\n");
    for (const auto& [x, y] : {std::pair<uint32_t, uint32_t>{14u, 11u}, {13u, 16u}, {4u, 18u}})
        std::printf("    (%u, %u): covered %s; the needle %.2f, the triangle %.2f, the spike %.2f\n", x, y, truth[y * kN + x] ? "yes" : "no",
                    Distance(Triangle(0), x, y), Distance(Triangle(1), x, y), Distance(Triangle(2), x, y));
    // Each picture, a row of 32 characters a pixel row, # covered: for the page's figures.
    FILE* f = std::fopen(argv[2], "w");
    const std::pair<const char*, Picture> pictures[5] = {{"clipping", truth}, {"separating axes", Compute(g_tris, {})}, {"rasterizer", Raster(g_tris)},
                                                         {"edges only", Compute(g_tris, {"EDGES_ONLY"})},
                                                         {"centre within half", Compute(g_tris, {"CENTRE_WITHIN_HALF"})}};
    for (const auto& [name, p] : pictures)
    {
        std::fprintf(f, "%s\n", name);
        for (uint32_t y = 0; y < kN; ++y)
        {
            for (uint32_t x = 0; x < kN; ++x) std::fputc(p[y * kN + x] ? '#' : '.', f);
            std::fputc('\n', f);
        }
    }
    std::fclose(f);
    return 0;
}
