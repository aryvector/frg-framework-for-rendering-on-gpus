// Lesson 95's measurements, in plain Vulkan with the validation layer: a checkered floor in perspective drawn forward in
// one pass, and drawn as a visibility buffer, triangle ids in an r32ui target, then rebuilt and shaded pixel by pixel;
// the two pictures compared; the rebuild without perspective correction, and with the id not offset by 1; the device
// made without the geometryShader feature; and the bytes each pixel costs.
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
#include <string>
#include <utility>
#include <vector>

namespace
{
bool g_geometry = true;                                          // the geometryShader feature, when the device is made
std::vector<std::string> g_ids;                                  // the layer's errors in this process, in order
std::vector<std::pair<std::string, std::string>> g_words;        // each VUID once, with the specification's words
size_t g_from = 0u;                                              // where the errors of the write being checked begin
bool g_calls = false;                                            // case 6: say at which call each report came

VKAPI_ATTR VkBool32 VKAPI_CALL OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
    {
        const std::string id = data->pMessageIdName ? data->pMessageIdName : "?";
        const std::string text = data->pMessage ? data->pMessage : "";
        if (g_calls)                                             // the message begins with its call: "vkCreateX(): ..."
        {
            std::printf("    a report, at the call %s\n", text.substr(0u, text.find("()")).c_str());
            std::fflush(stdout);
        }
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
            VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess)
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
    b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.imageMemoryBarrierCount = 1u;
    d.pImageMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cb, &d);
}

// ---- the floor: two uint32_t counts, the positions, the indices; 16 vertices and 18 triangles, read from floor.bin, beside this file ----
struct Mesh { std::vector<float> positions; std::vector<uint32_t> indices; };
Mesh ReadFloor()
{
    Mesh m;
    FILE* f = std::fopen(MEASURE95_DIR "floor.bin", "rb");
    uint32_t counts[2] = {};
    if (!f || std::fread(counts, 4u, 2u, f) != 2u) std::exit(1);
    m.positions.resize(size_t(counts[0]) * 3u);
    m.indices.resize(size_t(counts[1]) * 3u);
    if (std::fread(m.positions.data(), 4u, m.positions.size(), f) != m.positions.size()) std::exit(1);
    if (std::fread(m.indices.data(), 4u, m.indices.size(), f) != m.indices.size()) std::exit(1);
    std::fclose(f);
    return m;
}

const char* kProject = R"(
vec4 Project(vec3 p) {
  vec3 v = p - vec3(0.0, 0.6, 0.0);
  return vec4(v.x, -v.y, 0.5 * v.z, v.z);
}
vec2 FloorUV(vec3 p) { return vec2(p.x * 0.5 + 0.5, (p.z - 1.0) / 4.0); }
vec3 Checker(vec2 uv) {
    float c = mod(floor(uv.x * 8.0) + floor(uv.y * 8.0), 2.0);
    return mix(vec3(0.9, 0.85, 0.7), vec3(0.2, 0.3, 0.55), c);
}
)";
std::string Shader(const std::string& top, const std::string& body) { return "#version 450\n" + top + kProject + body; }
const std::string kVisVert = Shader("layout(location = 0) in vec3 inPos;\n", "void main() { gl_Position = Project(inPos); }\n");
std::string VisFrag(bool plusOne)
{
    return Shader("layout(location = 0) out uint id;\n", std::string("void main() { id = uint(gl_PrimitiveID)") + (plusOne ? " + 1u" : "") + "; }\n");
}
const std::string kForwardVert = Shader("layout(location = 0) in vec3 inPos;\nlayout(location = 0) out vec2 uv;\n",
                                        "void main() { gl_Position = Project(inPos); uv = FloorUV(inPos); }\n");
const std::string kForwardFrag = Shader("layout(location = 0) in vec2 uv;\nlayout(location = 0) out vec4 o;\n",
                                        "void main() { o = vec4(Checker(uv), 1.0); }\n");
const std::string kFullScreen = "#version 450\nvoid main() { gl_Position = vec4(vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2) * 2.0 - 1.0, 0.0, 1.0); }\n";
std::string Resolve(bool correct, bool minusOne)
{
    return Shader(R"(layout(set = 0, binding = 0) uniform usampler2D visBuffer;
layout(std430, set = 0, binding = 1) readonly buffer Positions { vec4 positions[]; };
layout(std430, set = 0, binding = 2) readonly buffer Indices   { uint indices[]; };
layout(location = 0) out vec4 o;
)", std::string(R"(void main() {
    const uint id = texelFetch(visBuffer, ivec2(gl_FragCoord.xy), 0).r;
    if (id == 0u) { o = vec4(0.0, 0.0, 0.0, 1.0); return; }
    const uint tri = id)") + (minusOne ? " - 1u" : "") + R"(;
    const vec2 res = vec2(textureSize(visBuffer, 0));
    vec3 p[3]; vec4 c[3]; vec2 s[3];
    for (int k = 0; k < 3; ++k) {
        p[k] = positions[indices[3u * tri + uint(k)]].xyz;
        c[k] = Project(p[k]);
        s[k] = (c[k].xy / c[k].w * 0.5 + 0.5) * res;
    }
    const vec2 e1 = s[1] - s[0], e2 = s[2] - s[0], d = gl_FragCoord.xy - s[0];
    const float den = e1.x * e2.y - e2.x * e1.y;
    const float b1 = (d.x * e2.y - e2.x * d.y) / den, b2 = (e1.x * d.y - d.x * e1.y) / den;
    vec3 w = vec3(1.0 - b1 - b2, b1, b2);
)" + (correct ? "    w /= vec3(c[0].w, c[1].w, c[2].w);\n    w /= w.x + w.y + w.z;\n" : "") + R"(    const vec3 here = w.x * p[0] + w.y * p[1] + w.z * p[2];
    o = vec4(Checker(FloorUV(here)), 1.0);
}
)");
}

VkShaderModule Make(const Gpu& gpu, const std::string& glsl, shaderc_shader_kind kind)
{
    return Module(gpu.device, Compile(glsl.c_str(), kind));
}

VkPipeline Pipeline(const Gpu& gpu, const std::string& vert, const std::string& frag, bool vertices, VkFormat format, VkPipelineLayout layout)
{
    const VkShaderModule vs = Make(gpu, vert, shaderc_vertex_shader), fs = Make(gpu, frag, shaderc_fragment_shader);
    VkPipelineShaderStageCreateInfo stages[2] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr}};
    const VkVertexInputBindingDescription binding{0u, 12u, VK_VERTEX_INPUT_RATE_VERTEX};
    const VkVertexInputAttributeDescription attr{0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u};
    VkPipelineVertexInputStateCreateInfo vin{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    if (vertices)
    {
        vin.vertexBindingDescriptionCount = 1u;
        vin.pVertexBindingDescriptions = &binding;
        vin.vertexAttributeDescriptionCount = 1u;
        vin.pVertexAttributeDescriptions = &attr;
    }
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo vps{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vps.viewportCount = vps.scissorCount = 1u;
    const VkDynamicState dyn[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    ds.dynamicStateCount = 2u;
    ds.pDynamicStates = dyn;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo msi{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    msi.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState cba{};
    cba.colorWriteMask = format == VK_FORMAT_R32_UINT ? VK_COLOR_COMPONENT_R_BIT : 0xFu;
    VkPipelineColorBlendStateCreateInfo cbs{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cbs.attachmentCount = 1u;
    cbs.pAttachments = &cba;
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
    gp.pDynamicState = &ds;
    gp.layout = layout;
    VkPipeline p{};
    vkCreateGraphicsPipelines(gpu.device, VK_NULL_HANDLE, 1u, &gp, nullptr, &p);
    vkDestroyShaderModule(gpu.device, vs, nullptr);
    vkDestroyShaderModule(gpu.device, fs, nullptr);
    return p;
}

void Begin(VkCommandBuffer cb, VkImageView view, VkPipeline p)
{
    VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    ca.imageView = view;
    ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;   // 0: no triangle, or black
    ca.clearValue.color = {{0.0f, 0.0f, 0.0f, 1.0f}};   // opaque black; for the ids only the red channel's 0 counts
    ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo rinfo{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rinfo.renderArea = {{0, 0}, {160u, 120u}};
    rinfo.layerCount = 1u;
    rinfo.colorAttachmentCount = 1u;
    rinfo.pColorAttachments = &ca;
    vkCmdBeginRendering(cb, &rinfo);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
    const VkViewport vp{0.0f, 0.0f, 160.0f, 120.0f, 0.0f, 1.0f};
    const VkRect2D sc{{0, 0}, {160u, 120u}};
    vkCmdSetViewport(cb, 0u, 1u, &vp);
    vkCmdSetScissor(cb, 0u, 1u, &sc);
}

struct Way
{
    bool forward = false;      // one pass, the floor coordinates interpolated by the rasterizer
    bool correct = true;       // the rebuild's weights corrected for perspective
    bool plusOne = true;       // the first pass writes the primitive + 1
    bool minusOne = true;      // the rebuild takes 1 off the id
};

// The frame, 160 x 120; its pixels, RGBA8.
std::vector<uint8_t> Frame(const Gpu& gpu, const Way& w)
{
    const Mesh mesh = ReadFloor();
    std::vector<float> positions4;
    for (size_t i = 0; i < mesh.positions.size(); i += 3u)
        positions4.insert(positions4.end(), {mesh.positions[i], mesh.positions[i + 1u], mesh.positions[i + 2u], 1.0f});
    Buf vb(gpu, mesh.positions.size() * 4u, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    std::memcpy(vb.data, mesh.positions.data(), mesh.positions.size() * 4u);
    Buf ib(gpu, mesh.indices.size() * 4u, VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    std::memcpy(ib.data, mesh.indices.data(), mesh.indices.size() * 4u);
    Buf pb(gpu, positions4.size() * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    std::memcpy(pb.data, positions4.data(), positions4.size() * 4u);
    Image ids(gpu, 160u, 120u, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, VK_FORMAT_R32_UINT);
    Image out(gpu, 160u, 120u, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
    Buf readback(gpu, 160u * 120u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
    VkSamplerCreateInfo si{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    si.magFilter = si.minFilter = VK_FILTER_NEAREST;
    si.addressModeU = si.addressModeV = si.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    VkSampler sampler{};
    vkCreateSampler(gpu.device, &si, nullptr, &sampler);
    const VkDescriptorSetLayoutBinding bindings[3] = {
        {0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1u, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
        {1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
        {2u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}};
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 3u;
    li.pBindings = bindings;
    VkDescriptorSetLayout setLayout{};
    vkCreateDescriptorSetLayout(gpu.device, &li, nullptr, &setLayout);
    const VkDescriptorPoolSize sizes[2] = {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1u}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u}};
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpi.maxSets = 1u;
    dpi.poolSizeCount = 2u;
    dpi.pPoolSizes = sizes;
    VkDescriptorPool pool{};
    vkCreateDescriptorPool(gpu.device, &dpi, nullptr, &pool);
    VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dai.descriptorPool = pool;
    dai.descriptorSetCount = 1u;
    dai.pSetLayouts = &setLayout;
    VkDescriptorSet set{};
    vkAllocateDescriptorSets(gpu.device, &dai, &set);
    const VkDescriptorImageInfo ii{sampler, ids.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    const VkDescriptorBufferInfo bi[2] = {{pb.buffer, 0u, VK_WHOLE_SIZE}, {ib.buffer, 0u, VK_WHOLE_SIZE}};
    VkWriteDescriptorSet wr[3]{};
    for (uint32_t k = 0; k < 3u; ++k)
    {
        wr[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        wr[k].dstSet = set;
        wr[k].dstBinding = k;
        wr[k].descriptorCount = 1u;
        wr[k].descriptorType = k == 0 ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        if (k == 0) wr[k].pImageInfo = &ii;
        else wr[k].pBufferInfo = &bi[k - 1u];
    }
    vkUpdateDescriptorSets(gpu.device, 3u, wr, 0u, nullptr);
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    VkPipelineLayout empty{}, reading{};
    vkCreatePipelineLayout(gpu.device, &pli, nullptr, &empty);
    pli.setLayoutCount = 1u;
    pli.pSetLayouts = &setLayout;
    vkCreatePipelineLayout(gpu.device, &pli, nullptr, &reading);
    std::vector<VkPipeline> pipelines;
    if (w.forward) pipelines.push_back(Pipeline(gpu, kForwardVert, kForwardFrag, true, VK_FORMAT_R8G8B8A8_UNORM, empty));
    else
    {
        pipelines.push_back(Pipeline(gpu, kVisVert, VisFrag(w.plusOne), true, VK_FORMAT_R32_UINT, empty));
        pipelines.push_back(Pipeline(gpu, kFullScreen, Resolve(w.correct, w.minusOne), false, VK_FORMAT_R8G8B8A8_UNORM, reading));
    }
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
    const VkDeviceSize zero = 0u;
    if (!w.forward)
    {
        Layout(cb, ids.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, 0u,
               VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
        Begin(cb, ids.view, pipelines[0]);
        vkCmdBindVertexBuffers(cb, 0u, 1u, &vb.buffer, &zero);
        vkCmdBindIndexBuffer(cb, ib.buffer, 0u, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cb, uint32_t(mesh.indices.size()), 1u, 0u, 0, 0u);
        vkCmdEndRendering(cb);
        Layout(cb, ids.image, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
               VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
               VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    }
    Layout(cb, out.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, 0u,
           VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    Begin(cb, out.view, pipelines.back());
    if (w.forward)
    {
        vkCmdBindVertexBuffers(cb, 0u, 1u, &vb.buffer, &zero);
        vkCmdBindIndexBuffer(cb, ib.buffer, 0u, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cb, uint32_t(mesh.indices.size()), 1u, 0u, 0, 0u);
    }
    else
    {
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, reading, 0u, 1u, &set, 0u, nullptr);
        vkCmdDraw(cb, 3u, 1u, 0u, 0u);
    }
    vkCmdEndRendering(cb);
    Layout(cb, out.image, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
           VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT,
           VK_ACCESS_2_TRANSFER_READ_BIT);
    VkBufferImageCopy region{};
    region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    region.imageExtent = {160u, 120u, 1u};
    vkCmdCopyImageToBuffer(cb, out.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.buffer, 1u, &region);
    Barrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
    vkEndCommandBuffer(cb);
    VkSubmitInfo sub{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    sub.commandBufferCount = 1u;
    sub.pCommandBuffers = &cb;
    vkQueueSubmit(gpu.queue, 1u, &sub, VK_NULL_HANDLE);
    vkQueueWaitIdle(gpu.queue);
    const auto* px = static_cast<const uint8_t*>(readback.data);
    std::vector<uint8_t> pixels(px, px + 160u * 120u * 4u);
    vkDestroyCommandPool(gpu.device, cpool, nullptr);
    for (VkPipeline p : pipelines) vkDestroyPipeline(gpu.device, p, nullptr);
    vkDestroyPipelineLayout(gpu.device, empty, nullptr);
    vkDestroyPipelineLayout(gpu.device, reading, nullptr);
    vkDestroyDescriptorPool(gpu.device, pool, nullptr);
    vkDestroyDescriptorSetLayout(gpu.device, setLayout, nullptr);
    vkDestroySampler(gpu.device, sampler, nullptr);
    return pixels;
}

bool Floor(const uint8_t* p) { return p[0] != 0u || p[1] != 0u || p[2] != 0u; }

// The frame against the forward one: floor pixels, those that differ, and of those, how many are on a checker edge (a
// neighbour of the forward pixel has another colour) or a hole (black where the forward frame has floor).
void Against(const std::vector<uint8_t>& forward, const std::vector<uint8_t>& frame)
{
    uint32_t floor = 0u, unlike = 0u, edge = 0u, holes = 0u;
    auto at = [](const std::vector<uint8_t>& f, int x, int y) { return &f[4u * (uint32_t(y) * 160u + uint32_t(x))]; };
    for (int y = 0; y < 120; ++y)
        for (int x = 0; x < 160; ++x)
        {
            const uint8_t* a = at(forward, x, y);
            const uint8_t* b = at(frame, x, y);
            floor += Floor(a) ? 1u : 0u;
            if (std::memcmp(a, b, 4u) == 0) continue;
            ++unlike;
            holes += Floor(a) && !Floor(b) ? 1u : 0u;
            bool onEdge = false;
            for (const auto [dx, dy] : {std::pair{1, 0}, std::pair{-1, 0}, std::pair{0, 1}, std::pair{0, -1}})
                if (x + dx >= 0 && x + dx < 160 && y + dy >= 0 && y + dy < 120) onEdge = onEdge || std::memcmp(a, at(forward, x + dx, y + dy), 4u) != 0;
            edge += onEdge ? 1u : 0u;
        }
    std::printf("    floor pixels %u; unlike the forward frame: %u, on a checker edge %u, holes %u\n", floor, unlike, edge, holes);
}

void Compare(const Way& w)
{
    const size_t mark = g_ids.size();
    {
        Gpu gpu;
        Way forward;
        forward.forward = true;
        Against(Frame(gpu, forward), Frame(gpu, w));
    }
    Said(mark);
}
} // namespace

int main()
{
    std::printf("a checkered floor, 16 vertices and 18 triangles, in perspective, 160 x 120;\n");
    std::printf("each frame against the floor drawn forward, in one pass\n");
    Case("1. the visibility buffer: ids + 1, rebuilt with perspective correction:", [] { Compare(Way{}); }, 60u);
    Case("2. as 1, the weights not corrected for perspective:", [] { Way w; w.correct = false; Compare(w); }, 60u);
    Case("3. as 1, the first pass writing gl_PrimitiveID, the rebuild still taking 1 off:", [] {
        Way w; w.plusOne = false; Compare(w); }, 60u);
    Case("4. as 3, the rebuild taking nothing off:", [] { Way w; w.plusOne = false; w.minusOne = false; Compare(w); }, 60u);
    Case("5. 3's frame against 4's, byte for byte:", [] {
        Gpu gpu;
        Way three, four;
        three.plusOne = four.plusOne = four.minusOne = false;
        const std::vector<uint8_t> a = Frame(gpu, three), b = Frame(gpu, four);
        uint32_t unlike = 0u;
        for (size_t k = 0; k < a.size(); k += 4u) unlike += std::memcmp(&a[k], &b[k], 4u) != 0 ? 1u : 0u;
        std::printf("    pixels unlike: %u of 19200\n", unlike);
    }, 60u);
    Case("6. the device without the geometryShader feature:", [] {
        g_geometry = false;
        g_calls = true;
        const size_t mark = g_ids.size();
        {
            Gpu gpu;
            std::printf("    making the fragment shader's module:\n");
            std::fflush(stdout);
            vkDestroyShaderModule(gpu.device, Make(gpu, VisFrag(true), shaderc_fragment_shader), nullptr);
            std::printf("    making the first pass's pipeline:\n");
            std::fflush(stdout);
            VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
            VkPipelineLayout layout{};
            vkCreatePipelineLayout(gpu.device, &pli, nullptr, &layout);
            vkDestroyPipeline(gpu.device, Pipeline(gpu, kVisVert, VisFrag(true), true, VK_FORMAT_R32_UINT, layout), nullptr);
            vkDestroyPipelineLayout(gpu.device, layout, nullptr);
        }
        Said(mark);
        g_calls = false;
    }, 60u);
    Case("7. as 1, the rebuild taking nothing off:", [] { Way w; w.minusOne = false; Compare(w); }, 60u);
    uint32_t count = 0u;                                         // which validation layer said all this
    vkEnumerateInstanceLayerProperties(&count, nullptr);
    std::vector<VkLayerProperties> layers(count);
    vkEnumerateInstanceLayerProperties(&count, layers.data());
    for (const VkLayerProperties& l : layers)
        if (std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation") == 0)
            std::printf("the validation layer: %s, %u.%u.%u\n", l.layerName, VK_API_VERSION_MAJOR(l.specVersion),
                        VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
    return 0;
}
