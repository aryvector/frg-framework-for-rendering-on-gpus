// Lesson 147's measurements, in plain Vulkan with the validation layer: Part 1's shader.comp (renders/shaders), a floor
// and box, checkered, seen from two eyes 0.6 apart: pass 0 renders frame 0's colour and depth into a 128 x 128 history
// image; pass 1 renders frame 1 and classes each pixel by where its surface was in frame 0. Every pixel's class is also
// worked out on the CPU with exact visibility, the box's own faces tested; the two compared, and the shader changed one
// way at a time. The shader is read from the folder given (renders/shaders); each case in a child process of its own.
// Built and run by make.py: python make.py <your course folder> > make.out 2> words.out
#include <vulkan/vulkan.h>
#include <shaderc/shaderc.h>
#include "childprobe.hpp"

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
bool g_syncValidation = false;                                   // the layer's synchronization validation on, in this case
bool g_barrierBetween = true;                                    // the barrier between pass 0 and pass 1 recorded
bool g_boxTransform = true;                                      // the box's instance scaled and moved, as Part 1's scene has it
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


using childprobe::Case;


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
        // Synchronization validation, when asked for: the structure, and its extension beside debug utils.
        const char* instanceExts[2] = {VK_EXT_DEBUG_UTILS_EXTENSION_NAME, VK_EXT_VALIDATION_FEATURES_EXTENSION_NAME};
        const VkValidationFeatureEnableEXT syncOn = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
        VkValidationFeaturesEXT features{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT};
        features.enabledValidationFeatureCount = 1u;
        features.pEnabledValidationFeatures = &syncOn;
        if (g_syncValidation)
        {
            ici.pNext = &features;
            ici.enabledExtensionCount = 2u;
            ici.ppEnabledExtensionNames = instanceExts;
        }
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


std::string g_shaders;                                            // the folder the shader is read from: renders/shaders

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
// constants; the image read back.
std::vector<uint8_t> Trace(const Gpu& g, const std::string& shader, uint32_t maxBounces, uint32_t samples)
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
    if (g_boxTransform)
    {
        records[1].transform.matrix[0][0] = 0.5f;
        records[1].transform.matrix[1][1] = 0.15f;
        records[1].transform.matrix[1][3] = 0.4f;
        records[1].transform.matrix[2][2] = 0.35f;
    }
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
    // The history: 128 x 128, two 32-bit floats a pixel, frame 0's colour and its distance from frame 0's eye.
    VkImageCreateInfo hi = ii;
    hi.format = VK_FORMAT_R32G32_SFLOAT;
    hi.extent = {128u, 128u, 1u};
    hi.usage = VK_IMAGE_USAGE_STORAGE_BIT;
    VkImage history{};
    vkCreateImage(g.device, &hi, nullptr, &history);
    VkMemoryRequirements hr;
    vkGetImageMemoryRequirements(g.device, history, &hr);
    VkMemoryAllocateInfo hai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    hai.allocationSize = hr.size;
    for (uint32_t i = 0; i < 32u; ++i)
        if (hr.memoryTypeBits & (1u << i)) { hai.memoryTypeIndex = i; break; }
    VkDeviceMemory historyMemory{};
    vkAllocateMemory(g.device, &hai, nullptr, &historyMemory);
    vkBindImageMemory(g.device, history, historyMemory, 0u);
    VkImageViewCreateInfo hvi = vi;
    hvi.image = history;
    hvi.format = VK_FORMAT_R32G32_SFLOAT;
    VkImageView historyView{};
    vkCreateImageView(g.device, &hvi, nullptr, &historyView);

    VkDescriptorSetLayoutBinding bindings[3] = {{0u, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                                {1u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                                {2u, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 3u;
    li.pBindings = bindings;
    VkDescriptorSetLayout setLayout{};
    vkCreateDescriptorSetLayout(g.device, &li, nullptr, &setLayout);
    VkDescriptorPoolSize poolSizes[2] = {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2u}, {VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u}};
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
    VkDescriptorImageInfo imageInfo{VK_NULL_HANDLE, view, VK_IMAGE_LAYOUT_GENERAL};
    VkWriteDescriptorSetAccelerationStructureKHR wa{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR};
    wa.accelerationStructureCount = 1u;
    wa.pAccelerationStructures = &tlas.handle;
    VkDescriptorImageInfo historyInfo{VK_NULL_HANDLE, historyView, VK_IMAGE_LAYOUT_GENERAL};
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
    writes[2].pImageInfo = &historyInfo;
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
    (void)maxBounces;

    Submit(g, [&](VkCommandBuffer cb) {
        VkImageMemoryBarrier2 ib{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        ib.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
        ib.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        ib.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        ib.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        ib.newLayout = VK_IMAGE_LAYOUT_GENERAL;
        ib.image = image;
        ib.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        VkImageMemoryBarrier2 hb = ib;
        hb.image = history;
        hb.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
        const VkImageMemoryBarrier2 both[2] = {ib, hb};
        VkDependencyInfo first{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        first.imageMemoryBarrierCount = 2u;
        first.pImageMemoryBarriers = both;
        vkCmdPipelineBarrier2(cb, &first);
        VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d.imageMemoryBarrierCount = 1u;
        d.pImageMemoryBarriers = &ib;
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0u, 1u, &set, 0u, nullptr);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        // Pass 0, frame 0 into the history; its writes before pass 1's reads; pass 1, frame 1. 16 x 16 groups of 8 x 8 each.
        const uint32_t pass0[2] = {0u, samples};
        vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_COMPUTE_BIT, 0u, 8u, pass0);
        vkCmdDispatch(cb, 16u, 16u, 1u);
        VkMemoryBarrier2 between{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        between.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        between.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        between.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        between.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
        VkDependencyInfo mid{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        mid.memoryBarrierCount = 1u;
        mid.pMemoryBarriers = &between;
        if (g_barrierBetween) vkCmdPipelineBarrier2(cb, &mid);
        const uint32_t pass1[2] = {1u, samples};
        vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_COMPUTE_BIT, 0u, 8u, pass1);
        vkCmdDispatch(cb, 16u, 16u, 1u);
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
        mb.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
        mb.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        mb.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
        mb.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
        VkDependencyInfo d2{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d2.memoryBarrierCount = 1u;
        d2.pMemoryBarriers = &mb;
        vkCmdPipelineBarrier2(cb, &d2);
    });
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
    vkDestroyImageView(g.device, historyView, nullptr);
    vkDestroyImage(g.device, history, nullptr);
    vkFreeMemory(g.device, historyMemory, nullptr);
    return image8;
}

void Save(const std::vector<uint8_t>& f, const std::string& picture)
{
    std::FILE* o = std::fopen((g_dir + "/" + picture + ".rgba").c_str(), "wb");
    std::fwrite(f.data(), 1u, f.size(), o);
    std::fclose(o);
}

// The CPU's frames, in double: the same eyes, target, field of view and pixel centres as the shader.
struct V3 { double x, y, z; };
V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V3 operator*(V3 a, double k) { return {a.x * k, a.y * k, a.z * k}; }
double Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 Norm(V3 a) { return a * (1.0 / std::sqrt(Dot(a, a))); }
V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
const V3 kEye0{-0.3, 1.6, 2.2}, kEye1{0.3, 1.6, 2.2}, kTarget{0.0, 0.2, 0.0};
const double kTan = std::tan(50.0 * 3.14159265358979 / 180.0 * 0.5);
V3 Forward() { return Norm(kTarget - (kEye0 + kEye1) * 0.5); }
V3 Right() { return Norm(Cross(Forward(), {0, 1, 0})); }
V3 Up() { return Cross(Right(), Forward()); }

// The box, x [-0.5, 0.5], y [0.25, 0.55], z [-0.35, 0.35] (or -1 to 1 in each, when its transform is left out): where
// the ray from o along d enters it, or -1.
double BoxEntry(V3 o, V3 d)
{
    const double lo[3] = {g_boxTransform ? -0.5 : -1.0, g_boxTransform ? 0.25 : -1.0, g_boxTransform ? -0.35 : -1.0};
    const double hi[3] = {g_boxTransform ? 0.5 : 1.0, g_boxTransform ? 0.55 : 1.0, g_boxTransform ? 0.35 : 1.0};
    const double oo[3] = {o.x, o.y, o.z}, dd[3] = {d.x, d.y, d.z};
    double t0 = 0.0, t1 = 1e30;
    for (int a = 0; a < 3; ++a)
    {
        if (std::fabs(dd[a]) < 1e-15) { if (oo[a] < lo[a] || oo[a] > hi[a]) return -1.0; continue; }
        double u = (lo[a] - oo[a]) / dd[a], v = (hi[a] - oo[a]) / dd[a];
        if (u > v) std::swap(u, v);
        t0 = std::max(t0, u);
        t1 = std::min(t1, v);
        if (t0 > t1) return -1.0;
    }
    return t0;
}

// The first surface from the eye along d, floor or box: its distance, or -1.
double First(V3 eye, V3 d)
{
    const double box = BoxEntry(eye, d), floor = d.y < 0.0 ? -eye.y / d.y : -1.0;
    if (box >= 0.0 && (floor < 0.0 || box < floor)) return box;
    return floor;
}

// A pixel of frame 1, classed exactly: 2 off-screen (nothing hit, or outside frame 0), 0 disoccluded (frame 0's eye sees
// something nearer along the way to it), 1 valid.
int ExactClass(uint32_t x, uint32_t y)
{
    const double u = (2.0 * (x + 0.5) / 128.0 - 1.0) * kTan, v = (1.0 - 2.0 * (y + 0.5) / 128.0) * kTan;
    const V3 d = Norm(Forward() + Right() * u + Up() * v);
    const double t = First(kEye1, d);
    if (t < 0.0) return 2;
    const V3 p = kEye1 + d * t, q = p - kEye0;
    const double z = Dot(q, Forward()), ou = Dot(q, Right()) / z / kTan, ov = Dot(q, Up()) / z / kTan;
    const double ox = std::floor((ou + 1.0) * 0.5 * 128.0 - 0.5 + 0.5), oy = std::floor((1.0 - ov) * 0.5 * 128.0 - 0.5 + 0.5);
    if (ox < 0.0 || oy < 0.0 || ox >= 128.0 || oy >= 128.0) return 2;
    const double dist = std::sqrt(Dot(q, q)), seen = First(kEye0, Norm(q));
    return seen < dist * (1.0 - 1e-6) ? 0 : 1;
}

// What Show adds after the counts: nothing; the disagreements by kind and frame 0's distances; the hidden floor's
// window classed on the CPU.
enum class Extra { None, Disagreements, Window };

// The classes the GPU drew, against the CPU's; the right half's error; the checks' windows.
void Show(const std::vector<uint8_t>& f, Extra extra = Extra::None)
{
    int gpu[3] = {}, cpu[3] = {}, agree = 0, pair[3][3] = {};
    double error = 0.0;
    for (uint32_t y = 0; y < H; ++y)
        for (uint32_t x = 0; x < 128u; ++x)
        {
            const uint8_t v = f[(y * W + x) * 4u];
            const int c = v == 255u ? 2 : v == 0u ? 0 : 1, e = ExactClass(x, y);
            ++gpu[c];
            ++cpu[e];
            ++pair[c][e];
            agree += c == e;
            error += f[(y * W + x + 128u) * 4u] / 255.0 / 16384.0;
        }
    auto window = [&](uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1) {
        double s = 0.0;
        for (uint32_t y = y0; y < y1; ++y)
            for (uint32_t x = x0; x < x1; ++x) s += f[(y * W + x) * 4u] / 255.0;
        return s / double((x1 - x0) * (y1 - y0));
    };
    std::printf("    the GPU:  %5d valid, %4d disoccluded, %4d off-screen\n", gpu[1], gpu[0], gpu[2]);
    std::printf("    the CPU:  %5d valid, %4d disoccluded, %4d off-screen; they agree on %d\n", cpu[1], cpu[0], cpu[2], agree);
    std::printf("    the left half's mean %.4f; the right half's, the history's error, %.4f\n", window(0u, 0u, 128u, 128u), error);
    std::printf("    windows: new floor %.3f; floor %.3f; hidden floor %.3f, its error %.3f\n", window(111u, 29u, 127u, 45u),
                window(0u, 0u, 24u, 24u), window(75u, 40u, 81u, 48u), window(203u, 40u, 209u, 48u));
    if (extra == Extra::Disagreements)
    {
        std::printf("    where they differ: GPU disoccluded, CPU valid %d; GPU valid, CPU disoccluded %d;\n", pair[0][1], pair[1][0]);
        std::printf("      any other pair %d\n", 16384 - agree - pair[0][1] - pair[1][0]);
        double lo = 1e30, hi = 0.0;
        for (uint32_t y = 0; y < 128u; ++y)
            for (uint32_t x = 0; x < 128u; ++x)
            {
                const double u = (2.0 * (x + 0.5) / 128.0 - 1.0) * kTan, v = (1.0 - 2.0 * (y + 0.5) / 128.0) * kTan;
                const double t = First(kEye0, Norm(Forward() + Right() * u + Up() * v));
                if (t >= 0.0) { lo = std::min(lo, t); hi = std::max(hi, t); }
            }
        std::printf("    frame 0's distances to what it saw, on the CPU: %.2f to %.2f\n", lo, hi);
    }
    if (extra == Extra::Window)
    {
        int win[3] = {};
        for (uint32_t y = 40u; y < 48u; ++y)
            for (uint32_t x = 75u; x < 81u; ++x) ++win[ExactClass(x, y)];
        std::printf("    the hidden floor's window on the CPU, the box -1 to 1: %d off-screen,\n", win[2]);
        std::printf("      %d disoccluded, %d valid\n", win[0], win[1]);
    }
}

// The truncated shader once more, its right half marking, in red, green and blue, where int(old) is not the nearest
// pixel across, not the nearest row, and where the nearest pixel is off the image: what the GPU fetched, counted by the
// class it drew.
void Moved(const char* title, const std::string& truncated)
{
    Case(title, [&] {
        const Gpu g;
        const size_t mark = g_ids.size();
        std::string marked = Changed(truncated, "float cls = 1.0, err = 0.0;", "float cls = 1.0, err = 0.0; vec3 mark = vec3(0.0);");
        marked = Changed(marked, "const ivec2 op = ivec2(old);",
                         "const ivec2 op = ivec2(old); const ivec2 nearest = ivec2(floor(old + 0.5));\n"
                         "    mark = vec3(float(op.x != nearest.x), float(op.y != nearest.y),\n"
                         "                float(any(lessThan(nearest, ivec2(0))) || any(greaterThanEqual(nearest, ivec2(128)))));");
        marked = Changed(marked, "imageStore(frame, px + ivec2(128, 0), vec4(vec3(err), 1.0));", "imageStore(frame, px + ivec2(128, 0), vec4(mark, 1.0));");
        const std::vector<uint8_t> f = Trace(g, marked, 1u, 1u);
        int moved[3] = {}, across = 0, down = 0, edge[3] = {};
        for (uint32_t y = 0; y < H; ++y)
            for (uint32_t x = 0; x < 128u; ++x)
            {
                const uint8_t v = f[(y * W + x) * 4u], *m = &f[(y * W + x + 128u) * 4u];
                const int c = v == 255u ? 2 : v == 0u ? 0 : 1;
                if (m[2] > 127u) { ++edge[c]; continue; }
                if (m[0] > 127u || m[1] > 127u) ++moved[c];
                across += m[0] > 127u;
                down += m[1] > 127u;
            }
        std::printf("    the pixel fetched not the nearest: %d pixels, %d a column off, %d a row\n",
                    moved[0] + moved[1] + moved[2], across, down);
        std::printf("      of them %d came out valid, %d disoccluded\n", moved[1], moved[0]);
        std::printf("    nearest pixel off the image, truncated on it: %d, now %d valid, %d disoccluded\n",
                    edge[0] + edge[1], edge[1], edge[0]);
        Said(mark);
    }, 600u);
}

void Measured(const char* title, const std::string& shader, const char* picture, Extra extra = Extra::None)
{
    Case(title, [&] {
        const Gpu g;
        const size_t mark = g_ids.size();
        const std::vector<uint8_t> f = Trace(g, shader, 1u, 1u);
        Show(f, extra);
        Said(mark);
        if (picture) Save(f, picture);
    }, 600u);
}
} // namespace

// The machine, printed last: the first GPU (the one Gpu() takes), its driver, and the validation layer's version.
void Machine()
{
    uint32_t count = 0u;
    vkEnumerateInstanceLayerProperties(&count, nullptr);
    std::vector<VkLayerProperties> layers(count);
    vkEnumerateInstanceLayerProperties(&count, layers.data());
    uint32_t layer = 0u;
    for (const VkLayerProperties& l : layers)
        if (std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation") == 0) layer = l.specVersion;
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    VkInstance instance{};
    if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) std::exit(1);
    uint32_t n = 1u;
    VkPhysicalDevice physical{};
    vkEnumeratePhysicalDevices(instance, &n, &physical);
    VkPhysicalDeviceDriverProperties driver{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES};
    VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &driver};
    vkGetPhysicalDeviceProperties2(physical, &p2);
    const uint32_t v = p2.properties.apiVersion;
    std::printf("the GPU: %s, Vulkan %u.%u.%u, driver %s %s; validation layer %u.%u.%u\n", p2.properties.deviceName,
                VK_API_VERSION_MAJOR(v), VK_API_VERSION_MINOR(v), VK_API_VERSION_PATCH(v), driver.driverName,
                driver.driverInfo, VK_API_VERSION_MAJOR(layer), VK_API_VERSION_MINOR(layer), VK_API_VERSION_PATCH(layer));
    vkDestroyInstance(instance, nullptr);
}

int main(int argc, char** argv)
{
    g_shaders = argc > 1 ? argv[1] : ".";
    g_dir = argc > 2 ? argv[2] : ".";
    const std::string given = Given("shader.comp");
    std::printf("Part 1's shader.comp; a floor and a box, checkered; the eye moves 0.6 right\n");
    std::printf("left: the classes, valid grey, disoccluded black, off-screen white; right: 4 x error\n");
    Measured("1. as written", given, "given", Extra::Disagreements);
    Measured("2. no depth test", Changed(given, "if (h.y < 0.0 || abs(h.y - expected) > 0.01 * expected) {", "if (h.y < 0.0) {"), "nodepth");
    Measured("3. projected with frame 1's eye", Changed(given, "const vec2 old = Project(kEye0, p);", "const vec2 old = Project(kEye1, p);"), nullptr);
    Measured("4. an absolute depth tolerance, 0.000001",
             Changed(given, "abs(h.y - expected) > 0.01 * expected", "abs(h.y - expected) > 0.000001"), nullptr);
    const std::string truncated = Changed(given, "const ivec2 op = ivec2(floor(old + 0.5));", "const ivec2 op = ivec2(old);");
    Measured("5. the old position truncated, not rounded", truncated, nullptr);
    Moved("   the same, marked where the pixel fetched is not the nearest", truncated);
    // An absolute tolerance of a sensible size, 1% of 3; no barrier between the passes, with the layer's
    // synchronization validation on (in this child process only); the box's transform left out, the CPU's box too.
    Measured("6. an absolute depth tolerance, 0.03",
             Changed(given, "abs(h.y - expected) > 0.01 * expected", "abs(h.y - expected) > 0.03"), nullptr);
    g_syncValidation = true;
    g_barrierBetween = false;
    Measured("7. no barrier between the passes; synchronization validation on", given, nullptr);
    g_barrierBetween = true;
    Measured("8. as written, synchronization validation on", given, nullptr);
    g_syncValidation = false;
    g_boxTransform = false;
    Measured("9. the box's transform left out; the CPU's box -1 to 1 too", given, nullptr, Extra::Window);
    Machine();
    return 0;
}
