// Lesson 140's measurements, in plain Vulkan with the validation layer: Part 1's shader.comp, a matte floor
// lit only by a small square lamp, seen straight down from below the lamp, 256 x 128; the left half samples the bounce
// from the BRDF, the right half samples the lamp: next event estimation. Each half's mean and spread as RunApps takes
// them, and every pixel against its exact value, worked out from the point-to-rectangle form factor; then the same
// shader changed one way at a time. The shader is read from the folder given (shaders/ here); each
// case in a child process. bash make.sh COURSE SHADERS > make.out. With a third argument, "streams", it measures
// instead how far each check's value moves when only the random numbers change: the same shader in 100 other frames of
// Lesson 139's PixelRng, with 100 seeds of Lesson 136's generator, and rounded down and up. The floor's bottom level holds
// a plate at y = 0.51 (x and z 0.34 to 0.62), as the old app's did; the exact values take its shadow into account. The streams
// also run the shader without its shadow ray, in 100 frames, for the plate's check.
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
#include <tuple>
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


std::string g_shaders;                                            // the folder the written shader is read from

std::string Written(const char* name)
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

// The floor, a square 100 across at y = 0, one instance; the frame traced by the shader passed in, with these push
// constants; the image read back.
std::vector<uint8_t> Trace(const Gpu& g, const std::string& shader, uint32_t maxBounces, uint32_t samples)
{
    Builder b(g);
    const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
    // The floor, and the plate in its bottom level: as the app builds them.
    const float square[] = {-50.f, 0.f, -50.f, 50.f, 0.f, -50.f, 50.f, 0.f, 50.f, -50.f, 0.f, 50.f,
                            0.34f, 0.51f, 0.34f, 0.62f, 0.51f, 0.34f, 0.62f, 0.51f, 0.62f, 0.34f, 0.51f, 0.62f};
    const uint32_t indices[] = {0u, 1u, 2u, 0u, 2u, 3u, 4u, 5u, 6u, 4u, 6u, 7u};
    auto upload = [&](const void* data, size_t bytes) {
        b.keep.push_back(std::make_unique<Buf>(g, bytes, input));
        std::memcpy(b.keep.back()->data, data, bytes);
        return b.keep.back()->at;
    };
    const VkDeviceAddress sv = upload(square, sizeof square), si = upload(indices, sizeof indices);
    const Structure floor = b.Build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, Triangles(sv, 8u, si, true), 4u, 0u);
    // The lamp: x and z from -0.25 to 0.25 at y = 1.
    const float lamp[] = {-0.25f, 1.f, -0.25f, 0.25f, 1.f, -0.25f, 0.25f, 1.f, 0.25f, -0.25f, 1.f, 0.25f};
    const VkDeviceAddress lv = upload(lamp, sizeof lamp), li2 = upload(indices, sizeof indices);
    const uint32_t lampIndices[] = {0u, 1u, 2u, 0u, 2u, 3u};
    const VkDeviceAddress li3 = upload(lampIndices, sizeof lampIndices);
    const Structure light = b.Build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, Triangles(lv, 4u, li3, true), 2u, 0u);
    // Stored as the app stores them: the lamp first, custom index 1, then the floor, custom index 0.
    VkAccelerationStructureInstanceKHR records[2]{};
    for (uint32_t k = 0; k < 2u; ++k)
    {
        const uint32_t custom = 1u - k;
        records[k].transform.matrix[0][0] = records[k].transform.matrix[1][1] = records[k].transform.matrix[2][2] = 1.0f;
        records[k].instanceCustomIndex = custom;
        records[k].mask = 0xFFu;
        records[k].accelerationStructureReference = custom == 0u ? floor.address : light.address;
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

    VkDescriptorSetLayoutBinding bindings[2] = {{0u, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                                {1u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 2u;
    li.pBindings = bindings;
    VkDescriptorSetLayout setLayout{};
    vkCreateDescriptorSetLayout(g.device, &li, nullptr, &setLayout);
    VkDescriptorPoolSize poolSizes[2] = {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u}, {VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u}};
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
    VkWriteDescriptorSet writes[2] = {{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET}, {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, &wa}};
    for (uint32_t k = 0; k < 2u; ++k)
    {
        writes[k].dstSet = set;
        writes[k].dstBinding = k;
        writes[k].descriptorCount = 1u;
        writes[k].descriptorType = bindings[k].descriptorType;
    }
    writes[0].pImageInfo = &imageInfo;
    vkUpdateDescriptorSets(g.device, 2u, writes, 0u, nullptr);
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
        const uint32_t pc[2] = {maxBounces, samples};
        vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_COMPUTE_BIT, 0u, 8u, pc);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        vkCmdDispatch(cb, plan.groups.x, plan.groups.y, plan.groups.z);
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
    return image8;
}

void Save(const std::vector<uint8_t>& f, const std::string& picture)
{
    std::FILE* o = std::fopen((g_dir + "/" + picture + ".rgba").c_str(), "wb");
    std::fwrite(f.data(), 1u, f.size(), o);
    std::fclose(o);
}

// The exact value at a floor point: albedo x L_e x F, F the form factor from a point to the lamp, parallel and 1 above:
// the lamp split into four rectangles at the point's foot, each by the closed form for a corner rectangle.
double Corner(double a, double b)                                 // a rectangle a by b, its corner above the point, height 1
{
    const double ra = std::sqrt(1.0 + a * a), rb = std::sqrt(1.0 + b * b);
    return (a / ra * std::atan(b / ra) + b / rb * std::atan(a / rb)) / (2.0 * 3.14159265358979);
}
double Signed(double x, double z) { return (x < 0 ? -1.0 : 1.0) * (z < 0 ? -1.0 : 1.0) * Corner(std::fabs(x), std::fabs(z)); }
double Unoccluded(double px, double pz)
{
    const double x0 = -0.25 - px, x1 = 0.25 - px, z0 = -0.25 - pz, z1 = 0.25 - pz;
    const double f = Signed(x1, z1) - Signed(x0, z1) - Signed(x1, z0) + Signed(x0, z0);
    return 0.5 * 8.0 * f;
}
// The plate: y = 0.51, x and z from 0.34 to 0.62. A floor point's exact value with it: the form factor's value less
// what the plate hides, (1 / pi) / d^4 (f x L_e x cos x cos' x area / d^2 at height 1) averaged over the lamp, summed
// over the cells of a 400 x 400 midpoint grid whose line to the floor point passes through the plate. A point all of
// whose cells are hidden is exactly 0.
constexpr double kPlateY = 0.51, kPlateLo = 0.34, kPlateHi = 0.62;
bool Hidden(double px, double pz, double lx, double lz)
{
    const double x = px + kPlateY * (lx - px), z = pz + kPlateY * (lz - pz);
    return x >= kPlateLo && x <= kPlateHi && z >= kPlateLo && z <= kPlateHi;
}
double Exact(double px, double pz)
{
    // Quick test: where the lines to the lamp's corners cross y = 0.51 bounds where any line crosses it.
    const double xa = px + kPlateY * (-0.25 - px), xb = px + kPlateY * (0.25 - px), za = pz + kPlateY * (-0.25 - pz), zb = pz + kPlateY * (0.25 - pz);
    if (xb < kPlateLo || xa > kPlateHi || zb < kPlateLo || za > kPlateHi) return Unoccluded(px, pz);
    constexpr int n = 400;
    double hidden = 0.0;
    int count = 0;
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
        {
            const double lx = -0.25 + (i + 0.5) * 0.5 / n, lz = -0.25 + (j + 0.5) * 0.5 / n;
            if (!Hidden(px, pz, lx, lz)) continue;
            const double d2 = 1.0 + (lx - px) * (lx - px) + (lz - pz) * (lz - pz);
            hidden += (1.0 / 3.14159265358979) / (d2 * d2);
            ++count;
        }
    if (count == n * n) return 0.0;
    return std::max(0.0, Unoccluded(px, pz) - hidden / (double(n) * n));
}

void Show(const std::vector<uint8_t>& f)
{
    for (int half = 0; half < 2; ++half)
    {
        double sum = 0.0, squares = 0.0, error = 0.0;
        int white = 0;
        for (uint32_t y = 0; y < H; ++y)
            for (uint32_t x = half * W / 2u; x < (half + 1u) * W / 2u; ++x)
            {
                const uint8_t* p = &f[(y * W + x) * 4u];
                const double v = (p[0] + p[1] + p[2]) / (3.0 * 255.0);
                sum += v;
                squares += v * v;
                const double lx = (double(x % 128u) + 0.5) / 128.0 * 2.0 - 1.0, lz = (double(y) + 0.5) / 128.0 * 2.0 - 1.0;
                const double e = Exact(lx, lz);
                error += (v - e) * (v - e);
                white += p[0] == 255u;
            }
        const double mean = sum / 16384.0;
        std::printf("    %s mean %.4f, spread %.4f; %d pixels white\n", half == 0 ? "BRDF half:" : "NEE half: ", mean,
                    std::sqrt(std::max(0.0, squares / 16384.0 - mean * mean)), white);
        std::printf("      off the exact values by %.4f (root mean square)\n", std::sqrt(error / 16384.0));
    }
    std::printf("    (192, 64) %d; (130, 2) %d; (64, 64) %d; (254, 126) %d\n", f[(64u * W + 192u) * 4u], f[(2u * W + 130u) * 4u],
                f[(64u * W + 64u) * 4u], f[(126u * W + 254u) * 4u]);
}

void Measured(const char* title, const std::string& shader, uint32_t samples, const char* picture)
{
    Case(title, [&] {
        const Gpu g;
        const size_t mark = g_ids.size();
        const std::vector<uint8_t> f = Trace(g, shader, 1u, samples);
        Show(f);
        Said(mark);
        if (picture) Save(f, picture);
    }, 600u);
}
// ---- streams: how far each check's value moves when only the random numbers change ----------------------------------

uint32_t HashCpu(uint32_t x) { x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16; return x; }

struct Check { const char* name; double low, high; bool pixel; };
const Check kChecks[] = {{"pixel (192, 64)", 69.0, 81.0, true}, {"pixel (130, 2)", 5.0, 15.0, true},
                         {"NEE half mean", 0.130, 0.139, false}, {"BRDF half mean", 0.126, 0.148, false},
                         {"BRDF spread", 0.16, 0.22, false}, {"NEE spread", 0.055, 0.075, false},
                         {"pixel (254, 126)", 0.0, 3.0, true}};
constexpr size_t kCount = sizeof kChecks / sizeof kChecks[0];

// The values a check might read, in this order: pixel (192, 64)'s red, pixel (130, 2)'s, the right
// half's mean, the left half's mean and spread, the right half's spread, pixel (254, 126)'s red.
std::vector<double> Values(const std::vector<uint8_t>& f)
{
    double mean[2], spread[2];
    for (int half = 0; half < 2; ++half)
    {
        double sum = 0.0, squares = 0.0;
        for (uint32_t y = 0; y < H; ++y)
            for (uint32_t x = half * W / 2u; x < (half + 1u) * W / 2u; ++x)
            {
                const uint8_t* p = &f[(y * W + x) * 4u];
                const double b = (p[0] + p[1] + p[2]) / (3.0 * 255.0);
                sum += b;
                squares += b * b;
            }
        mean[half] = sum / 16384.0;
        spread[half] = std::sqrt(std::max(0.0, squares / 16384.0 - mean[half] * mean[half]));
    }
    return {double(f[(64u * W + 192u) * 4u]), double(f[(2u * W + 130u) * 4u]), mean[1], mean[0], spread[0], spread[1],
            double(f[(126u * W + 254u) * 4u])};
}

void Line(const char* label, const std::vector<double>& v)
{
    std::printf("    %-18s", label);
    for (size_t k = 0; k < v.size(); ++k) std::printf(kChecks[k].pixel ? " %3.0f" : " %.4f", v[k]);
    std::printf("\n");
}

// Each check over a set of runs: its lowest and highest value, their mean and standard deviation, and how many standard
// deviations lie between that mean and the nearer of the check's bounds.
void Summary(const char* label, const std::vector<std::vector<double>>& runs)
{
    std::printf("  %s, %zu runs:\n", label, runs.size());
    for (size_t c = 0; c < kCount; ++c)
    {
        double lo = 1e9, hi = -1e9, sum = 0.0, squares = 0.0;
        for (const auto& r : runs) { lo = std::min(lo, r[c]); hi = std::max(hi, r[c]); sum += r[c]; squares += r[c] * r[c]; }
        const double n = double(runs.size()), mean = sum / n, sd = std::sqrt(std::max(0.0, (squares - n * mean * mean) / (n - 1.0)));
        const double room = std::min(mean - kChecks[c].low, kChecks[c].high - mean);
        std::printf(kChecks[c].pixel ? "    %-16s check %g to %g: %.0f to %.0f, mean %.1f, sd %.2f; "
                                     : "    %-16s check %g to %g: %.4f to %.4f, mean %.4f, sd %.5f; ",
                    kChecks[c].name, kChecks[c].low, kChecks[c].high, lo, hi, mean, sd);
        if (sd > 0.0) std::printf("the nearer bound %.1f sd from the mean\n", room / sd);
        else std::printf("the same in every run\n");
    }
}

void Streams(const std::string& written)
{
    const std::string seedLine = "uint state = PixelRng(uint(px.x), uint(px.y), uint(size.x), 0u);";
    const std::string floatLine = "float NextFloat(inout uint s) { return float(NextUint(s) >> 8u) * (1.0 / 16777216.0); }";
    const std::string storeLine = "imageStore(frame, px, vec4(vec3(sum / float(pc.samples)), 1.0));";
    const std::string hash =
        "uint Hash(uint x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }\n"
        "float NextFloat(inout uint s) { s = Hash(s); return float(s >> 8u) * (1.0 / 16777216.0); }";
    const uint32_t K = std::getenv("STREAMS") ? uint32_t(std::atoi(std::getenv("STREAMS"))) : 100u;
    std::printf("streams: Part 1's shader with only its random numbers changed; 256 x 128, 16 samples\n");
    std::printf("each run's values, in this order: pixel (192, 64)'s red, pixel (130, 2)'s, the\n");
    std::printf("right half's mean, the left half's mean and spread, the right half's spread, pixel (254, 126)'s red\n");
    Case("the runs", [&] {
        const Gpu g;
        const size_t mark = g_ids.size();
        std::vector<std::vector<double>> frames, seeds, all;
        std::printf("  A. Lesson 139's PixelRng as written, in frame k in place of frame 0, k = 1 to %u\n", K);
        for (uint32_t k = 1u; k <= K; ++k)
        {
            char c[96];
            std::snprintf(c, sizeof c, "uint state = PixelRng(uint(px.x), uint(px.y), uint(size.x), %uu);", k);
            frames.push_back(Values(Trace(g, Changed(written, seedLine, c), 1u, 16u)));
            std::snprintf(c, sizeof c, "k %u", k);
            Line(c, frames.back());
        }
        std::printf("  B. Lesson 136's generator (Hash, a state hashed again for each number), each pixel's seed\n");
        std::printf("     Hash(x * 9781 ^ y * 6271 ^ c), c = hash(k) with its top bit set, k = 1 to %u\n", K);
        for (uint32_t k = 1u; k <= K; ++k)
        {
            char c[112];
            std::snprintf(c, sizeof c, "uint state = Hash(uint(px.x) * 9781u ^ uint(px.y) * 6271u ^ 0x%08Xu);", HashCpu(k) | 0x80000000u);
            seeds.push_back(Values(Trace(g, Changed(Changed(written, floatLine, hash), seedLine, c), 1u, 16u)));
            std::snprintf(c, sizeof c, "k %u", k);
            Line(c, seeds.back());
        }
        std::printf("  C. the reference's own numbers, each pixel rounded down, then up, to its 8 bits (the specification lets a GPU\n");
        std::printf("     return either of the two nearest values)\n");
        Line("to the nearest", Values(Trace(g, written, 1u, 16u)));
        Line("down", Values(Trace(g, Changed(written, storeLine, "imageStore(frame, px, vec4(vec3(floor(sum / float(pc.samples) * 255.0) / 255.0), 1.0));"), 1u, 16u)));
        Line("up", Values(Trace(g, Changed(written, storeLine, "imageStore(frame, px, vec4(vec3(ceil(sum / float(pc.samples) * 255.0) / 255.0), 1.0));"), 1u, 16u)));
        // The mistake the plate is for: no shadow ray, every lamp point counted as seen, in the same 100 frames.
        std::printf("  D. no shadow ray (every lamp point counted as seen), in frame k, k = 1 to %u\n", K);
        std::vector<std::vector<double>> noShadow;
        const std::string noRay = Changed(written, "const bool visible = Trace(p, w, d * (1.0 - 1e-4), ts) == 0u;", "const bool visible = true;");
        for (uint32_t k = 1u; k <= K; ++k)
        {
            char c[96];
            std::snprintf(c, sizeof c, "uint state = PixelRng(uint(px.x), uint(px.y), uint(size.x), %uu);", k);
            noShadow.push_back(Values(Trace(g, Changed(noRay, seedLine, c), 1u, 16u)));
            std::snprintf(c, sizeof c, "k %u", k);
            Line(c, noShadow.back());
        }
        Line("D rounded down", Values(Trace(g, Changed(noRay, storeLine, "imageStore(frame, px, vec4(vec3(floor(sum / float(pc.samples) * 255.0) / 255.0), 1.0));"), 1u, 16u)));
        all = frames;
        all.insert(all.end(), seeds.begin(), seeds.end());
        std::printf("summary\n");
        Summary("A, other frames of PixelRng", frames);
        Summary("B, Lesson 136's generator", seeds);
        Summary("A and B together", all);
        Summary("D, no shadow ray (the mistake)", noShadow);
        Said(mark);
    }, 7200u);
}
} // namespace

int main(int argc, char** argv)
{
    g_shaders = argc > 1 ? argv[1] : ".";
    g_dir = argc > 2 ? argv[2] : ".";
    const std::string written = Written("shader.comp");
    if (argc > 3 && std::string(argv[3]) == "streams") { Streams(written); return 0; }
    std::printf("Part 1's shader.comp; a floor, albedo 0.5, under a lamp 0.5 square, emission 8, 1 above\n");
    std::printf("256 x 128, 16 samples; left: BRDF sampling, right: next event estimation\n");
    double exactMean = 0.0;
    for (uint32_t y = 0; y < 128u; ++y)
        for (uint32_t x = 0; x < 128u; ++x) exactMean += Exact((x + 0.5) / 64.0 - 1.0, (y + 0.5) / 64.0 - 1.0) / 16384.0;
    std::printf("exact: mean %.4f; at (64, 64) %.4f, %.1f of 255; at (2, 2) %.4f, %.1f of 255\n", exactMean,
                Exact(1.0 / 128.0, 1.0 / 128.0), Exact(1.0 / 128.0, 1.0 / 128.0) * 255.0, Exact(-1.0 + 5.0 / 128.0, -1.0 + 5.0 / 128.0),
                Exact(-1.0 + 5.0 / 128.0, -1.0 + 5.0 / 128.0) * 255.0);
    // The rest of Steps 1 and 2, worked out from the same formulas: the exact half's spread and its far corner; and one
    // sample's spread each way at two floor points. BRDF sampling brings back albedo x L_e = 4 with chance F, the form
    // factor, else 0; next event estimation brings back f L_e cos cos' area / d^2 = (1 / pi) / d^4 at height 1, d^2 =
    // 1 + dx^2 + dz^2, over points uniform on the lamp (a 1000 x 1000 midpoint sum).
    double exactSquares = 0.0;
    for (uint32_t y = 0; y < 128u; ++y)
        for (uint32_t x = 0; x < 128u; ++x) exactSquares += std::pow(Exact((x + 0.5) / 64.0 - 1.0, (y + 0.5) / 64.0 - 1.0), 2.0) / 16384.0;
    std::printf("exact: the half's spread %.4f; the far corner, pixel (0, 0), %.4f\n",
                std::sqrt(exactSquares - exactMean * exactMean), Exact(-1.0 + 1.0 / 128.0, -1.0 + 1.0 / 128.0));
    for (const auto& [name, px, pz] : {std::tuple<const char*, double, double>{"the lamp's centre", 0.0, 0.0},
                                       std::tuple<const char*, double, double>{"pixel (64, 64)", 1.0 / 128.0, 1.0 / 128.0},
                                       std::tuple<const char*, double, double>{"pixel (2, 2)", -1.0 + 5.0 / 128.0, -1.0 + 5.0 / 128.0}})
    {
        double s1 = 0.0, s2 = 0.0, lo = 1e9, hi = 0.0;
        for (int i = 0; i < 1000; ++i)
            for (int j = 0; j < 1000; ++j)
            {
                const double dx = -0.25 + (i + 0.5) / 2000.0 - px, dz = -0.25 + (j + 0.5) / 2000.0 - pz, d2 = 1.0 + dx * dx + dz * dz;
                const double v = (1.0 / 3.14159265358979) / (d2 * d2);
                s1 += v; s2 += v * v; lo = std::min(lo, v); hi = std::max(hi, v);
            }
        s1 /= 1e6; s2 /= 1e6;
        const double F = Exact(px, pz) / 4.0, brdf = 4.0 * std::sqrt(F * (1.0 - F)), nee = std::sqrt(s2 - s1 * s1);
        std::printf("under %s: hit %.2f%%; one sample's spread: BRDF %.3f, NEE %.4f\n", name, 100.0 * F, brdf, nee);
        std::printf("  NEE %.0f times less, its samples %.3f to %.3f; 16 bounces all miss %.1f%%\n", brdf / nee, lo, hi,
                    100.0 * std::pow(1.0 - F, 16.0));
    }
    // The plate: where its shadow falls on the half, against the floor without it.
    {
        int black = 0, darker = 0;
        for (uint32_t y = 0; y < 128u; ++y)
            for (uint32_t x = 0; x < 128u; ++x)
            {
                const double px = (x + 0.5) / 64.0 - 1.0, pz = (y + 0.5) / 64.0 - 1.0, e = Exact(px, pz);
                black += e == 0.0;
                darker += Unoccluded(px, pz) - e > 1.0 / 255.0;
            }
        const double c = (126.5) / 64.0 - 1.0;
        std::printf("the plate (y 0.51, x and z 0.34 to 0.62): %d pixels of a half exactly 0, %d darkened by more than 1/255;\n", black, darker);
        std::printf("  pixel (126, 126) of a half, (254, 126) of the frame: exact %.4f, %.1f of 255 (without the plate %.4f)\n",
                    Exact(c, c), Exact(c, c) * 255.0, Unoccluded(c, c));
    }
    Measured("1. as written", written, 16u, "given");
    Measured("2. 256 samples", written, 256u, "many");
    const std::string add = "if (visible && cosTheta > 0.0 && cosThetaLamp > 0.0) sum += f * kEmission * cosTheta * cosThetaLamp * kLampArea / d2;";
    Measured("3. the lamp counted twice: the bounce adds it too",
             Changed(written, "      Trace(p, b, 100.0, tb);                                      // hits the lamp or escapes: adds nothing here",
                     "      if (Trace(p, b, 100.0, tb) == 2u) sum += kAlbedo * kEmission;"), 16u, nullptr);
    Measured("4. the shadow ray all the way to the lamp",
             Changed(written, "const bool visible = Trace(p, w, d * (1.0 - 1e-4), ts) == 0u;", "const bool visible = Trace(p, w, d, ts) == 0u;"), 16u, nullptr);
    Measured("5. cos(theta') left out",
             Changed(written, add, "if (visible && cosTheta > 0.0 && cosThetaLamp > 0.0) sum += f * kEmission * cosTheta * kLampArea / d2;"), 16u, nullptr);
    Measured("6. d where d squared belongs",
             Changed(written, add, "if (visible && cosTheta > 0.0 && cosThetaLamp > 0.0) sum += f * kEmission * cosTheta * cosThetaLamp * kLampArea / d;"), 16u, nullptr);
    Measured("7. the lamp's area left out",
             Changed(written, add, "if (visible && cosTheta > 0.0 && cosThetaLamp > 0.0) sum += f * kEmission * cosTheta * cosThetaLamp / d2;"), 16u, nullptr);
    // Four changes that pass every check: what they do to each half.
    Measured("8. no shadow ray: every lamp point counted as seen",
             Changed(written, "const bool visible = Trace(p, w, d * (1.0 - 1e-4), ts) == 0u;", "const bool visible = true;"), 16u, nullptr);
    Measured("9. the lamp point from one random number",
             Changed(written, "      const vec3 onLamp = vec3(-kLampHalf + 2.0 * kLampHalf * NextFloat(state), kLampHeight, -kLampHalf + 2.0 * kLampHalf * NextFloat(state));",
                     "      const float u = NextFloat(state);\n      const vec3 onLamp = vec3(-kLampHalf + 2.0 * kLampHalf * u, kLampHeight, -kLampHalf + 2.0 * kLampHalf * u);"), 16u, nullptr);
    Measured("10. the floor point not offset",
             Changed(written, "const vec3 p = OffsetRayOrigin(eye + vec3(0, -1, 0) * t, vec3(0, 1, 0));", "const vec3 p = eye + vec3(0, -1, 0) * t;"), 16u, nullptr);
    Measured("11. the bounce left out of the right half",
             Changed(written, "      // The path goes on, but if its bounce hits the lamp, that light was already counted by the next event.\n      const vec3 b = CosineDirection(state);\n      float tb;\n      Trace(p, b, 100.0, tb);                                      // hits the lamp or escapes: adds nothing here\n", ""), 16u, nullptr);
    return 0;
}
