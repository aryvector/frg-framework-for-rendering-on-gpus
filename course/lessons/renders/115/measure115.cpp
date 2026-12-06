// Lesson 115's measurements, in plain Vulkan with the validation layer: two bottom-level acceleration structures, an
// arrow and a glass panel, four instances in a top-level one stored out of the order of their custom indices, and one
// ray per pixel by ray query with a cull mask. As the lesson writes it, then changed one way at a time; then the build
// sizes of instancing against merging. Each case runs in a process of its own. bash make.sh > make.out 2> words.out
#include <vulkan/vulkan.h>
#include <shaderc/shaderc.h>

#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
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

std::vector<uint32_t> CompileWith(const char* glsl, const std::vector<std::pair<const char*, const char*>>& defines)
{
    shaderc_compiler_t c = shaderc_compiler_initialize();
    shaderc_compile_options_t o = shaderc_compile_options_initialize();
    shaderc_compile_options_set_target_env(o, shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_3);
    for (const auto& [name, value] : defines)
        shaderc_compile_options_add_macro_definition(o, name, std::strlen(name), value, std::strlen(value));
    shaderc_compilation_result_t r = shaderc_compile_into_spv(c, glsl, std::strlen(glsl), shaderc_compute_shader, "t.comp", "main", o);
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


// A device that can build acceleration structures and trace rays by ray query: the three extensions, their features,
// device addresses and synchronization2.
struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};
    VkPhysicalDeviceAccelerationStructurePropertiesKHR props{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR};
    PFN_vkGetAccelerationStructureBuildSizesKHR sizes{};
    PFN_vkCreateAccelerationStructureKHR create{};
    PFN_vkDestroyAccelerationStructureKHR destroy{};
    PFN_vkCmdBuildAccelerationStructuresKHR build{};
    PFN_vkGetAccelerationStructureDeviceAddressKHR address{};

    Gpu()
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
        VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &props};
        vkGetPhysicalDeviceProperties2(physical, &p2);
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueCount = 1u;
        qi.pQueuePriorities = &priority;
        VkPhysicalDeviceRayQueryFeaturesKHR rq{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
        rq.rayQuery = VK_TRUE;
        VkPhysicalDeviceAccelerationStructureFeaturesKHR as{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &rq};
        as.accelerationStructure = VK_TRUE;
        VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &as};
        v12.bufferDeviceAddress = VK_TRUE;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, &v12};
        v13.synchronization2 = VK_TRUE;
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &v13};
        const char* exts[3] = {VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME, VK_KHR_RAY_QUERY_EXTENSION_NAME,
                               VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME};
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f2};
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        di.enabledExtensionCount = 3u;
        di.ppEnabledExtensionNames = exts;
        if (vkCreateDevice(physical, &di, nullptr, &device) != VK_SUCCESS) std::exit(1);
        vkGetDeviceQueue(device, 0u, 0u, &queue);
        auto P = [&](const char* name) { return vkGetDeviceProcAddr(device, name); };
        sizes = reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(P("vkGetAccelerationStructureBuildSizesKHR"));
        create = reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(P("vkCreateAccelerationStructureKHR"));
        destroy = reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(P("vkDestroyAccelerationStructureKHR"));
        build = reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(P("vkCmdBuildAccelerationStructuresKHR"));
        address = reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(P("vkGetAccelerationStructureDeviceAddressKHR"));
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

// A host-visible, coherent buffer with a device address, zeroed.
struct Buf
{
    const Gpu& gpu;
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    void* data{};
    VkDeviceAddress at{};
    Buf(const Gpu& g, VkDeviceSize bytes, VkBufferUsageFlags usage) : gpu(g)
    {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = bytes;
        bi.usage = usage | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
        vkCreateBuffer(g.device, &bi, nullptr, &buffer);
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(g.device, buffer, &r);
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(g.physical, &mp);
        const VkMemoryPropertyFlags want = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        uint32_t type = 0u;
        for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
            if ((r.memoryTypeBits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) { type = i; break; }
        VkMemoryAllocateFlagsInfo fi{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO};
        fi.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, &fi};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = type;
        vkAllocateMemory(g.device, &ai, nullptr, &memory);
        vkBindBufferMemory(g.device, buffer, memory, 0u);
        vkMapMemory(g.device, memory, 0u, VK_WHOLE_SIZE, 0u, &data);
        std::memset(data, 0, size_t(bytes));
        VkBufferDeviceAddressInfo bai{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
        bai.buffer = buffer;
        at = vkGetBufferDeviceAddress(g.device, &bai);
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

// One command buffer, recorded by the function given, submitted and waited for.
template <typename Record>
void Submit(const Gpu& g, Record record)
{
    VkCommandPoolCreateInfo pi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    VkCommandPool pool{};
    vkCreateCommandPool(g.device, &pi, nullptr, &pool);
    VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    ai.commandPool = pool;
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1u;
    VkCommandBuffer cb{};
    vkAllocateCommandBuffers(g.device, &ai, &cb);
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    vkBeginCommandBuffer(cb, &bi);
    record(cb);
    vkEndCommandBuffer(cb);
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1u;
    si.pCommandBuffers = &cb;
    const VkResult r = vkQueueSubmit(g.queue, 1u, &si, VK_NULL_HANDLE);
    const VkResult w = vkQueueWaitIdle(g.queue);
    if (r != VK_SUCCESS || w != VK_SUCCESS) std::printf("    the submit: %s, the wait: %s\n", Name(r), Name(w));
    vkDestroyCommandPool(g.device, pool, nullptr);
}

void Barrier(VkCommandBuffer cb, VkPipelineStageFlags2 dstStage)
{
    VkMemoryBarrier2 b{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    b.srcStageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;
    b.srcAccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
    b.dstStageMask = dstStage;
    b.dstAccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR;
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.memoryBarrierCount = 1u;
    d.pMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cb, &d);
}


// The arrow, pointing along +x: 7 vertices, 9 indices, 3 triangles; the glass panel above it, 4 vertices, 2 triangles.
const float kArrow[] = {-0.25f, -0.18f, 0.f, 0.30f, 0.f, 0.f, -0.25f, 0.18f, 0.f, -0.25f, -0.06f, 0.f,
                        -0.25f, 0.06f, 0.f, -0.45f, -0.06f, 0.f, -0.45f, 0.06f, 0.f};
const uint32_t kArrowIndices[] = {0u, 1u, 2u, 3u, 4u, 5u, 5u, 4u, 6u};
const float kGlass[] = {0.1f, 0.05f, 0.5f, 0.95f, 0.05f, 0.5f, 0.1f, 0.85f, 0.5f, 0.95f, 0.85f, 0.5f};
const uint32_t kGlassIndices[] = {0u, 1u, 2u, 1u, 3u, 2u};

// Column-major 4x4: a turn of deg degrees about z, then a move to (x, y, 0).
std::array<float, 16> TurnAndMove(float deg, float x, float y)
{
    const float r = deg * 3.14159265358979f / 180.f, c = std::cos(r), s = std::sin(r);
    return {c, s, 0.f, 0.f, -s, c, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, x, y, 0.f, 1.f};
}

const char* kTrace = R"(#version 460
#extension GL_EXT_ray_query : require
// One ray per pixel straight down the z axis, orthographic over [-1, 1], with cull mask CULL: INDEX of the instance it
// hits, plus one, or 0 for a miss.
layout(local_size_x = 8, local_size_y = 8) in;
layout(set = 0, binding = 0) uniform accelerationStructureEXT scene;
layout(std430, set = 0, binding = 1) writeonly buffer Out { uint hit[]; };
void main()
{
    const ivec2 p = ivec2(gl_GlobalInvocationID.xy);
    const vec2 xy = (vec2(p) + 0.5) / 64.0 * 2.0 - 1.0;
    rayQueryEXT q;
    rayQueryInitializeEXT(q, scene, gl_RayFlagsOpaqueEXT, CULL, vec3(xy.x, -xy.y, 1.0), 0.001, vec3(0.0, 0.0, -1.0), 10.0);
    while (rayQueryProceedEXT(q)) {}
    uint v = 0u;
    if (rayQueryGetIntersectionTypeEXT(q, true) == gl_RayQueryCommittedIntersectionTriangleEXT) v = uint(INDEX(q, true)) + 1u;
    hit[p.y * 64 + p.x] = v;
}
)";

std::string g_dir;                                                // where the pictures go

struct Structures
{
    const Gpu& g;
    std::vector<std::unique_ptr<Buf>> keep;
    std::vector<VkAccelerationStructureKHR> made;
    explicit Structures(const Gpu& gpu) : g(gpu) {}
    ~Structures() { for (VkAccelerationStructureKHR as : made) g.destroy(g.device, as, nullptr); }

    VkDeviceAddress Build(VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& geometry, uint32_t count)
    {
        VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
        info.type = type;
        info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
        info.geometryCount = 1u;
        info.pGeometries = &geometry;
        VkAccelerationStructureBuildSizesInfoKHR sz{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
        g.sizes(g.device, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, &count, &sz);
        keep.push_back(std::make_unique<Buf>(g, sz.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR));
        const Buf& storage = *keep.back();
        const VkDeviceSize align = g.props.minAccelerationStructureScratchOffsetAlignment;
        keep.push_back(std::make_unique<Buf>(g, sz.buildScratchSize + align, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT));
        const Buf& scratch = *keep.back();
        VkAccelerationStructureCreateInfoKHR ci{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR};
        ci.buffer = storage.buffer;
        ci.size = sz.accelerationStructureSize;
        ci.type = type;
        VkAccelerationStructureKHR as{};
        g.create(g.device, &ci, nullptr, &as);
        made.push_back(as);
        info.dstAccelerationStructure = as;
        info.scratchData.deviceAddress = (scratch.at + align - 1u) / align * align;
        const VkAccelerationStructureBuildRangeInfoKHR range{count, 0u, 0u, 0u};
        const VkAccelerationStructureBuildRangeInfoKHR* ranges = &range;
        Submit(g, [&](VkCommandBuffer cb) {
            g.build(cb, 1u, &info, &ranges);
            Barrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
        });
        VkAccelerationStructureDeviceAddressInfoKHR ai{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
        ai.accelerationStructure = as;
        return g.address(g.device, &ai);
    }
    VkDeviceAddress Mesh(const float* v, uint32_t vertices, const uint32_t* idx, uint32_t indices)
    {
        keep.push_back(std::make_unique<Buf>(g, vertices * 12u, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR));
        std::memcpy(keep.back()->data, v, vertices * 12u);
        const VkDeviceAddress va = keep.back()->at;
        keep.push_back(std::make_unique<Buf>(g, indices * 4u, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR));
        std::memcpy(keep.back()->data, idx, indices * 4u);
        VkAccelerationStructureGeometryKHR bg{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
        bg.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
        bg.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;
        auto& t = bg.geometry.triangles;
        t.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
        t.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
        t.vertexData.deviceAddress = va;
        t.vertexStride = 12u;
        t.maxVertex = vertices - 1u;
        t.indexType = VK_INDEX_TYPE_UINT32;
        t.indexData.deviceAddress = keep.back()->at;
        return Build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, bg, indices / 3u);
    }
};

// The lesson's scene, traced with the shader's INDEX and CULL as given; the 64 x 64 values.
std::vector<uint32_t> Trace(const Gpu& g, const char* index, const char* cull, uint8_t glassMask = 0x02u)
{
    Structures s(g);
    const VkDeviceAddress arrow = s.Mesh(kArrow, 7u, kArrowIndices, 9u);
    const VkDeviceAddress glass = s.Mesh(kGlass, 4u, kGlassIndices, 6u);
    struct Row { VkDeviceAddress blas; std::array<float, 16> transform; uint32_t custom; uint8_t mask; };
    const Row rows[4] = {{glass, TurnAndMove(0.f, 0.f, 0.f), 3u, glassMask}, {arrow, TurnAndMove(225.f, 0.f, -0.45f), 2u, 0x01u},
                         {arrow, TurnAndMove(0.f, -0.45f, 0.45f), 0u, 0x01u}, {arrow, TurnAndMove(90.f, 0.45f, 0.40f), 1u, 0x01u}};
    std::array<VkAccelerationStructureInstanceKHR, 4> instances{};
    for (uint32_t k = 0; k < 4u; ++k)
    {
        auto& in = instances[k];
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 4; ++c) in.transform.matrix[r][c] = rows[k].transform[c * 4 + r];
        in.instanceCustomIndex = rows[k].custom;
        in.mask = rows[k].mask;
        in.accelerationStructureReference = rows[k].blas;
    }
    Buf instanceBuffer(g, sizeof instances, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR);
    std::memcpy(instanceBuffer.data, instances.data(), sizeof instances);
    VkAccelerationStructureGeometryKHR tg{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
    tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    tg.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
    tg.geometry.instances.data.deviceAddress = instanceBuffer.at;
    (void)s.Build(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, 4u);

    Buf out(g, 64u * 64u * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    VkDescriptorSetLayoutBinding bindings[2] = {{0u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                                {1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 2u;
    li.pBindings = bindings;
    VkDescriptorSetLayout setLayout{};
    vkCreateDescriptorSetLayout(g.device, &li, nullptr, &setLayout);
    VkDescriptorPoolSize poolSizes[2] = {{VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u}};
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpi.maxSets = 1u;
    dpi.poolSizeCount = 2u;
    dpi.pPoolSizes = poolSizes;
    VkDescriptorPool dpool{};
    vkCreateDescriptorPool(g.device, &dpi, nullptr, &dpool);
    VkDescriptorSetAllocateInfo sai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    sai.descriptorPool = dpool;
    sai.descriptorSetCount = 1u;
    sai.pSetLayouts = &setLayout;
    VkDescriptorSet set{};
    vkAllocateDescriptorSets(g.device, &sai, &set);
    VkWriteDescriptorSetAccelerationStructureKHR wa{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR};
    wa.accelerationStructureCount = 1u;
    wa.pAccelerationStructures = &s.made.back();
    VkDescriptorBufferInfo bufferInfo{out.buffer, 0u, VK_WHOLE_SIZE};
    VkWriteDescriptorSet writes[2] = {{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, &wa}, {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}};
    writes[0].dstSet = set;
    writes[0].dstBinding = 0u;
    writes[0].descriptorCount = 1u;
    writes[0].descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
    writes[1].dstSet = set;
    writes[1].dstBinding = 1u;
    writes[1].descriptorCount = 1u;
    writes[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    writes[1].pBufferInfo = &bufferInfo;
    vkUpdateDescriptorSets(g.device, 2u, writes, 0u, nullptr);
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.setLayoutCount = 1u;
    pli.pSetLayouts = &setLayout;
    VkPipelineLayout pipelineLayout{};
    vkCreatePipelineLayout(g.device, &pli, nullptr, &pipelineLayout);
    const VkShaderModule module = Module(g.device, CompileWith(kTrace, {{"INDEX", index}, {"CULL", cull}}));
    VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, module, "main", nullptr};
    cpi.layout = pipelineLayout;
    VkPipeline pipeline{};
    vkCreateComputePipelines(g.device, VK_NULL_HANDLE, 1u, &cpi, nullptr, &pipeline);
    Submit(g, [&](VkCommandBuffer cb) {
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipelineLayout, 0u, 1u, &set, 0u, nullptr);
        vkCmdDispatch(cb, 8u, 8u, 1u);
        VkMemoryBarrier2 b{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        b.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        b.srcAccessMask = VK_ACCESS_2_SHADER_WRITE_BIT;
        b.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
        b.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
        VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d.memoryBarrierCount = 1u;
        d.pMemoryBarriers = &b;
        vkCmdPipelineBarrier2(cb, &d);
    });
    const auto* h = static_cast<const uint32_t*>(out.data);
    std::vector<uint32_t> hits(h, h + 64 * 64);
    vkDestroyPipeline(g.device, pipeline, nullptr);
    vkDestroyShaderModule(g.device, module, nullptr);
    vkDestroyPipelineLayout(g.device, pipelineLayout, nullptr);
    vkDestroyDescriptorPool(g.device, dpool, nullptr);
    vkDestroyDescriptorSetLayout(g.device, setLayout, nullptr);
    return hits;
}

const char* kMaterial[5] = {"nothing", "red", "green", "blue", "grey"};

// What the trace shows: the pixels of each material, and the five pixels the assignment checks.
void Show(const std::vector<uint32_t>& hits, const char* picture)
{
    int n[5] = {0, 0, 0, 0, 0};
    for (uint32_t v : hits) ++n[v < 5u ? v : 0u];
    std::printf("    pixels: red %d, green %d, blue %d, grey %d, nothing %d\n", n[1], n[2], n[3], n[4], n[0]);
    const int at[5][2] = {{13, 17}, {34, 44}, {46, 23}, {46, 13}, {58, 8}};
    std::string line = "   ";
    for (const auto& p : at)
        line += " (" + std::to_string(p[0]) + ", " + std::to_string(p[1]) + ") " + kMaterial[std::min(hits[p[1] * 64 + p[0]], 4u)] + ";";
    line.pop_back();
    std::printf("%s\n", line.c_str());
    std::FILE* f = std::fopen((g_dir + "/" + picture + ".rgb").c_str(), "wb");
    for (uint32_t v : hits)
    {
        const unsigned char c[5][3] = {{0, 0, 0}, {230, 51, 51}, {51, 204, 51}, {51, 102, 230}, {178, 178, 178}};
        std::fwrite(c[v < 5u ? v : 0u], 1u, 3u, f);
    }
    std::fclose(f);
}

// The sizes the device asks for: a BLAS of a triangle mesh, and a TLAS of instances. Addresses are not read.
VkAccelerationStructureBuildSizesInfoKHR Sizes(const Gpu& g, uint32_t vertices, uint32_t triangles)
{
    VkAccelerationStructureGeometryKHR bg{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
    bg.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
    bg.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;
    auto& t = bg.geometry.triangles;
    t.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
    t.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
    t.vertexStride = 12u;
    t.maxVertex = vertices - 1u;
    t.indexType = VK_INDEX_TYPE_UINT32;
    VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
    info.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
    info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
    info.geometryCount = 1u;
    info.pGeometries = &bg;
    VkAccelerationStructureBuildSizesInfoKHR sz{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
    g.sizes(g.device, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, &triangles, &sz);
    return sz;
}
VkAccelerationStructureBuildSizesInfoKHR TopSizes(const Gpu& g, uint32_t instances)
{
    VkAccelerationStructureGeometryKHR tg{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
    tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    tg.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
    VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
    info.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
    info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
    info.geometryCount = 1u;
    info.pGeometries = &tg;
    VkAccelerationStructureBuildSizesInfoKHR sz{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
    g.sizes(g.device, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, &instances, &sz);
    return sz;
}
} // namespace

int main(int argc, char** argv)
{
    g_dir = argc > 1 ? argv[1] : ".";
    std::printf("the top level: glass (custom 3, mask 0x02), arrows custom 2, 0, 1 (mask 0x01)\n");
    std::printf("materials by index: 0 red, 1 green, 2 blue, 3 grey\n");
    Case("1. material by custom index, cull mask 0x01, as the lesson writes it", [] {
        const Gpu g;
        const size_t mark = g_ids.size();
        Show(Trace(g, "rayQueryGetIntersectionInstanceCustomIndexEXT", "0x01"), "right");
        Said(mark);
    }, 60u);
    Case("2. material by instance id, the position in the top level", [] {
        const Gpu g;
        const size_t mark = g_ids.size();
        Show(Trace(g, "rayQueryGetIntersectionInstanceIdEXT", "0x01"), "id");
        Said(mark);
    }, 60u);
    Case("3. cull mask 0xFF", [] {
        const Gpu g;
        const size_t mark = g_ids.size();
        Show(Trace(g, "rayQueryGetIntersectionInstanceCustomIndexEXT", "0xFF"), "cull");
        Said(mark);
    }, 60u);
    Case("4. the glass's mask 0x03, sharing bit 0x01 with the rays", [] {
        const Gpu g;
        const size_t mark = g_ids.size();
        Show(Trace(g, "rayQueryGetIntersectionInstanceCustomIndexEXT", "0x01", 0x03u), "mask");
        Said(mark);
    }, 60u);
    Case("5. sizes asked for, in bytes: instanced against merged", [] {
        const Gpu g;
        auto row = [&](const char* what, VkDeviceSize size, VkDeviceSize scratch) {
            std::printf("    %-46s %9llu, scratch %9llu\n", what, (unsigned long long)size, (unsigned long long)scratch);
        };
        const auto arrow = Sizes(g, 7u, 3u), merged = Sizes(g, 700u, 300u), top = TopSizes(g, 100u);
        row("the arrow's BLAS, 3 triangles", arrow.accelerationStructureSize, arrow.buildScratchSize);
        row("a TLAS of 100 instances", top.accelerationStructureSize, top.buildScratchSize);
        row("one BLAS of 100 arrows merged, 300 triangles", merged.accelerationStructureSize, merged.buildScratchSize);
        std::printf("    100 arrows: instanced %llu, merged %llu\n", (unsigned long long)(arrow.accelerationStructureSize + top.accelerationStructureSize),
                    (unsigned long long)merged.accelerationStructureSize);
        const auto grid = Sizes(g, 51u * 31u, 3000u), grids = Sizes(g, 100u * 51u * 31u, 300000u);
        row("a mesh of 3,000 triangles", grid.accelerationStructureSize, grid.buildScratchSize);
        row("one BLAS of 100 of them merged", grids.accelerationStructureSize, grids.buildScratchSize);
        std::printf("    100 meshes of 3,000 triangles: instanced %llu, merged %llu\n",
                    (unsigned long long)(grid.accelerationStructureSize + top.accelerationStructureSize),
                    (unsigned long long)grids.accelerationStructureSize);
    }, 60u);
    return 0;
}
