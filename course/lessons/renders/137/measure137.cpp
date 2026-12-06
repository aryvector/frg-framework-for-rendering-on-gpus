// Lesson 137's measurements, in plain Vulkan with the validation layer: Part 1's shader.comp (shaders/ here), a glossy floor
// (a normalised Phong lobe, exponent 64, reflectance 0.25) under Lesson 135's sky, seen straight down, 256 x 128; the left
// half's directions cosine-weighted, the right half's drawn from the lobe. Each half's mean and spread are taken as
// RunApps takes them; then the same shader changed one way at a time. The shader is read from the folder given
// (renders/shaders); each case in a child process of its own. bash make.sh COURSE > make.out 2> words.out
// With a third argument, "streams", it measures instead how far each check's value moves when only the random numbers
// change: the same shader with 100 other seed constants, with 100 streams of Lesson 139's PCG, and rounded down and up.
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
    const float square[] = {-50.f, 0.f, -50.f, 50.f, 0.f, -50.f, 50.f, 0.f, 50.f, -50.f, 0.f, 50.f};
    const uint32_t indices[] = {0u, 1u, 2u, 0u, 2u, 3u};
    auto upload = [&](const void* data, size_t bytes) {
        b.keep.push_back(std::make_unique<Buf>(g, bytes, input));
        std::memcpy(b.keep.back()->data, data, bytes);
        return b.keep.back()->at;
    };
    const VkDeviceAddress sv = upload(square, sizeof square), si = upload(indices, sizeof indices);
    const Structure floor = b.Build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, Triangles(sv, 4u, si, true), 2u, 0u);
    VkAccelerationStructureInstanceKHR record{};
    record.transform.matrix[0][0] = record.transform.matrix[1][1] = record.transform.matrix[2][2] = 1.0f;
    record.mask = 0xFFu;
    record.accelerationStructureReference = floor.address;
    const Structure tlas = b.Build(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, Instances(upload(&record, sizeof record)), 1u, 0u);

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

// A half's mean and spread, as RunApps's region checks take them: each pixel's (r + g + b) / (3 x 255); the mean of
// those, and their standard deviation over the half.
void Show(const std::vector<uint8_t>& f)
{
    for (int half = 0; half < 2; ++half)
    {
        double sum = 0.0, squares = 0.0;
        for (uint32_t y = 0; y < H; ++y)
            for (uint32_t x = half * W / 2u; x < (half + 1u) * W / 2u; ++x)
            {
                const uint8_t* p = &f[(y * W + x) * 4u];
                const double v = (p[0] + p[1] + p[2]) / (3.0 * 255.0);
                sum += v;
                squares += v * v;
            }
        const double mean = sum / 16384.0;
        std::printf("    %s mean %.4f, spread %.4f\n", half == 0 ? "cosine half:" : "lobe half:  ", mean,
                    std::sqrt(std::max(0.0, squares / 16384.0 - mean * mean)));
    }
    std::printf("    (64, 64) %d; (192, 64) %d\n", f[(64u * W + 64u) * 4u], f[(64u * W + 192u) * 4u]);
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
const Check kChecks[] = {{"cosine half mean", 0.238, 0.256, false}, {"cosine spread", 0.050, 0.075, false},
                         {"lobe half mean", 0.240, 0.249, false}, {"lobe spread", 0.0, 0.004, false}};
constexpr size_t kCount = sizeof kChecks / sizeof kChecks[0];

// The values the expected.spec's image checks read, in its order: each half's mean, then its spread.
std::vector<double> Values(const std::vector<uint8_t>& f)
{
    std::vector<double> v;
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
        const double mean = sum / 16384.0;
        v.push_back(mean);
        v.push_back(std::sqrt(std::max(0.0, squares / 16384.0 - mean * mean)));
    }
    return v;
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
    const std::string seedLine = "uint state = Hash(uint(px.x) * 9781u ^ uint(px.y) * 6271u ^ 0x9E3779B9u);";
    const std::string randomLine = "float Random(inout uint state) { state = Hash(state); return float(state >> 8) * (1.0 / 16777216.0); }";
    const std::string storeLine = "imageStore(frame, px, vec4(vec3(sum / float(pc.samples)), 1.0));";
    const std::string pcg =
        "uint PcgHash(uint v) { const uint s = v * 747796405u + 2891336453u; const uint w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u; return (w >> 22u) ^ w; }\n"
        "float Random(inout uint state) { state = state * 747796405u + 2891336453u; uint w = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;"
        " w = (w >> 22u) ^ w; return float(w >> 8u) * (1.0 / 16777216.0); }";
    const uint32_t K = std::getenv("STREAMS") ? uint32_t(std::atoi(std::getenv("STREAMS"))) : 100u;
    std::printf("streams: the reference shader with only its random numbers changed; 256 x 128, 256 samples\n");
    std::printf("each run's values, in the order of expected.spec's image checks: the cosine half's mean and spread, the lobe\n");
    std::printf("half's mean and spread\n");
    Case("the runs", [&] {
        const Gpu g;
        const size_t mark = g_ids.size();
        std::vector<std::vector<double>> seeds, pcgs, all;
        std::printf("  A. the reference's generator, the seed's constant 0x9E3779B9 replaced by hash(k) with its top bit set, k = 1 to %u\n", K);
        for (uint32_t k = 1u; k <= K; ++k)
        {
            char c[32];
            std::snprintf(c, sizeof c, "0x%08Xu);", HashCpu(k) | 0x80000000u);
            seeds.push_back(Values(Trace(g, Changed(written, "0x9E3779B9u);", c), 1u, 256u)));
            std::snprintf(c, sizeof c, "k %u", k);
            Line(c, seeds.back());
        }
        std::printf("  B. Lesson 139's PCG: each pixel's stream PcgHash((y x width + x) ^ PcgHash(k)), k = 1 to %u\n", K);
        for (uint32_t k = 1u; k <= K; ++k)
        {
            char c[96];
            std::snprintf(c, sizeof c, "uint state = PcgHash((uint(px.y) * uint(size.x) + uint(px.x)) ^ PcgHash(%uu));", k);
            pcgs.push_back(Values(Trace(g, Changed(Changed(written, randomLine, pcg), seedLine, c), 1u, 256u)));
            std::snprintf(c, sizeof c, "k %u", k);
            Line(c, pcgs.back());
        }
        std::printf("  C. the reference's own numbers, each pixel rounded down, then up, to its 8 bits (the specification lets a GPU\n");
        std::printf("     return either of the two nearest values)\n");
        Line("to the nearest", Values(Trace(g, written, 1u, 256u)));
        Line("down", Values(Trace(g, Changed(written, storeLine, "imageStore(frame, px, vec4(vec3(floor(sum / float(pc.samples) * 255.0) / 255.0), 1.0));"), 1u, 256u)));
        Line("up", Values(Trace(g, Changed(written, storeLine, "imageStore(frame, px, vec4(vec3(ceil(sum / float(pc.samples) * 255.0) / 255.0), 1.0));"), 1u, 256u)));
        all = seeds;
        all.insert(all.end(), pcgs.begin(), pcgs.end());
        std::printf("summary\n");
        Summary("A, other seed constants", seeds);
        Summary("B, Lesson 139's PCG", pcgs);
        Summary("A and B together", all);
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
    // The exact answer and one sample's spread in each half, from the formulas: rho = 0.25, n = 64.
    const double rho = 0.25, n = 64.0, exact = rho * (n + 2.0) / (n + 3.0);
    const double cosineSquare = std::pow(rho * (n + 2.0) / 2.0, 2.0) / (n + 2.0);              // E[(rho (n+2)/2 c^(n+1))^2]
    const double lobeSquare = std::pow(rho * (n + 2.0) / (n + 1.0), 2.0) * (n + 1.0) / (n + 5.0); // E[(rho (n+2)/(n+1) c^2)^2]
    std::printf("Part 1's shader.comp; a glossy floor, n 64, rho 0.25; 256 x 128; 256 samples\n");
    std::printf("exact: %.4f at every pixel, %.1f of 255\n", exact, exact * 255.0);
    std::printf("one sample's spread: cosine-weighted %.3f, from the lobe %.4f\n", std::sqrt(cosineSquare - exact * exact),
                std::sqrt(lobeSquare - exact * exact));
    std::printf("over the square root of 256: %.4f and %.5f\n",
                std::sqrt(cosineSquare - exact * exact) / 16.0, std::sqrt(lobeSquare - exact * exact) / 16.0);
    Measured("1. as written", written, 256u, "given");
    Measured("2. lobe directions weighed with the cosine pdf",
             Changed(written, "pdf = (kShininess + 1.0) / (2.0 * kPi) * pow(w.y, kShininess); }", "pdf = w.y / kPi; }"), 256u, nullptr);
    Measured("3. the lobe's pdf without its normalisation",
             Changed(written, "pdf = (kShininess + 1.0) / (2.0 * kPi) * pow(w.y, kShininess); }", "pdf = pow(w.y, kShininess); }"), 256u, nullptr);
    Measured("4. the lobe's pdf normalised with n, not n + 1",
             Changed(written, "pdf = (kShininess + 1.0) / (2.0 * kPi) * pow(w.y, kShininess); }", "pdf = kShininess / (2.0 * kPi) * pow(w.y, kShininess); }"), 256u, nullptr);
    Measured("5. the cosine term left out of the weight",
             Changed(written, "sum += Brdf(w.y) * incoming * w.y / pdf;", "sum += Brdf(w.y) * incoming / pdf;"), 256u, nullptr);
    Measured("6. cosine-weighted directions in both halves",
             Changed(written, "if (lobeHalf) { w = LobeDirection(state);", "if (false) { w = LobeDirection(state);"), 256u, nullptr);
    Measured("7. 16 samples a pixel", written, 16u, "sixteen");
    // A GPU may round a colour down to its 8 bits, not to the nearest (the specification allows either of the two
    // nearest values): the same two mistakes, each pixel rounded down.
    const std::string store = "imageStore(frame, px, vec4(vec3(sum / float(pc.samples)), 1.0));";
    const std::string down = "imageStore(frame, px, vec4(vec3(floor(sum / float(pc.samples) * 255.0) / 255.0), 1.0));";
    Measured("8. as written, each pixel rounded down", Changed(written, store, down), 256u, nullptr);
    Measured("9. the lobe's pdf normalised with n, each pixel rounded down",
             Changed(Changed(written, "pdf = (kShininess + 1.0) / (2.0 * kPi) * pow(w.y, kShininess); }", "pdf = kShininess / (2.0 * kPi) * pow(w.y, kShininess); }"), store, down), 256u, nullptr);
    Measured("10. the cosine term left out of the weight, each pixel rounded down",
             Changed(Changed(written, "sum += Brdf(w.y) * incoming * w.y / pdf;", "sum += Brdf(w.y) * incoming / pdf;"), store, down), 256u, nullptr);
    // Lesson 136's stuck pixel: the seed without its constant, as written and as changed; pixel (0, 0) and its half.
    for (const auto& [title, shader] : {std::pair<const char*, std::string>{"11. pixel (0, 0), as written", written},
                                        std::pair<const char*, std::string>{"12. pixel (0, 0), the seed without its constant",
                                            Changed(written, "uint state = Hash(uint(px.x) * 9781u ^ uint(px.y) * 6271u ^ 0x9E3779B9u);",
                                                    "uint state = Hash(uint(px.x) * 9781u ^ uint(px.y) * 6271u);")}})
        Case(title, [&] {
            const Gpu g;
            const size_t mark = g_ids.size();
            const std::vector<uint8_t> f = Trace(g, shader, 1u, 256u);
            Show(f);
            std::printf("    (0, 0) %d\n", f[0]);
            Said(mark);
        }, 600u);
    // Two changes that pass every check: what they do to each half.
    Measured("13. the cosine pdf written 1 / pi",
             Changed(written, "else          { w = CosineDirection(state); pdf = w.y / kPi; }", "else          { w = CosineDirection(state); pdf = 1.0 / kPi; }"), 256u, nullptr);
    Measured("14. the bounce from the hit point itself, not offset",
             Changed(written, "const vec3 hitPoint = OffsetRayOrigin(eye + vec3(0, -1, 0) * rayQueryGetIntersectionTEXT(q, true), vec3(0, 1, 0));",
                     "const vec3 hitPoint = eye + vec3(0, -1, 0) * rayQueryGetIntersectionTEXT(q, true);"), 256u, nullptr);
    // The same two mistakes and the reference, each pixel rounded up: the third rounding the specification allows.
    const std::string up = "imageStore(frame, px, vec4(vec3(ceil(sum / float(pc.samples) * 255.0) / 255.0), 1.0));";
    Measured("15. as written, each pixel rounded up", Changed(written, store, up), 256u, nullptr);
    Measured("16. the lobe's pdf normalised with n, each pixel rounded up",
             Changed(Changed(written, "pdf = (kShininess + 1.0) / (2.0 * kPi) * pow(w.y, kShininess); }", "pdf = kShininess / (2.0 * kPi) * pow(w.y, kShininess); }"), store, up), 256u, nullptr);
    Measured("17. the cosine term left out of the weight, each pixel rounded up",
             Changed(Changed(written, "sum += Brdf(w.y) * incoming * w.y / pdf;", "sum += Brdf(w.y) * incoming / pdf;"), store, up), 256u, nullptr);
    return 0;
}
