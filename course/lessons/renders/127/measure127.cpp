// Lesson 127's measurements, in plain Vulkan with the validation layer: one scene, two arrows of two geometries sharing
// one block of hit records and a backdrop that asks for shadows, traced twice: by a ray tracing pipeline of seven
// stages, seven groups and a binding table, and inline, by one compute shader with ray queries. The pipeline's shaders
// are in renders/shaders; the inline shader is shader.comp, read from the folder given (renders/part1 by default: the
// shader of this lesson's earlier app). Each case in a child process of its own. bash make.sh [FOLDER] > make.out
// 2> words.out; the timings go to renders/timing.out (a timing file of "-" skips them).
#include <vulkan/vulkan.h>
#include <shaderc/shaderc.h>

#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <fstream>
#include <sstream>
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
            std::printf("    layer: %s\n", key.c_str());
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
    if (g_ids.size() == mark) std::printf("    layer: nothing\n");
    else if (g_ids.size() - mark > 1u) std::printf("    layer errors in all: %zu\n", g_ids.size() - mark);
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
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rt{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR};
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
        props.pNext = &rt;
        VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &props};
        vkGetPhysicalDeviceProperties2(physical, &p2);
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueCount = 1u;
        qi.pQueuePriorities = &priority;
        VkPhysicalDeviceRayTracingPipelineFeaturesKHR rq{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR};
        rq.rayTracingPipeline = VK_TRUE;
        VkPhysicalDeviceRayQueryFeaturesKHR query{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
        query.rayQuery = VK_TRUE;
        rq.pNext = &query;
        VkPhysicalDeviceAccelerationStructureFeaturesKHR as{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &rq};
        as.accelerationStructure = VK_TRUE;
        VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &as};
        v12.bufferDeviceAddress = VK_TRUE;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, &v12};
        v13.synchronization2 = VK_TRUE;
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &v13};
        const char* exts[4] = {VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME, VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME,
                               VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME, VK_KHR_RAY_QUERY_EXTENSION_NAME};
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f2};
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        di.enabledExtensionCount = 4u;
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



// Column-major 4x4: a move to (x, y, 0).
std::array<float, 16> Move(float x, float y)
{
    return {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, x, y, 0.f, 1.f};
}


std::string g_dir;

struct Structure
{
    VkAccelerationStructureKHR handle{};
    VkDeviceAddress address{};
    VkAccelerationStructureBuildSizesInfoKHR sizes{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
};

struct Builder
{
    const Gpu& g;
    std::vector<std::unique_ptr<Buf>> keep;
    std::vector<VkAccelerationStructureKHR> made;
    explicit Builder(const Gpu& gpu) : g(gpu) {}
    ~Builder() { for (VkAccelerationStructureKHR as : made) g.destroy(g.device, as, nullptr); }

    VkDeviceAddress Scratch(VkDeviceSize size)
    {
        const VkDeviceSize align = g.props.minAccelerationStructureScratchOffsetAlignment;
        keep.push_back(std::make_unique<Buf>(g, size + align, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT));
        return (keep.back()->at + align - 1u) / align * align;
    }
    void Run(VkAccelerationStructureBuildGeometryInfoKHR& info, uint32_t count)
    {
        const VkAccelerationStructureBuildRangeInfoKHR range{count, 0u, 0u, 0u};
        const VkAccelerationStructureBuildRangeInfoKHR* ranges = &range;
        Submit(g, [&](VkCommandBuffer cb) {
            g.build(cb, 1u, &info, &ranges);
            Barrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
        });
    }
    // A new structure, built: its handle, address and the sizes asked for.
    Structure Build(VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& geometry, uint32_t count,
                    VkBuildAccelerationStructureFlagsKHR flags)
    {
        Structure s;
        VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
        info.type = type;
        info.flags = flags;
        info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
        info.geometryCount = 1u;
        info.pGeometries = &geometry;
        g.sizes(g.device, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, &count, &s.sizes);
        keep.push_back(std::make_unique<Buf>(g, s.sizes.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR));
        VkAccelerationStructureCreateInfoKHR ci{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR};
        ci.buffer = keep.back()->buffer;
        ci.size = s.sizes.accelerationStructureSize;
        ci.type = type;
        g.create(g.device, &ci, nullptr, &s.handle);
        made.push_back(s.handle);
        info.dstAccelerationStructure = s.handle;
        info.scratchData.deviceAddress = Scratch(s.sizes.buildScratchSize);
        Run(info, count);
        VkAccelerationStructureDeviceAddressInfoKHR ai{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
        ai.accelerationStructure = s.handle;
        s.address = g.address(g.device, &ai);
        return s;
    }
    // A new structure of several geometries, built: counts[k] primitives in geometry k.
    template <size_t N>
    Structure BuildMany(VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR (&geometries)[N],
                        const std::array<uint32_t, N>& counts)
    {
        Structure s;
        VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
        info.type = type;
        info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
        info.geometryCount = uint32_t(N);
        info.pGeometries = geometries;
        g.sizes(g.device, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, counts.data(), &s.sizes);
        keep.push_back(std::make_unique<Buf>(g, s.sizes.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR));
        VkAccelerationStructureCreateInfoKHR ci{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR};
        ci.buffer = keep.back()->buffer;
        ci.size = s.sizes.accelerationStructureSize;
        ci.type = type;
        g.create(g.device, &ci, nullptr, &s.handle);
        made.push_back(s.handle);
        info.dstAccelerationStructure = s.handle;
        info.scratchData.deviceAddress = Scratch(s.sizes.buildScratchSize);
        std::array<VkAccelerationStructureBuildRangeInfoKHR, N> ranges{};
        for (size_t k = 0; k < N; ++k) ranges[k] = {counts[k], 0u, 0u, 0u};
        const VkAccelerationStructureBuildRangeInfoKHR* r = ranges.data();
        Submit(g, [&](VkCommandBuffer cb) {
            g.build(cb, 1u, &info, &r);
            Barrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
        });
        VkAccelerationStructureDeviceAddressInfoKHR ai{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
        ai.accelerationStructure = s.handle;
        s.address = g.address(g.device, &ai);
        return s;
    }
    // The structure updated in place: mode UPDATE, source and destination the same, scratch of updateScratchSize.
    void Update(const Structure& s, VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& geometry, uint32_t count,
                VkBuildAccelerationStructureFlagsKHR flags)
    {
        VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
        info.type = type;
        info.flags = flags;
        info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR;
        info.srcAccelerationStructure = s.handle;
        info.dstAccelerationStructure = s.handle;
        info.geometryCount = 1u;
        info.pGeometries = &geometry;
        info.scratchData.deviceAddress = Scratch(std::max<VkDeviceSize>(s.sizes.updateScratchSize, 1u));
        Run(info, count);
    }
};

VkAccelerationStructureGeometryKHR Triangles(VkDeviceAddress vertices, uint32_t vertexCount, VkDeviceAddress indices, bool opaque)
{
    VkAccelerationStructureGeometryKHR bg{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
    bg.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
    bg.flags = opaque ? VkGeometryFlagsKHR(VK_GEOMETRY_OPAQUE_BIT_KHR) : VkGeometryFlagsKHR(0u);
    auto& t = bg.geometry.triangles;
    t.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
    t.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
    t.vertexData.deviceAddress = vertices;
    t.vertexStride = 12u;
    t.maxVertex = vertexCount - 1u;
    t.indexType = VK_INDEX_TYPE_UINT32;
    t.indexData.deviceAddress = indices;
    return bg;
}

VkAccelerationStructureGeometryKHR Instances(VkDeviceAddress records)
{
    VkAccelerationStructureGeometryKHR tg{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
    tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    tg.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
    tg.geometry.instances.data.deviceAddress = records;
    return tg;
}

// One ray per pixel over the top level; the 64 x 64 values.


std::string g_folder;                                             // the reference app's folder: shader.comp is read from it

std::string Given(const char* name)
{
    std::ifstream f(name);
    std::stringstream s;
    s << f.rdbuf();
    if (s.str().empty()) { std::printf("could not read %s\n", name); std::exit(1); }
    return s.str();
}

// The text with one piece replaced, which must be there once.
std::string Changed(std::string text, const char* from, const char* to)
{
    const size_t at = text.find(from);
    if (at == std::string::npos || text.find(from, at + 1u) != std::string::npos) { std::printf("not once: %s\n", from); std::exit(1); }
    return text.replace(at, std::strlen(from), to);
}

// Column-major 4x4: a turn of deg degrees about z, then a move to (x, y, 0).
std::array<float, 16> TurnAndMove(float deg, float x, float y)
{
    const float r = deg * 3.14159265358979f / 180.f, c = std::cos(r), s = std::sin(r);
    return {c, s, 0.f, 0.f, -s, c, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, x, y, 0.f, 1.f};
}

std::string g_pipelineDir;                                        // renders/shaders

using Clock = std::chrono::steady_clock;
double Ms(Clock::time_point a, Clock::time_point b) { return std::chrono::duration<double, std::milli>(b - a).count(); }

// The scene: the arrow's bottom level of two geometries, head and shaft; the backdrop's, a square 2.6 wide at z -0.5.
// Instances: the arrow at (-0.35, 0.25, 0), custom index 0, and again at (0.3, -0.2, 0), custom index 1, both at hit
// record offset 0, one shared block; the backdrop, custom index 2, at offset 4.
struct Scene
{
    Builder b;
    Structure tlas;
    explicit Scene(const Gpu& g) : b(g)
    {
        const float vertices[] = {-0.25f, -0.18f, 0.f, 0.30f, 0.f, 0.f, -0.25f, 0.18f, 0.f, -0.25f, -0.06f, 0.f,
                                  -0.25f, 0.06f, 0.f, -0.45f, -0.06f, 0.f, -0.45f, 0.06f, 0.f};
        const uint32_t head[] = {0u, 1u, 2u}, shaft[] = {3u, 4u, 5u, 5u, 4u, 6u};
        const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
        b.keep.push_back(std::make_unique<Buf>(g, sizeof vertices, input));
        std::memcpy(b.keep.back()->data, vertices, sizeof vertices);
        const VkDeviceAddress va = b.keep.back()->at;
        b.keep.push_back(std::make_unique<Buf>(g, sizeof head, input));
        std::memcpy(b.keep.back()->data, head, sizeof head);
        const VkDeviceAddress ha = b.keep.back()->at;
        b.keep.push_back(std::make_unique<Buf>(g, sizeof shaft, input));
        std::memcpy(b.keep.back()->data, shaft, sizeof shaft);
        const VkAccelerationStructureGeometryKHR two[2] = {Triangles(va, 7u, ha, true), Triangles(va, 7u, b.keep.back()->at, true)};
        const Structure arrow = b.BuildMany(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, two, {1u, 2u});
        const float square[] = {-1.3f, -1.3f, -0.5f, 1.3f, -1.3f, -0.5f, 1.3f, 1.3f, -0.5f, -1.3f, 1.3f, -0.5f};
        const uint32_t squareIndices[] = {0u, 1u, 2u, 0u, 2u, 3u};
        b.keep.push_back(std::make_unique<Buf>(g, sizeof square, input));
        std::memcpy(b.keep.back()->data, square, sizeof square);
        const VkDeviceAddress sv = b.keep.back()->at;
        b.keep.push_back(std::make_unique<Buf>(g, sizeof squareIndices, input));
        std::memcpy(b.keep.back()->data, squareIndices, sizeof squareIndices);
        const Structure backdrop = b.Build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, Triangles(sv, 4u, b.keep.back()->at, true), 2u, 0u);
        VkAccelerationStructureInstanceKHR records[3]{};
        const float at[3][2] = {{-0.35f, 0.25f}, {0.3f, -0.2f}, {0.f, 0.f}};
        for (uint32_t k = 0; k < 3u; ++k)
        {
            for (int r = 0; r < 3; ++r) records[k].transform.matrix[r][r] = 1.f;
            records[k].transform.matrix[0][3] = at[k][0];
            records[k].transform.matrix[1][3] = at[k][1];
            records[k].instanceCustomIndex = k;
            records[k].mask = 0xFFu;
            records[k].instanceShaderBindingTableRecordOffset = k < 2u ? 0u : 4u;
            records[k].accelerationStructureReference = k < 2u ? arrow.address : backdrop.address;
        }
        b.keep.push_back(std::make_unique<Buf>(g, sizeof records, input));
        std::memcpy(b.keep.back()->data, records, sizeof records);
        tlas = b.Build(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, Instances(b.keep.back()->at), 3u, 0u);
    }
};

// The frame and the set both ways share: a 64 x 64 RGBA8 storage image at binding 0, the top level at binding 1.
struct Target
{
    const Gpu& g;
    VkImage image{};
    VkDeviceMemory memory{};
    VkImageView view{};
    Buf out;
    VkDescriptorSetLayout setLayout{};
    VkDescriptorPool pool{};
    VkDescriptorSet set{};
    VkPipelineLayout layout{};
    Target(const Gpu& gpu, VkShaderStageFlags stages, const VkAccelerationStructureKHR* tlas) : g(gpu), out(gpu, 64u * 64u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT)
    {
        VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ii.imageType = VK_IMAGE_TYPE_2D;
        ii.format = VK_FORMAT_R8G8B8A8_UNORM;
        ii.extent = {64u, 64u, 1u};
        ii.mipLevels = 1u;
        ii.arrayLayers = 1u;
        ii.samples = VK_SAMPLE_COUNT_1_BIT;
        ii.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        vkCreateImage(g.device, &ii, nullptr, &image);
        VkMemoryRequirements mr;
        vkGetImageMemoryRequirements(g.device, image, &mr);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = mr.size;
        for (uint32_t i = 0; i < 32u; ++i)
            if (mr.memoryTypeBits & (1u << i)) { ai.memoryTypeIndex = i; break; }
        vkAllocateMemory(g.device, &ai, nullptr, &memory);
        vkBindImageMemory(g.device, image, memory, 0u);
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = image;
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = VK_FORMAT_R8G8B8A8_UNORM;
        vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        vkCreateImageView(g.device, &vi, nullptr, &view);
        VkDescriptorSetLayoutBinding bindings[2] = {{0u, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u, stages, nullptr},
                                                    {1u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u, stages, nullptr}};
        VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        li.bindingCount = 2u;
        li.pBindings = bindings;
        vkCreateDescriptorSetLayout(g.device, &li, nullptr, &setLayout);
        VkDescriptorPoolSize sizes[2] = {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u}, {VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u}};
        VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        dpi.maxSets = 1u;
        dpi.poolSizeCount = 2u;
        dpi.pPoolSizes = sizes;
        vkCreateDescriptorPool(g.device, &dpi, nullptr, &pool);
        VkDescriptorSetAllocateInfo sai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        sai.descriptorPool = pool;
        sai.descriptorSetCount = 1u;
        sai.pSetLayouts = &setLayout;
        vkAllocateDescriptorSets(g.device, &sai, &set);
        VkDescriptorImageInfo imageInfo{VK_NULL_HANDLE, view, VK_IMAGE_LAYOUT_GENERAL};
        VkWriteDescriptorSetAccelerationStructureKHR wa{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR};
        wa.accelerationStructureCount = 1u;
        wa.pAccelerationStructures = tlas;
        VkWriteDescriptorSet writes[2] = {{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}, {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, &wa}};
        writes[0].dstSet = set;
        writes[0].dstBinding = 0u;
        writes[0].descriptorCount = 1u;
        writes[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        writes[0].pImageInfo = &imageInfo;
        writes[1].dstSet = set;
        writes[1].dstBinding = 1u;
        writes[1].descriptorCount = 1u;
        writes[1].descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
        vkUpdateDescriptorSets(g.device, 2u, writes, 0u, nullptr);
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pli.setLayoutCount = 1u;
        pli.pSetLayouts = &setLayout;
        vkCreatePipelineLayout(g.device, &pli, nullptr, &layout);
    }
    ~Target()
    {
        vkDeviceWaitIdle(g.device);
        vkDestroyPipelineLayout(g.device, layout, nullptr);
        vkDestroyDescriptorPool(g.device, pool, nullptr);
        vkDestroyDescriptorSetLayout(g.device, setLayout, nullptr);
        vkDestroyImageView(g.device, view, nullptr);
        vkDestroyImage(g.device, image, nullptr);
        vkFreeMemory(g.device, memory, nullptr);
    }
    // The image to GENERAL, the work recorded, the copy out; the frame and the GPU time of the work.
    template <typename Work>
    std::vector<uint8_t> Run(VkPipelineStageFlags2 stage, Work work, double* gpuMs)
    {
        VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        qi.queryType = VK_QUERY_TYPE_TIMESTAMP;
        qi.queryCount = 2u;
        VkQueryPool queries{};
        vkCreateQueryPool(g.device, &qi, nullptr, &queries);
        Submit(g, [&](VkCommandBuffer cb) {
            vkCmdResetQueryPool(cb, queries, 0u, 2u);
            VkImageMemoryBarrier2 ib{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
            ib.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
            ib.dstStageMask = stage;
            ib.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
            ib.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
            ib.newLayout = VK_IMAGE_LAYOUT_GENERAL;
            ib.image = image;
            ib.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
            VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
            d.imageMemoryBarrierCount = 1u;
            d.pImageMemoryBarriers = &ib;
            vkCmdPipelineBarrier2(cb, &d);
            vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, queries, 0u);
            work(cb);
            vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, queries, 1u);
            ib.srcStageMask = stage;
            ib.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
            ib.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
            ib.dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
            ib.oldLayout = VK_IMAGE_LAYOUT_GENERAL;
            ib.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
            vkCmdPipelineBarrier2(cb, &d);
            VkBufferImageCopy copy{};
            copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
            copy.imageExtent = {64u, 64u, 1u};
            vkCmdCopyImageToBuffer(cb, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.buffer, 1u, &copy);
            VkMemoryBarrier2 mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
            mb.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
            mb.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
            mb.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
            mb.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
            VkDependencyInfo d2{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
            d2.memoryBarrierCount = 1u;
            d2.pMemoryBarriers = &mb;
            vkCmdPipelineBarrier2(cb, &d2);
        });
        uint64_t ticks[2] = {0u, 0u};
        vkGetQueryPoolResults(g.device, queries, 0u, 2u, sizeof ticks, ticks, 8u, VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
        VkPhysicalDeviceProperties p;
        vkGetPhysicalDeviceProperties(g.physical, &p);
        if (gpuMs) *gpuMs = double(ticks[1] - ticks[0]) * p.limits.timestampPeriod / 1e6;
        vkDestroyQueryPool(g.device, queries, nullptr);
        const auto* px = static_cast<const uint8_t*>(out.data);
        return std::vector<uint8_t>(px, px + 64 * 64 * 4);
    }
};

struct Result { std::vector<uint8_t> frame; double createMs = 0.0, gpuMs = 0.0; size_t words = 0u, tableBytes = 0u; int stages = 0, groups = 0; };

// The ray tracing pipeline: seven stages, seven groups, recursion 2, and a binding table of one ray generation record,
// two miss records and six hit records, two ray types for each of the arrow's two geometries and the backdrop's one.
Result ByPipeline(const Gpu& g, const Scene& scene)
{
    Result r;
    Target t(g, VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, &scene.tlas.handle);
    const char* files[7] = {"gen.rgen", "sky.rmiss", "shadow.rmiss", "hit_head.rchit", "hit_shaft.rchit", "hit_backdrop.rchit", "hit_shadow.rchit"};
    const shaderc_shader_kind kinds[7] = {shaderc_raygen_shader, shaderc_miss_shader, shaderc_miss_shader, shaderc_closesthit_shader,
                                          shaderc_closesthit_shader, shaderc_closesthit_shader, shaderc_closesthit_shader};
    const VkShaderStageFlagBits flags[7] = {VK_SHADER_STAGE_RAYGEN_BIT_KHR, VK_SHADER_STAGE_MISS_BIT_KHR, VK_SHADER_STAGE_MISS_BIT_KHR,
                                            VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR,
                                            VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR};
    std::vector<std::vector<uint32_t>> code;
    for (int k = 0; k < 7; ++k)
    {
        code.push_back(Compile(Given((g_pipelineDir + "/" + files[k]).c_str()).c_str(), kinds[k]));
        r.words += code.back().size();
    }
    const Clock::time_point start = Clock::now();
    VkShaderModule modules[7];
    VkPipelineShaderStageCreateInfo stages[7];
    VkRayTracingShaderGroupCreateInfoKHR groups[7];
    for (int k = 0; k < 7; ++k)
    {
        modules[k] = Module(g.device, code[k]);
        stages[k] = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, flags[k], modules[k], "main", nullptr};
        groups[k] = {VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR};
        groups[k].generalShader = groups[k].closestHitShader = groups[k].anyHitShader = groups[k].intersectionShader = VK_SHADER_UNUSED_KHR;
        groups[k].type = k < 3 ? VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR : VK_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT_GROUP_KHR;
        if (k < 3) groups[k].generalShader = uint32_t(k);
        else groups[k].closestHitShader = uint32_t(k);
    }
    VkRayTracingPipelineCreateInfoKHR ci{VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_CREATE_INFO_KHR};
    ci.stageCount = 7u;
    ci.pStages = stages;
    ci.groupCount = 7u;
    ci.pGroups = groups;
    ci.maxPipelineRayRecursionDepth = 2u;
    ci.layout = t.layout;
    ci.basePipelineIndex = -1;
    auto create = reinterpret_cast<PFN_vkCreateRayTracingPipelinesKHR>(vkGetDeviceProcAddr(g.device, "vkCreateRayTracingPipelinesKHR"));
    auto handlesOf = reinterpret_cast<PFN_vkGetRayTracingShaderGroupHandlesKHR>(vkGetDeviceProcAddr(g.device, "vkGetRayTracingShaderGroupHandlesKHR"));
    auto trace = reinterpret_cast<PFN_vkCmdTraceRaysKHR>(vkGetDeviceProcAddr(g.device, "vkCmdTraceRaysKHR"));
    VkPipeline pipeline{};
    if (create(g.device, VK_NULL_HANDLE, VK_NULL_HANDLE, 1u, &ci, nullptr, &pipeline) != VK_SUCCESS) { std::printf("    no pipeline\n"); std::exit(1); }
    // The table: ray generation; the sky miss and the shadow miss; the hit records head 0, head 1, shaft 0, shaft 1,
    // backdrop 0, backdrop 1, ray type 1 always the shadow group.
    const VkDeviceSize hs = g.rt.shaderGroupHandleSize, ha = g.rt.shaderGroupHandleAlignment, ba = g.rt.shaderGroupBaseAlignment;
    auto up = [](VkDeviceSize v, VkDeviceSize a) { return (v + a - 1u) / a * a; };
    const VkDeviceSize stride = up(hs, ha), genSize = up(stride, ba), missAt = genSize, hitAt = up(missAt + 2u * stride, ba);
    const VkDeviceSize total = hitAt + 6u * stride;
    std::vector<uint8_t> handles(7u * hs);
    handlesOf(g.device, pipeline, 0u, 7u, handles.size(), handles.data());
    Buf table(g, total + ba, VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR);
    const VkDeviceAddress base = up(table.at, ba);
    auto* bytes = static_cast<uint8_t*>(table.data) + (base - table.at);
    std::memcpy(bytes, handles.data(), size_t(hs));
    std::memcpy(bytes + missAt, handles.data() + hs, size_t(hs));
    std::memcpy(bytes + missAt + stride, handles.data() + 2u * hs, size_t(hs));
    const uint32_t hitGroups[6] = {3u, 6u, 4u, 6u, 5u, 6u};
    for (int k = 0; k < 6; ++k) std::memcpy(bytes + hitAt + k * stride, handles.data() + hitGroups[k] * hs, size_t(hs));
    r.createMs = Ms(start, Clock::now());
    r.stages = 7;
    r.groups = 7;
    r.tableBytes = size_t(total);
    const VkStridedDeviceAddressRegionKHR gen{base, genSize, genSize}, miss{base + missAt, stride, 2u * stride},
        hit{base + hitAt, stride, 6u * stride}, none{};
    r.frame = t.Run(VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR, [&](VkCommandBuffer cb) {
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipeline);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, t.layout, 0u, 1u, &t.set, 0u, nullptr);
        trace(cb, &gen, &miss, &hit, &none, 64u, 64u, 1u);
    }, &r.gpuMs);
    vkDestroyPipeline(g.device, pipeline, nullptr);
    for (VkShaderModule m : modules) vkDestroyShaderModule(g.device, m, nullptr);
    return r;
}

// Inline: one compute shader, 8 x 8 groups over the 64 x 64 frame.
Result Inline(const Gpu& g, const Scene& scene, const std::string& shader)
{
    Result r;
    Target t(g, VK_SHADER_STAGE_COMPUTE_BIT, &scene.tlas.handle);
    const std::vector<uint32_t> code = Compile(shader.c_str(), shaderc_compute_shader);
    r.words = code.size();
    const Clock::time_point start = Clock::now();
    const VkShaderModule module = Module(g.device, code);
    VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, module, "main", nullptr};
    cpi.layout = t.layout;
    VkPipeline pipeline{};
    vkCreateComputePipelines(g.device, VK_NULL_HANDLE, 1u, &cpi, nullptr, &pipeline);
    r.createMs = Ms(start, Clock::now());
    r.stages = 1;
    r.frame = t.Run(VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, [&](VkCommandBuffer cb) {
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, t.layout, 0u, 1u, &t.set, 0u, nullptr);
        vkCmdDispatch(cb, 8u, 8u, 1u);
    }, &r.gpuMs);
    vkDestroyPipeline(g.device, pipeline, nullptr);
    vkDestroyShaderModule(g.device, module, nullptr);
    return r;
}

void Save(const std::vector<uint8_t>& f, const char* picture)
{
    std::FILE* o = std::fopen((g_dir + "/" + picture + ".rgba").c_str(), "wb");
    std::fwrite(f.data(), 1u, f.size(), o);
    std::fclose(o);
}

int Unlike(const std::vector<uint8_t>& a, const std::vector<uint8_t>& b)
{
    int n = 0;
    for (int i = 0; i < 64 * 64; ++i) n += a[i * 4] != b[i * 4] || a[i * 4 + 1] != b[i * 4 + 1] || a[i * 4 + 2] != b[i * 4 + 2];
    return n;
}
} // namespace

int main(int argc, char** argv)
{
    g_folder = argc > 1 ? argv[1] : ".";
    g_dir = argc > 2 ? argv[2] : ".";
    g_pipelineDir = argc > 3 ? argv[3] : ".";
    const std::string timing = argc > 4 ? argv[4] : "timing.out";
    const std::string given = Given((g_folder + "/shader.comp").c_str());
    std::printf("one scene: two arrows sharing a block of hit records, a backdrop that asks for shadows\n");
    Case("1. traced by a ray tracing pipeline, and inline by a compute shader", [&] {
        const Gpu g;
        const size_t mark = g_ids.size();
        const Scene scene(g);
        const Result p = ByPipeline(g, scene), q = Inline(g, scene, given);
        std::printf("    pipeline: %d stages, %d groups, a binding table of %zu bytes, %zu words of SPIR-V\n", p.stages, p.groups,
                    p.tableBytes, p.words);
        std::printf("    this device's table: handles of %u bytes, aligned to %u; regions aligned to %u\n",
                    g.rt.shaderGroupHandleSize, g.rt.shaderGroupHandleAlignment, g.rt.shaderGroupBaseAlignment);
        std::printf("    inline: %d stage, no groups, no table, %zu words of SPIR-V\n", q.stages, q.words);
        std::printf("    pixels unlike between the two frames: %d of 4096\n", Unlike(p.frame, q.frame));
        Save(p.frame, "pipeline");
        Save(q.frame, "inline");
        Said(mark);
    }, 60u);
    {
        // The custom index of the backdrop left 0 in the inline shader's branch: what the binding table chose by the
        // instance's record offset, the shader chooses by its custom index.
        std::string wrong = given;
        const std::string from = "if (inst == 2u) {";
        const size_t at = wrong.find(from);
        if (at == std::string::npos) { std::printf("not found: %s\n", from.c_str()); return 1; }
        wrong.replace(at, from.size(), "if (inst == 0u) {");
        Case("2. inline, the backdrop's branch taken for custom index 0", [&] {
            const Gpu g;
            const size_t mark = g_ids.size();
            const Scene scene(g);
            const Result p = ByPipeline(g, scene), q = Inline(g, scene, wrong);
            std::printf("    pixels unlike the pipeline's frame: %d of 4096\n", Unlike(p.frame, q.frame));
            Save(q.frame, "branch");
            Said(mark);
        }, 60u);
    }
    // Inline, changed one way at a time, against the inline frame as written: how many pixels differ, and how many of
    // the lit region (31, 5) to (59, 31) the check reads came out darker; the pixel (40, 37) the second arrow's check reads.
    const std::vector<std::pair<const char*, std::string>> changes = {
        {"3. inline, the camera's query ended at its first hit",
         Changed(given, "rayQueryInitializeEXT(q, scene, gl_RayFlagsOpaqueEXT, 0xFF",
                 "rayQueryInitializeEXT(q, scene, gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF")},
        {"4. inline, the shadow query from tmin 0", Changed(given, "0xFF, p, 0.001, normalize(toLight)", "0xFF, p, 0.0, normalize(toLight)")},
        {"5. inline, the shadow query without its first-hit flag",
         Changed(given, "gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT, 0xFF, p", "gl_RayFlagsOpaqueEXT, 0xFF, p")},
        {"6. inline, the shadow query's tmax 100, past the light", Changed(given, "normalize(toLight), length(toLight));", "normalize(toLight), 100.0);")}};
    for (size_t c = 0; c < changes.size(); ++c)
    {
        Case(changes[c].first, [&] {
            const Gpu g;
            const size_t mark = g_ids.size();
            const Scene scene(g);
            const Result q = Inline(g, scene, given), r = Inline(g, scene, changes[c].second);
            int darker = 0;
            for (int y = 5; y < 31; ++y)
                for (int x = 31; x < 59; ++x) darker += r.frame[(y * 64 + x) * 4] < 153;
            const int i = (37 * 64 + 40) * 4;
            std::printf("    pixels unlike the inline frame as written: %d of 4096; of the lit region, darker: %d of 728; (40, 37) %d %d %d\n",
                        Unlike(q.frame, r.frame), darker, r.frame[i], r.frame[i + 1], r.frame[i + 2]);
            Said(mark);
        }, 60u);
    }
    if (timing == "-") return 0;
    // Three sets of eighteen runs, each run on a device made afresh: the time to make each pipeline, its shader modules
    // and table included, and the GPU time of one frame by timestamps. The order alternates, so that neither way is
    // always made on a device the other has warmed. Not the same from run to run: written to their own file, the first
    // set run by run, then what each set came to.
    std::FILE* tf = std::fopen(timing.c_str(), "w");
    std::fprintf(tf, "run  first      pipeline: made, frame (ms)    inline: made, frame (ms)\n");
    constexpr int kSets = 3, kRuns = 18;
    std::vector<std::string> said;
    double lo[6] = {1e9, 1e9, 1e9, 1e9, 1e9, 1e9}, hi[6] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};   // set 1: made, by order; frames
    for (int set = 0; set < kSets; ++set)
    {
        int madeFaster[2] = {0, 0}, drawnFaster = 0;           // [0]: the pipeline made first; [1]: the inline way first
        for (int run = 0; run < kRuns; ++run)
        {
            const Gpu g;
            const Scene scene(g);
            Result p, q;
            if (run % 2 == 0) { p = ByPipeline(g, scene); q = Inline(g, scene, given); }
            else { q = Inline(g, scene, given); p = ByPipeline(g, scene); }
            madeFaster[run % 2] += q.createMs < p.createMs;
            drawnFaster += q.gpuMs < p.gpuMs;
            if (set != 0) continue;
            std::fprintf(tf, "%-4d %-8s   %8.3f %8.3f              %8.3f %8.3f\n", run + 1, run % 2 == 0 ? "pipeline" : "inline",
                         p.createMs, p.gpuMs, q.createMs, q.gpuMs);
            const int o = run % 2;
            const double v[6] = {p.createMs, q.createMs, p.createMs, q.createMs, p.gpuMs, q.gpuMs};
            for (int k = 0; k < 6; ++k)
                if (k >= 4 || k / 2 == o) { lo[k] = std::min(lo[k], v[k]); hi[k] = std::max(hi[k], v[k]); }
        }
        char line[128];
        std::snprintf(line, sizeof line, "set %d: inline made faster %d of %d second, %d of %d first; drew faster %d of %d", set + 1,
                      madeFaster[0], kRuns / 2, madeFaster[1], kRuns / 2, drawnFaster, kRuns);
        said.push_back(line);
    }
    std::fprintf(tf, "set 1, the pipeline made first: made (ms) pipeline %.1f to %.1f, inline %.1f to %.1f\n", lo[0], hi[0], lo[1], hi[1]);
    std::fprintf(tf, "set 1, the inline way made first: made (ms) pipeline %.1f to %.1f, inline %.1f to %.1f\n", lo[2], hi[2], lo[3],
                 hi[3]);
    std::fprintf(tf, "set 1, frame (ms): pipeline %.2f to %.2f, inline %.2f to %.2f\n", lo[4], hi[4], lo[5], hi[5]);
    for (const std::string& l : said) std::fprintf(tf, "%s\n", l.c_str());
    std::fclose(tf);
    return 0;
}
