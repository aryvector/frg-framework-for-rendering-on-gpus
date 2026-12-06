// Lesson 152's measurements, in plain Vulkan with the validation layer: the reference app's shader.comp, Lesson 146's floor, box and
// 32 lights, 8 frames of one noisy RIS estimate a pixel, accumulated with each pixel's variance, then a-trous passes, four
// bands filtered four ways. Each band's mean, spread and error against Lesson 146's exact values, and its mean over a
// window in the box's shadow; then the shader changed one way at a time; last, the noise the guide allows against the
// brighter taps near that window, iteration by iteration. The shader is read from the folder given (the reference app);
// each case in a child process of its own. bash make.sh COURSE SHADERS > make.out 2> words.out. With a third argument,
// "streams", it measures instead how far each check's value moves when only the random numbers change: 100 streams of
// the shader's own generator, 100 of another generator, and its own numbers rounded down and up (bash streams.sh COURSE
// SHADERS > streams.out).
#include <vulkan/vulkan.h>
#include <shaderc/shaderc.h>

#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <array>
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

#include <PathTracing/PathTracer.hpp>

namespace
{
bool g_rayQueryFeature = true;                                    // rayQuery enabled on the device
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
        VkPhysicalDeviceRayQueryFeaturesKHR rq{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
        rq.rayQuery = g_rayQueryFeature ? VK_TRUE : VK_FALSE;
        VkPhysicalDeviceAccelerationStructureFeaturesKHR as{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR, &rq};
        as.accelerationStructure = VK_TRUE;
        VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &as};
        v12.bufferDeviceAddress = VK_TRUE;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, &v12};
        v13.synchronization2 = VK_TRUE;
        v13.dynamicRendering = VK_TRUE;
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
            Barrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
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
            Barrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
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


std::string g_shaders;                                            // the folder the shader is read from: the reference app

std::string Given(const char* name)
{
    std::ifstream f(g_shaders + "/" + name);
    std::stringstream t;
    t << f.rdbuf();
    if (t.str().empty()) { std::printf("could not read %s\n", name); std::exit(1); }
    return t.str();
}

// The shader with one piece of text replaced; the measurement stops if the text is not there exactly once.
std::string Changed(const std::string& shader, const std::string& from, const std::string& to)
{
    const size_t p = shader.find(from);
    if (p == std::string::npos || shader.find(from, p + 1u) != std::string::npos) { std::printf("not once: %s\n", from.c_str()); std::exit(1); }
    return shader.substr(0, p) + to + shader.substr(p + from.size());
}

constexpr uint32_t W = 256u, H = 128u;

// The floor, a square 100 across at y = 0, one instance; the frame traced by the shader given with these push
// constants; the image read back. iterations: how many a-trous iterations (pass 2) run before pass 3; images, if given,
// receives the 9 x 32,768 floats of the storage buffer as the last dispatch left them.
std::vector<uint8_t> Trace(const Gpu& g, const std::string& shader, uint32_t maxBounces, uint32_t samples,
                           uint32_t iterations = 5u, std::vector<float>* images = nullptr)
{
    Builder b(g);
    const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
    const float square[] = {-50.f, 0.f, -50.f, 50.f, 0.f, -50.f, 50.f, 0.f, 50.f, -50.f, 0.f, 50.f};
    const uint32_t indices[] = {0u, 1u, 2u, 0u, 2u, 3u};
    auto upload = [&](const void* data, size_t bytes) {
        b.keep.push_back(std::make_unique<Buf>(g, bytes, input));
        std::memcpy(b.keep.back()->data, data, bytes);
        return b.keep.back()->at;
    };
    const VkDeviceAddress sv = upload(square, sizeof square), si = upload(indices, sizeof indices);
    const Structure floor = b.Build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, Triangles(sv, 4u, si, true), 2u, 0u);
    // The box, -1 to 1, six faces of two triangles; its instance scales and moves it to x [-0.5, 0.5], y [0.25, 0.55],
    // z [-0.35, 0.35].
    const float quads[6][4][3] = {{{-1, -1, -1}, {1, -1, -1}, {1, -1, 1}, {-1, -1, 1}},  {{-1, 1, -1}, {-1, 1, 1}, {1, 1, 1}, {1, 1, -1}},
                                  {{-1, -1, -1}, {-1, -1, 1}, {-1, 1, 1}, {-1, 1, -1}},  {{1, -1, -1}, {1, 1, -1}, {1, 1, 1}, {1, -1, 1}},
                                  {{-1, -1, -1}, {-1, 1, -1}, {1, 1, -1}, {1, -1, -1}},  {{-1, -1, 1}, {1, -1, 1}, {1, 1, 1}, {-1, 1, 1}}};
    std::vector<float> boxVertices;
    std::vector<uint32_t> boxIndices;
    for (uint32_t f = 0; f < 6u; ++f)
    {
        for (const auto& c : quads[f]) boxVertices.insert(boxVertices.end(), {c[0], c[1], c[2]});
        for (uint32_t k : {0u, 1u, 2u, 0u, 2u, 3u}) boxIndices.push_back(f * 4u + k);
    }
    const VkDeviceAddress bv = upload(boxVertices.data(), boxVertices.size() * 4u), bi = upload(boxIndices.data(), boxIndices.size() * 4u);
    const Structure box = b.Build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, Triangles(bv, 24u, bi, true), 12u, 0u);
    VkAccelerationStructureInstanceKHR records[2]{};
    for (uint32_t k = 0; k < 2u; ++k)
    {
        records[k].transform.matrix[0][0] = records[k].transform.matrix[1][1] = records[k].transform.matrix[2][2] = 1.0f;
        records[k].instanceCustomIndex = k;
        records[k].mask = 0xFFu;
        records[k].accelerationStructureReference = k == 0u ? floor.address : box.address;
    }
    records[1].transform.matrix[0][0] = 0.5f;
    records[1].transform.matrix[1][1] = 0.15f;
    records[1].transform.matrix[1][3] = 0.4f;
    records[1].transform.matrix[2][2] = 0.35f;
    const Structure tlas = b.Build(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, Instances(upload(records, sizeof records)), 2u, 0u);

    VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ii.imageType = VK_IMAGE_TYPE_2D;
    ii.format = VK_FORMAT_R8G8B8A8_UNORM;
    ii.extent = {W, H, 1u};
    ii.mipLevels = 1u;
    ii.arrayLayers = 1u;
    ii.samples = VK_SAMPLE_COUNT_1_BIT;
    ii.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    VkImage image{};
    vkCreateImage(g.device, &ii, nullptr, &image);
    VkMemoryRequirements mr;
    vkGetImageMemoryRequirements(g.device, image, &mr);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = mr.size;
    for (uint32_t i = 0; i < 32u; ++i)
        if (mr.memoryTypeBits & (1u << i)) { ai.memoryTypeIndex = i; break; }
    VkDeviceMemory imageMemory{};
    vkAllocateMemory(g.device, &ai, nullptr, &imageMemory);
    vkBindImageMemory(g.device, image, imageMemory, 0u);
    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = image;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = VK_FORMAT_R8G8B8A8_UNORM;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    VkImageView view{};
    vkCreateImageView(g.device, &vi, nullptr, &view);
    Buf out(g, W * H * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
    // The images: 9 x 32,768 floats, the noisy estimate, the depth, the mean, the mean square, the history length, two
    // colour images and two variance images, zeroed.
    Buf reservoirs(g, 9u * W * H * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);

    VkDescriptorSetLayoutBinding bindings[3] = {{0u, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                                {1u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                                {2u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 3u;
    li.pBindings = bindings;
    VkDescriptorSetLayout setLayout{};
    vkCreateDescriptorSetLayout(g.device, &li, nullptr, &setLayout);
    VkDescriptorPoolSize poolSizes[3] = {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u}, {VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u},
                                         {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u}};
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpi.maxSets = 1u;
    dpi.poolSizeCount = 3u;
    dpi.pPoolSizes = poolSizes;
    VkDescriptorPool dpool{};
    vkCreateDescriptorPool(g.device, &dpi, nullptr, &dpool);
    VkDescriptorSetAllocateInfo sai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    sai.descriptorPool = dpool;
    sai.descriptorSetCount = 1u;
    sai.pSetLayouts = &setLayout;
    VkDescriptorSet set{};
    vkAllocateDescriptorSets(g.device, &sai, &set);
    VkDescriptorImageInfo imageInfo{VK_NULL_HANDLE, view, VK_IMAGE_LAYOUT_GENERAL};
    VkWriteDescriptorSetAccelerationStructureKHR wa{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR};
    wa.accelerationStructureCount = 1u;
    wa.pAccelerationStructures = &tlas.handle;
    VkDescriptorBufferInfo bufferInfo{reservoirs.buffer, 0u, VK_WHOLE_SIZE};
    VkWriteDescriptorSet writes[3] = {{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}, {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, &wa},
                                      {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}};
    for (uint32_t k = 0; k < 3u; ++k)
    {
        writes[k].dstSet = set;
        writes[k].dstBinding = k;
        writes[k].descriptorCount = 1u;
        writes[k].descriptorType = bindings[k].descriptorType;
    }
    writes[0].pImageInfo = &imageInfo;
    writes[2].pBufferInfo = &bufferInfo;
    vkUpdateDescriptorSets(g.device, 3u, writes, 0u, nullptr);
    const VkPushConstantRange range{VK_SHADER_STAGE_COMPUTE_BIT, 0u, 8u};
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.setLayoutCount = 1u;
    pli.pSetLayouts = &setLayout;
    pli.pushConstantRangeCount = 1u;
    pli.pPushConstantRanges = &range;
    VkPipelineLayout layout{};
    vkCreatePipelineLayout(g.device, &pli, nullptr, &layout);
    VkShaderModule module = Module(g.device, Compile(shader.c_str(), shaderc_compute_shader));
    VkPipeline pipeline{};
    VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, module, "main", nullptr};
    cpi.layout = layout;
    vkCreateComputePipelines(g.device, VK_NULL_HANDLE, 1u, &cpi, nullptr, &pipeline);
    const FRG::PathTracing::PathTracerPlan plan = FRG::PathTracing::PlanPathTracer({W, H}, samples, maxBounces, {8u, 8u, 1u});

    Submit(g, [&](VkCommandBuffer cb) {
        VkImageMemoryBarrier2 ib{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        ib.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
        ib.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        ib.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        ib.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        ib.newLayout = VK_IMAGE_LAYOUT_GENERAL;
        ib.image = image;
        ib.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d.imageMemoryBarrierCount = 1u;
        d.pImageMemoryBarriers = &ib;
        vkCmdPipelineBarrier2(cb, &d);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0u, 1u, &set, 0u, nullptr);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        // 8 frames of pass 0, pass 1, five of pass 2 and pass 3; after each dispatch, its writes before the next one's reads.
        VkMemoryBarrier2 between{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        between.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        between.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        between.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        between.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        VkDependencyInfo mid{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        mid.memoryBarrierCount = 1u;
        mid.pMemoryBarriers = &between;
        std::vector<std::array<uint32_t, 2>> steps;                // {pass, value}
        for (uint32_t frame = 0; frame < samples; ++frame) steps.push_back({0u, frame});
        steps.push_back({1u, 0u});
        for (uint32_t it = 0; it < iterations; ++it) steps.push_back({2u, it});
        steps.push_back({3u, iterations});
        for (const auto& pc : steps)
        {
            vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_COMPUTE_BIT, 0u, 8u, pc.data());
            vkCmdDispatch(cb, plan.groups.x, plan.groups.y, plan.groups.z);
            vkCmdPipelineBarrier2(cb, &mid);
        }
        ib.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        ib.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        ib.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
        ib.dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
        ib.oldLayout = VK_IMAGE_LAYOUT_GENERAL;
        ib.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        vkCmdPipelineBarrier2(cb, &d);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        copy.imageExtent = {W, H, 1u};
        vkCmdCopyImageToBuffer(cb, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.buffer, 1u, &copy);
        VkMemoryBarrier2 mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        mb.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;   // the copy, and the
        mb.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT; // buffer, for the host
        mb.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
        mb.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
        VkDependencyInfo d2{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d2.memoryBarrierCount = 1u;
        d2.pMemoryBarriers = &mb;
        vkCmdPipelineBarrier2(cb, &d2);
    });
    if (images)
    {
        const auto* v = static_cast<const float*>(reservoirs.data);
        images->assign(v, v + 9u * W * H);
    }
    const auto* px = static_cast<const uint8_t*>(out.data);
    std::vector<uint8_t> image8(px, px + W * H * 4u);
    vkDestroyPipeline(g.device, pipeline, nullptr);
    vkDestroyShaderModule(g.device, module, nullptr);
    vkDestroyPipelineLayout(g.device, layout, nullptr);
    vkDestroyDescriptorPool(g.device, dpool, nullptr);
    vkDestroyDescriptorSetLayout(g.device, setLayout, nullptr);
    vkDestroyImageView(g.device, view, nullptr);
    vkDestroyImage(g.device, image, nullptr);
    vkFreeMemory(g.device, imageMemory, nullptr);
    return image8;
}

void Save(const std::vector<uint8_t>& f, const std::string& picture)
{
    std::FILE* o = std::fopen((g_dir + "/" + picture + ".rgba").c_str(), "wb");
    std::fwrite(f.data(), 1u, f.size(), o);
    std::fclose(o);
}

// The lights, as the reference app's shader's table: x, y, z and power.
constexpr float kLights[32][4] = {
    {-2.9062f, 1.2000f, -2.0000f, 0.0900f},
    {-0.8438f, 1.6810f, 0.4721f, 1.1273f},
    {1.2188f, 2.1620f, -1.0557f, 0.8670f},
    {-2.7188f, 1.3430f, 1.4164f, 0.6543f},
    {-0.6562f, 1.8240f, -0.1115f, 0.4845f},
    {1.4062f, 2.3050f, -1.6393f, 0.3528f},
    {-2.5312f, 1.4860f, 0.8328f, 0.2542f},
    {-0.4688f, 1.9670f, -0.6950f, 0.1840f},
    {1.5938f, 2.4480f, 1.7771f, 0.1373f},
    {-2.3438f, 1.6290f, 0.2492f, 0.1094f},
    {-0.2812f, 2.1100f, -1.2786f, 0.0954f},
    {1.7812f, 1.2910f, 1.1935f, 0.0906f},
    {-2.1562f, 1.7720f, -0.3344f, 1.4033f},
    {-0.0938f, 2.2530f, -1.8622f, 1.0965f},
    {1.9688f, 1.4340f, 0.6099f, 0.8417f},
    {-1.9688f, 1.9150f, -0.9180f, 0.6339f},
    {0.0938f, 2.3960f, 1.5542f, 0.4685f},
    {2.1562f, 1.5770f, 0.0263f, 0.3405f},
    {-1.7812f, 2.0580f, -1.5016f, 0.2453f},
    {0.2812f, 1.2390f, 0.9706f, 0.1778f},
    {2.3438f, 1.7200f, -0.5573f, 0.1335f},
    {-1.5938f, 2.2010f, 1.9149f, 0.1073f},
    {0.4688f, 1.3820f, 0.3870f, 0.0945f},
    {2.5312f, 1.8630f, -1.1409f, 0.0904f},
    {-1.4062f, 2.3440f, 1.3313f, 1.3673f},
    {0.6562f, 1.5250f, -0.1966f, 1.0664f},
    {2.7188f, 2.0060f, -1.7245f, 0.8169f},
    {-1.2188f, 2.4870f, 0.7477f, 0.6140f},
    {0.8438f, 1.6680f, -0.7802f, 0.4528f},
    {2.9062f, 2.1490f, 1.6919f, 0.3287f},
    {-1.0312f, 1.3300f, 0.1641f, 0.2367f},
    {1.0312f, 1.8110f, -1.3638f, 0.1720f}};

// Whether the segment from p to q passes through the box, x [-0.5, 0.5], y [0.25, 0.55], z [-0.35, 0.35]: a slab test
// over the segment's own parameter, 0 to 1.
bool Blocked(const double p[3], const double q[3])
{
    const double lo[3] = {-0.5, 0.25, -0.35}, hi[3] = {0.5, 0.55, 0.35};
    double t0 = 0.0, t1 = 1.0;
    for (int a = 0; a < 3; ++a)
    {
        const double d = q[a] - p[a];
        if (std::fabs(d) < 1e-12) { if (p[a] < lo[a] || p[a] > hi[a]) return false; continue; }
        double u = (lo[a] - p[a]) / d, v = (hi[a] - p[a]) / d;
        if (u > v) std::swap(u, v);
        t0 = std::max(t0, u);
        t1 = std::min(t1, v);
        if (t0 > t1) return false;
    }
    return true;
}

// The shading point the camera sees at pixel (x, y): the box's top inside its footprint, else the floor.
void Point(uint32_t x, uint32_t y, double p[3])
{
    p[0] = (double(x % 64u) + 0.5) / 64.0 * 2.0 - 1.0;
    p[2] = (double(y) + 0.5) / 128.0 * 2.0 - 1.0;
    p[1] = (std::fabs(p[0]) <= 0.5 && std::fabs(p[2]) <= 0.35) ? 0.55 : 0.0;
}

// A pixel's exact value: every light's contribution, (albedo / pi) x power x cos / d^2, where the box does not hide it.
double Exact(uint32_t x, uint32_t y, bool shadows)
{
    double p[3];
    Point(x, y, p);
    double sum = 0.0;
    for (const auto& l : kLights)
    {
        const double q[3] = {l[0], l[1], l[2]}, d[3] = {q[0] - p[0], q[1] - p[1], q[2] - p[2]};
        const double d2 = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
        if (shadows && p[1] == 0.0 && Blocked(p, q)) continue;
        sum += 0.5 / 3.14159265358979 * l[3] * std::max(d[1], 0.0) / std::sqrt(d2) / d2;
    }
    return sum;
}

std::vector<double> g_exact;

double Window(const std::vector<uint8_t>& f, uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1, bool exact)
{
    double sum = 0.0;
    for (uint32_t y = y0; y < y1; ++y)
        for (uint32_t x = x0; x < x1; ++x) sum += exact ? g_exact[y * W + x] : f[(y * W + x) * 4u] / 255.0;
    return sum / double((x1 - x0) * (y1 - y0));
}

struct Bands { double mean[4], spread[4], error[4]; };
double g_mean = 0.0;                                              // the exact mean of a band

Bands Measure(const std::vector<uint8_t>& f)
{
    Bands b{};
    for (uint32_t band = 0; band < 4u; ++band)
    {
        double sum = 0.0, squares = 0.0, error = 0.0;
        for (uint32_t y = 0; y < H; ++y)
            for (uint32_t x = band * 64u; x < band * 64u + 64u; ++x)
            {
                const double v = f[(y * W + x) * 4u] / 255.0;
                sum += v;
                squares += v * v;
                error += (v - g_exact[y * W + x]) * (v - g_exact[y * W + x]);
            }
        b.mean[band] = sum / 8192.0;
        b.spread[band] = std::sqrt(std::max(0.0, squares / 8192.0 - b.mean[band] * b.mean[band]));
        b.error[band] = std::sqrt(error / 8192.0);
    }
    return b;
}

const char* const kBandNames[4] = {"A, temporal:", "B, 3 by depth:", "C, 3 variance:", "D, 5 variance:"};

// Each band's mean, spread and root mean square off the exact values, each pixel taken as RunApps takes it; and its mean
// over the shadow window, band columns 32 to 43, rows 89 to 100.
void Show(const std::vector<uint8_t>& f)
{
    for (uint32_t band = 0; band < 4u; ++band)
    {
        double sum = 0.0, squares = 0.0, error = 0.0, window = 0.0;
        for (uint32_t y = 0; y < H; ++y)
            for (uint32_t x = 0; x < 64u; ++x)
            {
                const size_t i = size_t(y) * W + band * 64u + x;
                const double v = f[i * 4u] / 255.0;
                sum += v; squares += v * v; error += (v - g_exact[i]) * (v - g_exact[i]);
                if (y >= 89u && y < 101u && x >= 32u && x < 44u) window += v / 144.0;
            }
        const double mean = sum / 8192.0;
        std::printf("    %-15s mean %.4f, spread %.4f, off exact %.4f; shadow %.4f\n", kBandNames[band], mean,
                    std::sqrt(std::max(0.0, squares / 8192.0 - mean * mean)), std::sqrt(error / 8192.0), window);
    }
}

void Measured(const char* title, const std::string& shader, const char* picture)
{
    Case(title, [&] {
        const Gpu g;
        const size_t mark = g_ids.size();
        const std::vector<uint8_t> f = Trace(g, shader, 1u, 8u);
        Show(f);
        Said(mark);
        if (picture) Save(f, picture);
    }, 900u);
}

// What the variance guide sees in band C's shadow window, iteration by iteration: the shader run with k a-trous
// iterations, then the buffer read. For each window pixel p: the noise scale the guide divides by, 4 x sqrt(var_p) +
// 1e-4, from the variance image iteration k reads; and the taps of iteration k (5 x 5, 2^k apart, in band C, at p's
// depth) that are brighter, their exact value at least 0.05 above p's: how much brighter they are in the image
// iteration k reads, the brightness weight exp(-|c_p - c_q| / scale) they get, and how many differ by more than the scale.
void GuideAtWork(const std::string& shader)
{
    Case("7. the variance guide at work: band C's shadow window, iteration by iteration", [&] {
        const Gpu g;
        std::printf("    a brighter tap: one on the floor whose exact value is 0.05 or more above\n");
        std::printf("    the pixel's; its weight here is the brightness weight alone\n");
        for (uint32_t k = 0; k < 3u; ++k)
        {
            std::vector<float> v;
            (void)Trace(g, shader, 1u, 8u, k, &v);
            const uint32_t n = W * H, src = (k % 2u == 0u ? 5u : 6u) * n, vsrc = (k % 2u == 0u ? 7u : 8u) * n;
            const int step = 1 << k;
            double scale = 0.0, diff = 0.0, weight = 0.0, taps = 0.0, beyond = 0.0;
            for (uint32_t y = 89u; y < 101u; ++y)
                for (uint32_t x = 160u; x < 172u; ++x)
                {
                    const uint32_t p = y * W + x;
                    const double s = 4.0 * std::sqrt(std::max(double(v[vsrc + p]), 0.0)) + 1e-4;
                    scale += s / 144.0;
                    for (int dy = -2; dy <= 2; ++dy)
                        for (int dx = -2; dx <= 2; ++dx)
                        {
                            const int qx = int(x) + dx * step, qy = int(y) + dy * step;
                            if (qx < 128 || qx >= 192 || qy < 0 || qy >= int(H)) continue;
                            const uint32_t q = uint32_t(qy) * W + uint32_t(qx);
                            if (v[n + q] != v[n + p] || g_exact[q] - g_exact[p] < 0.05) continue;
                            const double d = std::fabs(double(v[src + p]) - double(v[src + q]));
                            diff += d; weight += std::exp(-d / s); taps += 1.0; beyond += d > s ? 1.0 : 0.0;
                        }
                }
            std::printf("    iteration %u, taps %d apart: 4 x noise %.4f; ", k + 1u, step, scale);
            if (taps == 0.0) { std::printf("no brighter tap\n"); continue; }
            std::printf("%.0f brighter taps,\n", taps);
            std::printf("      brighter by %.4f, weight %.4f; beyond 4 x noise: %.0f of %.0f\n", diff / taps,
                        weight / taps, beyond, taps);
        }
    }, 900u);
}
// ---- streams: how far each check's value moves when only the random numbers change ----------------------------------
// expected.spec's image checks, in its order: the region, mean or spread, and the range. Its ranges were set from a first
// run of these streams, with the ranges as they were before (the shadow windows 0.138 0.158, 0.154 0.172, 0.140 0.1535
// and 0.14 0.165; the spreads of bands C and D 0.069 0.078 and 0.066 0.077), in which the windows failed 11, 19, 74 and 1
// of the 200 correct streams (that run is kept as streams-first.out). The last check, band B's box edge, was added
// after that run: the depth weight left out passed every other check.
struct Check { const char* name; uint32_t x0, y0, x1, y1; bool mean; double low, high; };
constexpr Check kChecks[] = {
    {"A mean", 0u, 0u, 64u, 128u, true, 0.252, 0.266},          {"A shadow", 32u, 89u, 44u, 101u, true, 0.111, 0.180},
    {"B shadow", 96u, 89u, 108u, 101u, true, 0.136, 0.179},     {"C shadow", 160u, 89u, 172u, 101u, true, 0.128, 0.176},
    {"D shadow", 224u, 89u, 236u, 101u, true, 0.128, 0.183},    {"C mean", 128u, 0u, 192u, 128u, true, 0.252, 0.266},
    {"A spread", 0u, 0u, 64u, 128u, false, 0.08, 0.097},        {"C spread", 128u, 0u, 192u, 128u, false, 0.069, 0.079},
    {"D spread", 192u, 0u, 256u, 128u, false, 0.066, 0.078},   {"B box edge", 80u, 44u, 83u, 85u, true, 0.37, 0.45}};
constexpr size_t kCheckCount = sizeof kChecks / sizeof kChecks[0];

// Each check's value, as shadertool takes it: (r + g + b) / 3 / 255 a pixel, the mean or the population spread.
std::vector<double> Values(const std::vector<uint8_t>& f)
{
    std::vector<double> v;
    for (const Check& c : kChecks)
    {
        double sum = 0.0, squares = 0.0;
        for (uint32_t y = c.y0; y < c.y1; ++y)
            for (uint32_t x = c.x0; x < c.x1; ++x)
            {
                const size_t i = (size_t(y) * W + x) * 4u;
                const double b = (f[i] + f[i + 1u] + f[i + 2u]) / (3.0 * 255.0);
                sum += b;
                squares += b * b;
            }
        const double n = double((c.x1 - c.x0) * (c.y1 - c.y0)), mean = sum / n;
        v.push_back(c.mean ? mean : std::sqrt(std::max(0.0, squares / n - mean * mean)));
    }
    return v;
}

void Line(const std::string& label, const std::vector<double>& v)
{
    std::printf("    %-18s", label.c_str());
    for (size_t k = 0; k < v.size(); ++k) std::printf(" %.4f", v[k]);
    int failed = 0;
    for (size_t k = 0; k < kCheckCount; ++k) failed += v[k] < kChecks[k].low || v[k] > kChecks[k].high;
    std::printf(" | %d failed\n", failed);
    std::fflush(stdout);
}

// The runs' spread for each check: the range of the values, their mean and standard deviation, and how many standard
// deviations the nearer end of the check's range is from their mean; and how many runs failed it.
std::vector<double> g_down, g_up;                                 // each check's move when every pixel is rounded down, up

void Summary(const char* title, const std::vector<std::vector<double>>& runs)
{
    std::printf("  %s, %zu runs:\n", title, runs.size());
    for (size_t k = 0; k < kCheckCount; ++k)
    {
        double lo = 1e9, hi = -1e9, sum = 0.0, squares = 0.0;
        int failed = 0;
        for (const auto& r : runs)
        {
            lo = std::min(lo, r[k]); hi = std::max(hi, r[k]); sum += r[k]; squares += r[k] * r[k];
            failed += r[k] < kChecks[k].low || r[k] > kChecks[k].high;
        }
        const double n = double(runs.size()), m = sum / n, sd = std::sqrt(std::max(0.0, (squares - n * m * m) / (n - 1.0)));
        const double nearer = std::min(m - kChecks[k].low, kChecks[k].high - m) / sd;
        // The same with the mean moved as rounding every pixel down, or up, moved the reference's own picture.
        const double rounded = g_down.empty() ? nearer : std::min(m + g_down[k] - kChecks[k].low, kChecks[k].high - (m + g_up[k])) / sd;
        std::printf("    %-9s check %.4f to %.4f: %.4f to %.4f, mean %.4f, sd %.5f; the nearer bound %.1f sd from the mean, %.1f rounded; failed in %d\n",
                    kChecks[k].name, kChecks[k].low, kChecks[k].high, lo, hi, m, sd, nearer, rounded, failed);
    }
}

uint32_t PcgHashCpu(uint32_t v)
{
    const uint32_t s = v * 747796405u + 2891336453u, w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u;
    return (w >> 22u) ^ w;
}

// Another generator, for a stream that is not PCG's: a pixel's state is lowbias32 of its index XOR lowbias32 of the
// pass's number XOR a constant with the top bit set, and each draw hashes the state again (Lesson 136's way).
std::string OtherGenerator(const std::string& shader, uint32_t k)
{
    std::string s = Changed(shader, "uint NextUint(inout uint s) { s = s * 747796405u + 2891336453u; const uint w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u; return (w >> 22u) ^ w; }",
                            "uint Lowbias32(uint x) { x ^= x >> 16u; x *= 0x7feb352du; x ^= x >> 15u; x *= 0x846ca68bu; x ^= x >> 16u; return x; }\n"
                            "uint NextUint(inout uint s) { s = Lowbias32(s); return s; }");
    char seed[64];
    std::snprintf(seed, sizeof seed, "0x%08Xu", PcgHashCpu(k) | 0x80000000u);
    return Changed(s, "uint PixelRng(uint x, uint y, uint width, uint frameIndex) { return PcgHash((y * width + x) ^ PcgHash(frameIndex)); }",
                   std::string("uint PixelRng(uint x, uint y, uint width, uint frameIndex) { return Lowbias32((y * width + x) ^ Lowbias32(frameIndex ^ ") + seed + ")); }");
}

void Streams(const std::string& written)
{
    const std::string seedPart = "256u, pc.value);";
    const std::string storeLine = "imageStore(frame, px, vec4(vec3(img.v[(pc.value % 2u == 1u ? kPong : kPing) + index]), 1.0));";
    std::printf("streams: the reference app's shader.comp with only its random numbers changed; 8 frames of 256 x 128\n");
    std::printf("each run's values, in the order of expected.spec's image checks: its means, then its spreads;\n");
    std::printf("then how many checks it failed\n");
    Case("the runs", [&] {
        const Gpu g;
        const size_t mark = g_ids.size();
        std::vector<std::vector<double>> a, b;
        std::printf("  A. the reference's generator, the seed's frame offset by 100 k, k = 1 to 100\n");
        for (uint32_t k = 1u; k <= 100u; ++k)
        {
            a.push_back(Values(Trace(g, Changed(written, seedPart, "256u, pc.value + " + std::to_string(100u * k) + "u);"), 1u, 8u)));
            Line("k " + std::to_string(k), a.back());
        }
        std::printf("  B. another generator, lowbias32 hashed again for every draw, its seed's constant PcgHash(k) with its top\n");
        std::printf("     bit set, k = 1 to 100\n");
        for (uint32_t k = 1u; k <= 100u; ++k)
        {
            b.push_back(Values(Trace(g, OtherGenerator(written, k), 1u, 8u)));
            Line("k " + std::to_string(k), b.back());
        }
        std::printf("  C. the reference's own numbers, each pixel rounded down, then up, to its 8 bits (the specification lets a GPU\n");
        std::printf("     return either of the two nearest values)\n");
        const std::vector<double> nearest = Values(Trace(g, written, 1u, 8u));
        const std::vector<double> down = Values(Trace(g, Changed(written, storeLine, "imageStore(frame, px, vec4(vec3(floor(img.v[(pc.value % 2u == 1u ? kPong : kPing) + index] * 255.0) / 255.0), 1.0));"), 1u, 8u));
        const std::vector<double> up = Values(Trace(g, Changed(written, storeLine, "imageStore(frame, px, vec4(vec3(ceil(img.v[(pc.value % 2u == 1u ? kPong : kPing) + index] * 255.0) / 255.0), 1.0));"), 1u, 8u));
        Line("to the nearest", nearest);
        Line("down", down);
        Line("up", up);
        for (size_t k = 0; k < kCheckCount; ++k) { g_down.push_back(std::min(0.0, down[k] - nearest[k])); g_up.push_back(std::max(0.0, up[k] - nearest[k])); }
        std::printf("summary (\"rounded\": the nearer bound with the mean moved as C's rounding down, or up, moved it)\n");
        Summary("A, other frame offsets", a);
        Summary("B, another generator", b);
        std::vector<std::vector<double>> both = a;
        both.insert(both.end(), b.begin(), b.end());
        Summary("A and B together", both);
        Said(mark);
    }, 72000u);
}
} // namespace

int main(int argc, char** argv)
{
    g_shaders = argc > 1 ? argv[1] : ".";
    g_dir = argc > 2 ? argv[2] : ".";
    const std::string given = Given("shader.comp");
    if (argc > 3 && std::string(argv[3]) == "streams") { Streams(given); return 0; }
    g_exact.resize(W * H);
    double mean = 0.0, squares = 0.0, window = 0.0;
    for (uint32_t y = 0; y < H; ++y)
        for (uint32_t x = 0; x < W; ++x)
        {
            g_exact[y * W + x] = Exact(x, y, true);
            if (x >= 64u) continue;
            mean += g_exact[y * W + x] / 8192.0;
            squares += g_exact[y * W + x] * g_exact[y * W + x] / 8192.0;
            if (y >= 89u && y < 101u && x >= 32u && x < 44u) window += g_exact[y * W + x] / 144.0;
        }
    std::printf("the reference app's shader.comp: Lesson 146's floor, box and 32 lights, 8 frames of one RIS\n");
    std::printf("estimate a pixel, accumulated; A no filter, B 3 passes by depth, C 3 by depth and\n");
    std::printf("variance, D 5 by both\n");
    std::printf("exact: a band's mean %.4f, spread %.4f; the shadow window, band columns 32 to 43,\n", mean,
                std::sqrt(squares - mean * mean));
    std::printf("rows 89 to 100, %.4f\n", window);
    Measured("1. as written", given, "given");
    Measured("2. the variance guide off", Changed(given, "const bool byVariance = band >= 2u;", "const bool byVariance = false;"), "novariance");
    Measured("3. the variance not carried through the passes",
             Changed(given, "img.v[vdst + index] = vsum / (weights * weights);", "img.v[vdst + index] = vp;"), nullptr);
    Measured("4. no accumulation: each frame replaces the last",
             Changed(given, "const float alpha = max(1.0 / (n + 1.0), 0.2);", "const float alpha = 1.0;"), nullptr);
    Measured("5. the variance E[x^2] - E[x], a square missing",
             Changed(given, "sum += w * max(img.v[kSquare + qi] - m * m, 0.0);", "sum += w * max(img.v[kSquare + qi] - m, 0.0);"), nullptr);
    Measured("6. the guide dividing by the variance, not its root",
             Changed(given, "(kSigmaLuminance * sqrt(max(variance, 0.0)) + 1e-4)", "(kSigmaLuminance * max(variance, 0.0) + 1e-4)"), nullptr);
    GuideAtWork(given);
    Case("8. taps from other bands, against the shader as written", [&] {
        const Gpu g;
        const size_t mark = g_ids.size();
        const std::vector<uint8_t> written = Trace(g, given, 1u, 8u);
        const std::vector<uint8_t> f = Trace(g, Changed(given, "bool InBand(ivec2 q, uint band) { return q.x >= int(band * 64u) && q.x < int(band * 64u + 64u) && q.y >= 0 && q.y < 128; }",
                                                        "bool InBand(ivec2 q, uint band) { return q.x >= 0 && q.x < 256 && q.y >= 0 && q.y < 128; }"), 1u, 8u);
        Show(f);
        uint32_t differ = 0u, most = 0u, nearest = 64u, farthest = 0u;
        for (uint32_t i = 0; i < W * H; ++i)
        {
            const uint32_t d = uint32_t(std::abs(int(f[i * 4u]) - int(written[i * 4u])));
            if (d == 0u) continue;
            ++differ;
            most = std::max(most, d);
            const uint32_t x = (i % W) % 64u, edge = std::min(x, 63u - x);   // columns from the band's nearer edge
            nearest = std::min(nearest, edge);
            farthest = std::max(farthest, edge);
        }
        std::printf("    %u pixels differ from the shader as written, by at most %u of 255; from %u to %u columns from their\n", differ, most, nearest, farthest);
        std::printf("    band's nearer edge\n");
        Said(mark);
    }, 900u);
    return 0;
}
