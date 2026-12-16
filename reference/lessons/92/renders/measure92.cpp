// Lesson 92's measurements, in plain Vulkan with VK_EXT_mesh_shader and the validation layer: a grid of 8192
// triangles, in row order and in 7 x 7 tiles, cut into meshlets of 64 vertices and 124 triangles; what the cut costs,
// counted; and the grid drawn by a classic pipeline and by a mesh pipeline, the two pictures compared byte for byte, and
// what the pipeline statistics counted for each. Last, the device and the validation layer's version it ran on.
// Each case runs in a child process (childprobe.hpp, beside this file), so that a case that crashes or hangs ends
// only itself, and says so.
#include <vulkan/vulkan.h>
#include "childprobe.hpp"
#include <shaderc/shaderc.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>
#include <cmath>
#include <set>
#include <unordered_map>

namespace
{
bool g_layer = true;                                             // the validation layer on; case 4 runs once without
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
            if (key.size() > 70u) std::printf("    the layer:\n      %s\n", key.c_str());
            else std::printf("    the layer: %s\n", key.c_str());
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


// A device with mesh shaders (task shaders too), dynamic rendering and synchronization2; maintenance4 when asked.
struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};
    PFN_vkCmdDrawMeshTasksEXT draw{};
    explicit Gpu(bool maintenance4 = true)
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
        VkPhysicalDeviceMeshShaderFeaturesEXT mesh{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT};
        mesh.meshShader = VK_TRUE;
        mesh.taskShader = VK_TRUE;
        mesh.meshShaderQueries = VK_TRUE;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, &mesh};
        v13.synchronization2 = VK_TRUE;
        v13.dynamicRendering = VK_TRUE;
        v13.maintenance4 = maintenance4 ? VK_TRUE : VK_FALSE;
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &v13};
        f2.features.pipelineStatisticsQuery = VK_TRUE;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f2};
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        const char* meshExt = VK_EXT_MESH_SHADER_EXTENSION_NAME;
        di.enabledExtensionCount = 1u;
        di.ppEnabledExtensionNames = &meshExt;
        if (vkCreateDevice(physical, &di, nullptr, &device) != VK_SUCCESS) std::exit(1);
        vkGetDeviceQueue(device, 0u, 0u, &queue);
        draw = reinterpret_cast<PFN_vkCmdDrawMeshTasksEXT>(vkGetDeviceProcAddr(device, "vkCmdDrawMeshTasksEXT"));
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
bool g_caseFailed = false;   // a case that ended any other way than exit 0: main then returns 1, so make.py fails
template <typename Body>
void Case(const char* title, Body body, unsigned seconds = 10u)
{
    std::printf("%s\n", title);
    std::fflush(stdout);
    const childprobe::Ended e = childprobe::Run([&] { body(); }, seconds, title);
    if (e.hung || e.crashed || e.missed || e.code != 0) g_caseFailed = true;
    if (!e.hung && !e.crashed && !e.missed && e.code != 0)
        std::printf("    the process ended with exit code %d: this case measured nothing\n", int(e.code));
    if (e.hung || e.crashed || e.missed) std::printf("    the process %s\n", childprobe::How(e).c_str());
}


uint32_t TypeFor(const Gpu& gpu, uint32_t bits, VkMemoryPropertyFlags want)
{
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(gpu.physical, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
        if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
    return 0u;
}


// GLSL to SPIR-V for a Vulkan version: 13 or 12.
std::vector<uint32_t> Compile(const std::string& glsl, shaderc_shader_kind kind, int vulkan = 13, bool* ok = nullptr)
{
    shaderc_compiler_t c = shaderc_compiler_initialize();
    shaderc_compile_options_t o = shaderc_compile_options_initialize();
    shaderc_compile_options_set_target_env(o, shaderc_target_env_vulkan, vulkan == 13 ? shaderc_env_version_vulkan_1_3 : shaderc_env_version_vulkan_1_2);
    shaderc_compilation_result_t r = shaderc_compile_into_spv(c, glsl.c_str(), glsl.size(), kind, "s.glsl", "main", o);
    std::vector<uint32_t> words;
    const bool good = shaderc_result_get_compilation_status(r) == shaderc_compilation_status_success;
    if (!good)
    {
        std::string e = shaderc_result_get_error_message(r);
        while (!e.empty() && e.back() == '\n') e.pop_back();
        const size_t nl = e.find('\n');
        std::string first = nl == std::string::npos ? e : e.substr(0, nl);
        const size_t error = first.find("error: ");
        if (error != std::string::npos) first = first.substr(error + 7u);
        std::printf("    the compiler:\n");
        std::string line;
        size_t pos = 0u;
        while (pos < first.size())   // wrapped at 80 columns
        {
            size_t space = first.find(' ', pos);
            if (space == std::string::npos) space = first.size();
            const std::string word = first.substr(pos, space - pos);
            if (!line.empty() && 6u + line.size() + 1u + word.size() > 80u) { std::printf("      %s\n", line.c_str()); line.clear(); }
            line += (line.empty() ? "" : " ") + word;
            pos = space + 1u;
        }
        if (!line.empty()) std::printf("      %s\n", line.c_str());
    }
    else
    {
        const auto* w = reinterpret_cast<const uint32_t*>(shaderc_result_get_bytes(r));
        words.assign(w, w + shaderc_result_get_length(r) / 4u);
    }
    if (ok) *ok = good;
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


// ---- the grid: (n + 1) x (n + 1) vertices over -0.9 to 0.9, n x n quads, two triangles each ----
struct Grid { std::vector<float> positions; std::vector<uint32_t> indices; };
Grid MakeGrid(bool tiled, uint32_t n = 64u)
{
    Grid g;
    for (uint32_t y = 0; y <= n; ++y)
        for (uint32_t x = 0; x <= n; ++x)
            g.positions.insert(g.positions.end(), {-0.9f + 1.8f * float(x) / float(n), -0.9f + 1.8f * float(y) / float(n), 0.0f, 1.0f});
    auto quad = [&](uint32_t x, uint32_t y) {
        const uint32_t a = y * (n + 1u) + x, b = a + 1u, c = a + n + 1u, d = c + 1u;
        g.indices.insert(g.indices.end(), {a, c, b, b, c, d});
    };
    if (!tiled)
        for (uint32_t y = 0; y < n; ++y)
            for (uint32_t x = 0; x < n; ++x) quad(x, y);
    else
        for (uint32_t ty = 0; ty < 64u; ty += 7u)   // 7 x 7 quads: 8 x 8 = 64 vertices, 98 triangles
            for (uint32_t tx = 0; tx < 64u; tx += 7u)
                for (uint32_t y = ty; y < std::min(ty + 7u, 64u); ++y)
                    for (uint32_t x = tx; x < std::min(tx + 7u, 64u); ++x) quad(x, y);
    return g;
}

// ---- the cut, as the course's Lesson 91 makes it ----
struct Cut
{
    std::vector<uint32_t> meshlets;   // four uints a meshlet, then four floats of cone (0): 8 words
    std::vector<uint32_t> vertices;
    std::vector<uint32_t> triangles;  // three local indices a triangle, in bits 0-7, 8-15, 16-23
    uint32_t count = 0u, emitted = 0u, unique = 0u, triangleCount = 0u;
    uint64_t lanes = 0u;
};
Cut MakeCut(const std::vector<uint32_t>& idx, uint32_t maxV, uint32_t maxT)
{
    Cut c;
    std::unordered_map<uint32_t, uint32_t> local;
    uint32_t vOff = 0u, vCnt = 0u, tOff = 0u, tCnt = 0u;
    auto close = [&] {
        if (tCnt == 0u) return;
        c.meshlets.insert(c.meshlets.end(), {vOff, vCnt, tOff, tCnt, 0u, 0u, 0u, 0u});
        ++c.count;
        c.emitted += vCnt;
        c.triangleCount += tCnt;
        for (uint32_t left = vCnt; left > 0u; left -= std::min(left, 32u)) c.lanes += 32u;   // a pass of 32 lanes each
        vOff = uint32_t(c.vertices.size());
        tOff = uint32_t(c.triangles.size());
        vCnt = tCnt = 0u;
        local.clear();
    };
    for (size_t t = 0; t + 2 < idx.size(); t += 3)
    {
        uint32_t fresh = 0u;
        for (int k = 0; k < 3; ++k)
        {
            bool held = local.count(idx[t + k]) > 0u;
            for (int j = 0; j < k; ++j) held = held || idx[t + j] == idx[t + k];
            fresh += held ? 0u : 1u;
        }
        if (vCnt + fresh > maxV || tCnt + 1u > maxT) close();
        uint32_t packed = 0u;
        for (int k = 0; k < 3; ++k)
        {
            auto f = local.find(idx[t + k]);
            uint32_t li;
            if (f != local.end()) li = f->second;
            else { li = vCnt++; local.emplace(idx[t + k], li); c.vertices.push_back(idx[t + k]); }
            packed |= li << (8u * uint32_t(k));
        }
        c.triangles.push_back(packed);
        ++tCnt;
    }
    close();
    c.unique = uint32_t(std::set<uint32_t>(c.vertices.begin(), c.vertices.end()).size());
    return c;
}

// ---- drawing: a 128 x 128 target, a pipeline and its record; the pixels, and the statistics ----
struct Buf
{
    const Gpu& gpu;
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    Buf(const Gpu& g, const void* data, VkDeviceSize bytes, VkBufferUsageFlags usage) : gpu(g)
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
        void* p = nullptr;
        vkMapMemory(g.device, memory, 0u, VK_WHOLE_SIZE, 0u, &p);
        if (data) std::memcpy(p, data, bytes);
        vkUnmapMemory(g.device, memory);
    }
    ~Buf()
    {
        vkDestroyBuffer(gpu.device, buffer, nullptr);
        vkFreeMemory(gpu.device, memory, nullptr);
    }
    Buf(const Buf&) = delete;
    Buf& operator=(const Buf&) = delete;
};

const char* kVert = R"(#version 450
layout(location = 0) in vec4 inPos;
layout(location = 0) out vec3 vColour;
void main()
{
    gl_Position = vec4(inPos.xy, 0.5, 1.0);
    vColour = vec3(inPos.xy * 0.5 + 0.5, 0.5 + 0.5 * sin(12.0 * inPos.x) * cos(12.0 * inPos.y));
}
)";
const char* kVertLinear = R"(#version 450
layout(location = 0) in vec4 inPos;
layout(location = 0) out vec3 vColour;
void main()
{
    gl_Position = vec4(inPos.xy, 0.5, 1.0);
    vColour = vec3(inPos.xy * 0.5 + 0.5, 0.5);
}
)";
const char* kFrag = R"(#version 450
layout(location = 0) in vec3 vColour;
layout(location = 0) out vec4 o;
void main() { o = vec4(vColour, 1.0); }
)";
std::string MeshGlsl(uint32_t threads)
{
    const std::string t = std::to_string(threads);
    return R"(#version 460
#extension GL_EXT_mesh_shader : require
layout(local_size_x = )" + t + R"() in;
layout(triangles, max_vertices = 64, max_primitives = 124) out;
struct MeshletGpu { uint vertexOffset; uint vertexCount; uint triangleOffset; uint triangleCount; vec4 cone; };
layout(std430, set = 0, binding = 0) readonly buffer Meshlets  { MeshletGpu meshlets[]; };
layout(std430, set = 0, binding = 1) readonly buffer Positions { vec4 positions[]; };
layout(std430, set = 0, binding = 2) readonly buffer MVerts    { uint meshletVertices[]; };
layout(std430, set = 0, binding = 3) readonly buffer MTris     { uint meshletTriangles[]; };
layout(location = 0) out vec3 vColour[];
void main()
{
    const uint id = gl_WorkGroupID.x + gl_WorkGroupID.y * gl_NumWorkGroups.x;
    if (id >= uint(meshlets.length())) { SetMeshOutputsEXT(0u, 0u); return; }
    const MeshletGpu m = meshlets[id];
    SetMeshOutputsEXT(m.vertexCount, m.triangleCount);
    for (uint v = gl_LocalInvocationIndex; v < m.vertexCount; v += )" + t + R"(u)
    {
        const vec2 p = positions[meshletVertices[m.vertexOffset + v]].xy;
        gl_MeshVerticesEXT[v].gl_Position = vec4(p, 0.5, 1.0);
        vColour[v] = vec3(p * 0.5 + 0.5, 0.5 + 0.5 * sin(12.0 * p.x) * cos(12.0 * p.y));
    }
    for (uint i = gl_LocalInvocationIndex; i < m.triangleCount; i += )" + t + R"(u)
    {
        const uint packed = meshletTriangles[m.triangleOffset + i];
        gl_PrimitiveTriangleIndicesEXT[i] = uvec3(packed & 0xFFu, (packed >> 8u) & 0xFFu, (packed >> 16u) & 0xFFu);
    }
}
)";
}

struct Drawn
{
    std::vector<uint8_t> pixels;
    std::vector<uint64_t> stats;
};

template <typename Record>
// With meshPrimitives, a second query around the draw, VK_QUERY_TYPE_MESH_PRIMITIVES_GENERATED_EXT, its count after the
// statistics: a pipeline-statistics query that counts clipping must not be active during a mesh draw
// (VUID-vkCmdDrawMeshTasksEXT-pipelineStatistics-07076), so the mesh draw's triangles are counted by this one.
Drawn Render(const Gpu& gpu, VkPipeline pipeline, VkQueryPipelineStatisticFlags flags, uint32_t statCount, bool meshPrimitives,
             Record record)
{
    Drawn out;
    VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ii.imageType = VK_IMAGE_TYPE_2D;
    ii.format = VK_FORMAT_R8G8B8A8_UNORM;
    ii.extent = {128u, 128u, 1u};
    ii.mipLevels = ii.arrayLayers = 1u;
    ii.samples = VK_SAMPLE_COUNT_1_BIT;
    ii.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    VkImage image{};
    vkCreateImage(gpu.device, &ii, nullptr, &image);
    VkMemoryRequirements r;
    vkGetImageMemoryRequirements(gpu.device, image, &r);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = r.size;
    ai.memoryTypeIndex = TypeFor(gpu, r.memoryTypeBits, 0u);
    VkDeviceMemory im{};
    vkAllocateMemory(gpu.device, &ai, nullptr, &im);
    vkBindImageMemory(gpu.device, image, im, 0u);
    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = image;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = ii.format;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    VkImageView view{};
    vkCreateImageView(gpu.device, &vi, nullptr, &view);
    Buf readback(gpu, nullptr, 128u * 128u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
    VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
    qi.queryType = VK_QUERY_TYPE_PIPELINE_STATISTICS;
    qi.queryCount = 1u;
    qi.pipelineStatistics = flags;
    VkQueryPool queries{};
    vkCreateQueryPool(gpu.device, &qi, nullptr, &queries);
    VkQueryPool generated{};
    if (meshPrimitives)
    {
        VkQueryPoolCreateInfo gi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        gi.queryType = VK_QUERY_TYPE_MESH_PRIMITIVES_GENERATED_EXT;
        gi.queryCount = 1u;
        vkCreateQueryPool(gpu.device, &gi, nullptr, &generated);
    }
    VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    VkCommandPool pool{};
    vkCreateCommandPool(gpu.device, &pci, nullptr, &pool);
    VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cai.commandPool = pool;
    cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cai.commandBufferCount = 1u;
    VkCommandBuffer cb{};
    vkAllocateCommandBuffers(gpu.device, &cai, &cb);
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    vkBeginCommandBuffer(cb, &begin);
    vkCmdResetQueryPool(cb, queries, 0u, 1u);
    if (meshPrimitives) vkCmdResetQueryPool(cb, generated, 0u, 1u);
    VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    b.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    b.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    b.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = image;
    b.subresourceRange = vi.subresourceRange;
    VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dep.imageMemoryBarrierCount = 1u;
    dep.pImageMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cb, &dep);
    VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    ca.imageView = view;
    ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo rinfo{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rinfo.renderArea = {{0, 0}, {128u, 128u}};
    rinfo.layerCount = 1u;
    rinfo.colorAttachmentCount = 1u;
    rinfo.pColorAttachments = &ca;
    vkCmdBeginRendering(cb, &rinfo);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    vkCmdBeginQuery(cb, queries, 0u, 0u);
    if (meshPrimitives) vkCmdBeginQuery(cb, generated, 0u, 0u);
    record(cb);
    if (meshPrimitives) vkCmdEndQuery(cb, generated, 0u);
    vkCmdEndQuery(cb, queries, 0u);
    vkCmdEndRendering(cb);
    b.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    b.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    b.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
    b.dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
    b.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    vkCmdPipelineBarrier2(cb, &dep);
    VkBufferImageCopy region{};
    region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    region.imageExtent = {128u, 128u, 1u};
    vkCmdCopyImageToBuffer(cb, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.buffer, 1u, &region);
    VkMemoryBarrier2 host{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    host.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
    host.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    host.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
    host.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
    VkDependencyInfo d3{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d3.memoryBarrierCount = 1u;
    d3.pMemoryBarriers = &host;
    vkCmdPipelineBarrier2(cb, &d3);
    vkEndCommandBuffer(cb);
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1u;
    si.pCommandBuffers = &cb;
    vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
    vkQueueWaitIdle(gpu.queue);
    out.stats.resize(statCount);
    vkGetQueryPoolResults(gpu.device, queries, 0u, 1u, statCount * 8u, out.stats.data(), 8u, VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
    if (meshPrimitives)
    {
        uint64_t made = 0u;
        vkGetQueryPoolResults(gpu.device, generated, 0u, 1u, 8u, &made, 8u, VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
        out.stats.push_back(made);
        vkDestroyQueryPool(gpu.device, generated, nullptr);
    }
    void* p = nullptr;
    vkMapMemory(gpu.device, readback.memory, 0u, VK_WHOLE_SIZE, 0u, &p);
    out.pixels.assign(static_cast<uint8_t*>(p), static_cast<uint8_t*>(p) + 128u * 128u * 4u);
    vkUnmapMemory(gpu.device, readback.memory);
    vkDestroyCommandPool(gpu.device, pool, nullptr);
    vkDestroyQueryPool(gpu.device, queries, nullptr);
    vkDestroyImageView(gpu.device, view, nullptr);
    vkDestroyImage(gpu.device, image, nullptr);
    vkFreeMemory(gpu.device, im, nullptr);
    return out;
}

// The state every pipeline here shares; stages and vertex input vary.
VkPipeline Pipeline(const Gpu& gpu, const std::vector<VkPipelineShaderStageCreateInfo>& stages, const VkPipelineVertexInputStateCreateInfo* vin,
                    VkPipelineLayout layout)
{
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkViewport vp{0.0f, 0.0f, 128.0f, 128.0f, 0.0f, 1.0f};
    VkRect2D sc{{0, 0}, {128u, 128u}};
    VkPipelineViewportStateCreateInfo vps{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vps.viewportCount = 1u;
    vps.pViewports = &vp;
    vps.scissorCount = 1u;
    vps.pScissors = &sc;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo msi{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    msi.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState cba{};
    cba.colorWriteMask = 0xFu;
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cb.attachmentCount = 1u;
    cb.pAttachments = &cba;
    const VkFormat format = VK_FORMAT_R8G8B8A8_UNORM;
    VkPipelineRenderingCreateInfo ri{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    ri.colorAttachmentCount = 1u;
    ri.pColorAttachmentFormats = &format;
    VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &ri};
    gp.stageCount = uint32_t(stages.size());
    gp.pStages = stages.data();
    gp.pVertexInputState = vin;
    gp.pInputAssemblyState = vin ? &ia : nullptr;
    gp.pViewportState = &vps;
    gp.pRasterizationState = &rs;
    gp.pMultisampleState = &msi;
    gp.pColorBlendState = &cb;
    gp.layout = layout;
    VkPipeline p{};
    vkCreateGraphicsPipelines(gpu.device, VK_NULL_HANDLE, 1u, &gp, nullptr, &p);
    return p;
}

Drawn Classic(const Gpu& gpu, const Grid& g, const char* vert = kVert)
{
    Buf vb(gpu, g.positions.data(), g.positions.size() * 4u, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    Buf ib(gpu, g.indices.data(), g.indices.size() * 4u, VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    VkPipelineLayout layout{};
    vkCreatePipelineLayout(gpu.device, &pli, nullptr, &layout);
    const VkShaderModule vs = Module(gpu.device, Compile(vert, shaderc_vertex_shader));
    const VkShaderModule fs = Module(gpu.device, Compile(kFrag, shaderc_fragment_shader));
    const std::vector<VkPipelineShaderStageCreateInfo> stages = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr}};
    const VkVertexInputBindingDescription binding{0u, 16u, VK_VERTEX_INPUT_RATE_VERTEX};
    const VkVertexInputAttributeDescription attr{0u, 0u, VK_FORMAT_R32G32B32A32_SFLOAT, 0u};
    VkPipelineVertexInputStateCreateInfo vin{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vin.vertexBindingDescriptionCount = 1u;
    vin.pVertexBindingDescriptions = &binding;
    vin.vertexAttributeDescriptionCount = 1u;
    vin.pVertexAttributeDescriptions = &attr;
    const VkPipeline p = Pipeline(gpu, stages, &vin, layout);
    const VkQueryPipelineStatisticFlags flags = VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT |
                                                VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT |
                                                VK_QUERY_PIPELINE_STATISTIC_CLIPPING_PRIMITIVES_BIT |
                                                VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT;
    const uint32_t count = uint32_t(g.indices.size());
    Drawn d = Render(gpu, p, flags, 4u, false, [&](VkCommandBuffer cb) {
        const VkDeviceSize zero = 0u;
        vkCmdBindVertexBuffers(cb, 0u, 1u, &vb.buffer, &zero);
        vkCmdBindIndexBuffer(cb, ib.buffer, 0u, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cb, count, 1u, 0u, 0, 0u);
    });
    vkDestroyPipeline(gpu.device, p, nullptr);
    vkDestroyPipelineLayout(gpu.device, layout, nullptr);
    vkDestroyShaderModule(gpu.device, vs, nullptr);
    vkDestroyShaderModule(gpu.device, fs, nullptr);
    return d;
}

Drawn Meshlets(const Gpu& gpu, const Grid& g, const Cut& c, uint32_t threads)
{
    Buf mb(gpu, c.meshlets.data(), c.meshlets.size() * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    Buf pb(gpu, g.positions.data(), g.positions.size() * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    Buf vb(gpu, c.vertices.data(), c.vertices.size() * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    Buf tb(gpu, c.triangles.data(), c.triangles.size() * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    VkDescriptorSetLayoutBinding bind[4];
    for (uint32_t k = 0; k < 4u; ++k) bind[k] = {k, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_MESH_BIT_EXT, nullptr};
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 4u;
    li.pBindings = bind;
    VkDescriptorSetLayout setLayout{};
    vkCreateDescriptorSetLayout(gpu.device, &li, nullptr, &setLayout);
    const VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4u};
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpi.maxSets = 1u;
    dpi.poolSizeCount = 1u;
    dpi.pPoolSizes = &size;
    VkDescriptorPool dpool{};
    vkCreateDescriptorPool(gpu.device, &dpi, nullptr, &dpool);
    VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dai.descriptorPool = dpool;
    dai.descriptorSetCount = 1u;
    dai.pSetLayouts = &setLayout;
    VkDescriptorSet set{};
    vkAllocateDescriptorSets(gpu.device, &dai, &set);
    const VkBuffer buffers[4] = {mb.buffer, pb.buffer, vb.buffer, tb.buffer};
    VkDescriptorBufferInfo infos[4];
    VkWriteDescriptorSet w[4];
    for (uint32_t k = 0; k < 4u; ++k)
    {
        infos[k] = {buffers[k], 0u, VK_WHOLE_SIZE};
        w[k] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w[k].dstSet = set;
        w[k].dstBinding = k;
        w[k].descriptorCount = 1u;
        w[k].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        w[k].pBufferInfo = &infos[k];
    }
    vkUpdateDescriptorSets(gpu.device, 4u, w, 0u, nullptr);
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.setLayoutCount = 1u;
    pli.pSetLayouts = &setLayout;
    VkPipelineLayout layout{};
    vkCreatePipelineLayout(gpu.device, &pli, nullptr, &layout);
    const VkShaderModule ms = Module(gpu.device, Compile(MeshGlsl(threads), shaderc_mesh_shader));
    const VkShaderModule fs = Module(gpu.device, Compile(kFrag, shaderc_fragment_shader));
    const std::vector<VkPipelineShaderStageCreateInfo> stages = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_MESH_BIT_EXT, ms, "main", nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr}};
    const VkPipeline p = Pipeline(gpu, stages, nullptr, layout);
    // No clipping count here: VUID 07076 (see Render). The triangles are counted by the primitives-generated query.
    // CLIP07076=1 asks for it anyway, to see which layer reports the VUID (the counts printed are then not to be read).
    const bool ask = std::getenv("CLIP07076") != nullptr;
    const VkQueryPipelineStatisticFlags flags = VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT |
                                                VK_QUERY_PIPELINE_STATISTIC_MESH_SHADER_INVOCATIONS_BIT_EXT |
                                                (ask ? VK_QUERY_PIPELINE_STATISTIC_CLIPPING_PRIMITIVES_BIT : 0u);
    const uint32_t groups = c.count;
    Drawn d = Render(gpu, p, flags, ask ? 3u : 2u, true, [&](VkCommandBuffer cb) {
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0u, 1u, &set, 0u, nullptr);
        gpu.draw(cb, groups, 1u, 1u);
    });
    vkDestroyPipeline(gpu.device, p, nullptr);
    vkDestroyPipelineLayout(gpu.device, layout, nullptr);
    vkDestroyShaderModule(gpu.device, ms, nullptr);
    vkDestroyShaderModule(gpu.device, fs, nullptr);
    vkDestroyDescriptorPool(gpu.device, dpool, nullptr);
    vkDestroyDescriptorSetLayout(gpu.device, setLayout, nullptr);
    return d;
}

size_t Unlike(const Drawn& a, const Drawn& b)
{
    size_t differ = 0u;
    for (size_t i = 0; i < a.pixels.size(); i += 4u) differ += std::memcmp(&a.pixels[i], &b.pixels[i], 4u) != 0 ? 1u : 0u;
    return differ;
}

void Compare(bool tiled)
{
    const size_t mark = g_ids.size();
    {
        Gpu gpu;
        const Grid g = MakeGrid(tiled);
        const Cut c = MakeCut(g.indices, 64u, 124u);
        std::printf("    the cut: %u meshlets, the first of %u vertices and %u triangles\n", c.count, c.meshlets[1], c.meshlets[3]);
        std::printf("      vertices: %u in the mesh, %u made, %.2f each\n", c.unique, c.emitted, double(c.emitted) / c.unique);
        std::printf("      triangles: %.1f%% of the meshlets' room; lanes of 32 with a vertex: %.1f%%\n",
                    100.0 * c.triangleCount / (double(c.count) * 124.0), 100.0 * c.emitted / double(c.lanes));
        const Drawn a = Classic(gpu, g);
        std::printf("    classic: %llu indices; vertex shader invocations %llu, %.2f each\n", (unsigned long long)a.stats[0],
                    (unsigned long long)a.stats[1], double(a.stats[1]) / c.unique);
        std::printf("      clipping primitives %llu, fragment invocations %llu\n", (unsigned long long)a.stats[2],
                    (unsigned long long)a.stats[3]);
        for (const uint32_t threads : {32u, 1u})
        {
            const Drawn b = Meshlets(gpu, g, c, threads);
            std::printf("    mesh, %u a group: mesh shader invocations %llu; pixels unlike the classic: %zu\n", threads,
                        (unsigned long long)b.stats[1], Unlike(a, b));
            std::printf("      mesh primitives generated %llu, fragment invocations %llu\n", (unsigned long long)b.stats[2],
                        (unsigned long long)b.stats[0]);
        }
    }
    Said(mark);
}

void Coarse()
{
    const size_t mark = g_ids.size();
    {
        Gpu gpu;
        const Grid fine = MakeGrid(false), coarse = MakeGrid(false, 16u);
        std::printf("    the colour's blue curved: pixels unlike %zu of 16384\n", Unlike(Classic(gpu, fine), Classic(gpu, coarse)));
        std::printf("    the colour linear:        pixels unlike %zu of 16384\n",
                    Unlike(Classic(gpu, fine, kVertLinear), Classic(gpu, coarse, kVertLinear)));
    }
    Said(mark);
}

// A cube with hard edges: four vertices a face, each face its own two triangles.
std::vector<uint32_t> Cubes(uint32_t count)
{
    std::vector<uint32_t> idx;
    for (uint32_t c = 0; c < count; ++c)
        for (uint32_t f = 0; f < 6u; ++f)
        {
            const uint32_t a = c * 24u + f * 4u;
            idx.insert(idx.end(), {a, a + 1u, a + 2u, a, a + 2u, a + 3u});
        }
    return idx;
}

void Report(const char* what, const Cut& c)
{
    std::printf("    %s: %u meshlet%s, %u triangles\n", what, c.count, c.count == 1u ? "" : "s", c.triangleCount);
    std::printf("      vertices made %.2f each; triangles: %.1f%% of the meshlets' room\n", double(c.emitted) / c.unique,
                100.0 * c.triangleCount / (double(c.count) * 124.0));
    std::printf("      lanes of 32 with a vertex: %.1f%%\n", 100.0 * c.emitted / double(c.lanes));
}

void Small()
{
    Report("one cube", MakeCut(Cubes(1u), 64u, 124u));
    Cut each;
    for (uint32_t k = 0; k < 256u; ++k)
    {
        const Cut one = MakeCut(Cubes(1u), 64u, 124u);
        each.count += one.count;
        each.triangleCount += one.triangleCount;
        each.emitted += one.emitted;
        each.unique += one.unique;
        each.lanes += one.lanes;
    }
    Report("256 cubes, each cut alone", each);
    const Cut merged = MakeCut(Cubes(256u), 64u, 124u);
    Report("256 cubes, cut together", merged);
    std::printf("      cut together, the first meshlet: %u vertices, %u triangles\n", merged.meshlets[1], merged.meshlets[3]);
}
// The device and the validation layer this program ran on, as Vulkan names them.
void Machine()
{
    Gpu gpu;
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(gpu.physical, &props);
    std::printf("    the device: %s\n", props.deviceName);
    uint32_t n = 0u;
    vkEnumerateInstanceLayerProperties(&n, nullptr);
    std::vector<VkLayerProperties> layers(n);
    vkEnumerateInstanceLayerProperties(&n, layers.data());
    for (const VkLayerProperties& l : layers)
        if (std::string(l.layerName) == "VK_LAYER_KHRONOS_validation")
            std::printf("    the validation layer: %u.%u.%u\n", VK_API_VERSION_MAJOR(l.specVersion),
                        VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
}
} // namespace

int main()
{
    std::printf("the grid: 64 x 64 quads, 4225 vertices, 8192 triangles\n");
    std::printf("the cut: meshlets of at most 64 vertices and 124 triangles\n");
    Case("1. the triangles in row order:", [] { Compare(false); }, 300u);
    Case("2. the same triangles in tiles of 7 x 7 quads:", [] { Compare(true); }, 300u);
    Case("3. the 64 x 64 grid against a 16 x 16 one, both drawn by the classic pipeline:", [] { Coarse(); }, 300u);
    Case("4. small meshes: cubes of 24 vertices, 12 triangles:", [] { Small(); }, 60u);
    Case("5. the machine:", [] { Machine(); }, 60u);
    return g_caseFailed ? 1 : 0;
}
