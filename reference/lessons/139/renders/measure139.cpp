// Lesson 139's measurements, in plain Vulkan with the validation layer: renders/shaders/random.comp, the engine's PCG in
// GLSL, writing four bands of one 256 x 128 image; each band's mean and spread, band A against the engine's own numbers on
// the CPU; then the shader's generator changed one way at a time. And on the CPU, the repeated seeds of the old seed and of
// PixelRng's. Each case in a child process of its own. bash make.sh COURSE > make.out 2> words.out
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

#include <PathTracing/Random.hpp>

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
        case VK_ERROR_LAYER_NOT_PRESENT: return "VK_ERROR_LAYER_NOT_PRESENT";
        case VK_ERROR_EXTENSION_NOT_PRESENT: return "VK_ERROR_EXTENSION_NOT_PRESENT";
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
        if (const VkResult r = vkCreateInstance(&ici, nullptr, &instance); r != VK_SUCCESS)
        {
            std::printf("    vkCreateInstance failed: %s (is the validation layer on VK_LAYER_PATH?)\n", Name(r));
            std::exit(1);
        }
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
        if (const VkResult r = vkCreateDevice(physical, &di, nullptr, &device); r != VK_SUCCESS)
        {
            std::printf("    vkCreateDevice failed: %s\n", Name(r));
            std::exit(1);
        }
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


std::string g_shaders;

std::string Given(const char* name)
{
    std::ifstream f(g_shaders + "/" + name);
    std::stringstream t;
    t << f.rdbuf();
    if (t.str().empty()) { std::printf("could not read %s\n", name); std::exit(1); }
    return t.str();
}

std::string Changed(const std::string& shader, const std::string& from, const std::string& to)
{
    const size_t p = shader.find(from);
    if (p == std::string::npos || shader.find(from, p + 1u) != std::string::npos) { std::printf("not once: %s\n", from.c_str()); std::exit(1); }
    return shader.substr(0, p) + to + shader.substr(p + from.size());
}

constexpr uint32_t W = 256u, H = 128u;

void AllCommands(VkCommandBuffer cb)                              // every earlier command's writes, before any later access
{
    VkMemoryBarrier2 mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    mb.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    mb.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT;
    mb.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    mb.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.memoryBarrierCount = 1u;
    d.pMemoryBarriers = &mb;
    vkCmdPipelineBarrier2(cb, &d);
}

std::vector<uint8_t> Draw(const Gpu& g, const std::string& shaderText)
{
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
    VkDeviceMemory memory{};
    vkAllocateMemory(g.device, &ai, nullptr, &memory);
    vkBindImageMemory(g.device, image, memory, 0u);
    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = image;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = VK_FORMAT_R8G8B8A8_UNORM;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    VkImageView view{};
    vkCreateImageView(g.device, &vi, nullptr, &view);
    Buf out(g, W * H * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
    const VkDescriptorSetLayoutBinding binding{0u, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 1u;
    li.pBindings = &binding;
    VkDescriptorSetLayout setLayout{};
    vkCreateDescriptorSetLayout(g.device, &li, nullptr, &setLayout);
    const VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u};
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpi.maxSets = 1u;
    dpi.poolSizeCount = 1u;
    dpi.pPoolSizes = &size;
    VkDescriptorPool dpool{};
    vkCreateDescriptorPool(g.device, &dpi, nullptr, &dpool);
    VkDescriptorSetAllocateInfo sai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    sai.descriptorPool = dpool;
    sai.descriptorSetCount = 1u;
    sai.pSetLayouts = &setLayout;
    VkDescriptorSet set{};
    vkAllocateDescriptorSets(g.device, &sai, &set);
    VkDescriptorImageInfo info{VK_NULL_HANDLE, view, VK_IMAGE_LAYOUT_GENERAL};
    VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    write.dstSet = set;
    write.descriptorCount = 1u;
    write.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
    write.pImageInfo = &info;
    vkUpdateDescriptorSets(g.device, 1u, &write, 0u, nullptr);
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.setLayoutCount = 1u;
    pli.pSetLayouts = &setLayout;
    VkPipelineLayout layout{};
    vkCreatePipelineLayout(g.device, &pli, nullptr, &layout);
    VkShaderModule module = Module(g.device, Compile(shaderText.c_str(), shaderc_compute_shader));
    VkPipeline pipeline{};
    VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, module, "main", nullptr};
    cpi.layout = layout;
    vkCreateComputePipelines(g.device, VK_NULL_HANDLE, 1u, &cpi, nullptr, &pipeline);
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
        vkCmdDispatch(cb, W / 8u, H / 8u, 1u);
        AllCommands(cb);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        copy.imageExtent = {W, H, 1u};
        vkCmdCopyImageToBuffer(cb, image, VK_IMAGE_LAYOUT_GENERAL, out.buffer, 1u, &copy);
        AllCommands(cb);
    });
    const auto* px = static_cast<const uint8_t*>(out.data);
    std::vector<uint8_t> result(px, px + W * H * 4u);
    vkDestroyPipeline(g.device, pipeline, nullptr);
    vkDestroyShaderModule(g.device, module, nullptr);
    vkDestroyPipelineLayout(g.device, layout, nullptr);
    vkDestroyDescriptorPool(g.device, dpool, nullptr);
    vkDestroyDescriptorSetLayout(g.device, setLayout, nullptr);
    vkDestroyImageView(g.device, view, nullptr);
    vkDestroyImage(g.device, image, nullptr);
    vkFreeMemory(g.device, memory, nullptr);
    return result;
}

void Show(const std::vector<uint8_t>& f)
{
    const char* names[4] = {"A", "B", "C", "D"};
    for (uint32_t band = 0; band < 4u; ++band)
    {
        double sum = 0.0, squares = 0.0;
        for (uint32_t y = 0; y < H; ++y)
            for (uint32_t x = band * 64u; x < (band + 1u) * 64u; ++x)
            {
                const double v = f[(y * W + x) * 4u] / 255.0;
                sum += v;
                squares += v * v;
            }
        const double mean = sum / 8192.0;
        std::printf("    band %s: mean %.4f, spread %.4f\n", names[band], mean, std::sqrt(std::max(0.0, squares / 8192.0 - mean * mean)));
    }
    int exact = 0, worst = 0;
    for (uint32_t y = 0; y < H; ++y)
        for (uint32_t x = 0; x < 64u; ++x)
        {
            FRG::PathTracing::Rng rng = FRG::PathTracing::PixelRng(x, y, W, 0u);
            const int want = int(std::lround(FRG::PathTracing::NextFloat(rng) * 255.0f));
            const int d = std::abs(int(f[(y * W + x) * 4u]) - want);
            exact += d == 0;
            worst = std::max(worst, d);
        }
    std::printf("    band A against the CPU's PixelRng, in 8 bits: %d of 8192 equal, worst off by %d\n", exact, worst);
    // Band B, each pixel against the one on its right: 0 if the frames' streams are independent of the pixel's neighbour's.
    std::vector<double> l, r;
    for (uint32_t y = 0; y < H; ++y)
        for (uint32_t x = 64u; x < 127u; ++x) { l.push_back(f[(y * W + x) * 4u] / 255.0); r.push_back(f[(y * W + x + 1u) * 4u] / 255.0); }
    double ml = 0, mr = 0;
    for (size_t i = 0; i < l.size(); ++i) { ml += l[i]; mr += r[i]; }
    ml /= double(l.size()); mr /= double(r.size());
    double slr = 0, sll = 0, srr = 0;
    for (size_t i = 0; i < l.size(); ++i) { slr += (l[i] - ml) * (r[i] - mr); sll += (l[i] - ml) * (l[i] - ml); srr += (r[i] - mr) * (r[i] - mr); }
    std::printf("    band B, each pixel and its right neighbour: correlation %.3f\n", sll > 0 && srr > 0 ? slr / std::sqrt(sll * srr) : 1.0);
    std::printf("    pixel (0, 0) %d; (1, 0) %d\n", f[0], f[4]);
}

// Lessons 134 to 138's hash, on the CPU, as the variants below put it in the shader.
uint32_t OldHash(uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu; x ^= x >> 16;
    return x;
}

// Band D's spread in float, as the shader computes it before the image rounds it, over 64 blocks of 64 by 128 pixels,
// rows 128 k to 128 k + 127 of a 256-wide image, columns 192 to 255: how far one block's spread strays by chance.
template <class First>
void BlockSpreads(const char* name, First first)
{
    std::vector<double> spreads;
    for (uint32_t k = 0; k < 64u; ++k)
    {
        double sum = 0.0, squares = 0.0;
        for (uint32_t y = 128u * k; y < 128u * k + 128u; ++y)
            for (uint32_t x = 192u; x < 256u; ++x)
            {
                const double v = 0.5 + 2.0 * (first(x, y) - 0.5) * (first(x + 1u, y) - 0.5);
                sum += v;
                squares += v * v;
            }
        const double mean = sum / 8192.0;
        spreads.push_back(std::sqrt(squares / 8192.0 - mean * mean));
    }
    double m = 0.0, s = 0.0;
    for (double v : spreads) m += v;
    m /= 64.0;
    for (double v : spreads) s += (v - m) * (v - m);
    std::printf("  %-9s the image %.4f; mean %.4f, deviation %.4f, %.4f to %.4f\n", (std::string(name) + ":").c_str(), spreads[0], m,
                std::sqrt(s / 63.0), *std::min_element(spreads.begin(), spreads.end()), *std::max_element(spreads.begin(), spreads.end()));
}

// "Within chance" for every number the bands give: each band as the shader computes it, in float, over 64 blocks of 64 by
// 128 pixels, rows 128 k to 128 k + 127 of a 256-wide image, the band's own 64 columns. Block 0 is the image itself. For
// each band its mean and spread, and for band B the correlation of each pixel with its right neighbour: the image's
// value, then the mean and deviation over the 64 blocks.
template <class Seed, class Next>
void WithinChance(const char* name, Seed seed, Next next)
{
    std::vector<double> means[4], spreads[4], correlations;
    for (uint32_t k = 0; k < 64u; ++k)
    {
        std::vector<float> v(128u * 256u);
        for (uint32_t y = 0; y < 128u; ++y)
            for (uint32_t x = 0; x < 256u; ++x)
            {
                const uint32_t row = 128u * k + y, band = x / 64u;
                float value = 0.0f;
                if (band == 0u) { uint32_t s = seed(x, row, 0u); value = next(s); }
                else if (band == 1u)
                {
                    float sum = 0.0f;
                    for (uint32_t f = 0; f < 64u; ++f) { uint32_t s = seed(x, row, f); sum += next(s); }
                    value = sum / 64.0f;
                }
                else if (band == 2u)
                {
                    uint32_t s = seed(x, row, 0u);
                    float sum = 0.0f;
                    for (uint32_t d = 0; d < 64u; ++d) sum += next(s);
                    value = sum / 64.0f;
                }
                else
                {
                    uint32_t s = seed(x, row, 0u), r = seed(x + 1u, row, 0u);
                    value = 0.5f + 2.0f * (next(s) - 0.5f) * (next(r) - 0.5f);
                }
                v[y * 256u + x] = value;
            }
        for (uint32_t band = 0; band < 4u; ++band)
        {
            double sum = 0.0, squares = 0.0;
            for (uint32_t y = 0; y < 128u; ++y)
                for (uint32_t x = band * 64u; x < band * 64u + 64u; ++x) { sum += v[y * 256u + x]; squares += double(v[y * 256u + x]) * v[y * 256u + x]; }
            const double mean = sum / 8192.0;
            means[band].push_back(mean);
            spreads[band].push_back(std::sqrt(squares / 8192.0 - mean * mean));
        }
        double ml = 0.0, mr = 0.0, slr = 0.0, sll = 0.0, srr = 0.0;
        for (uint32_t y = 0; y < 128u; ++y)
            for (uint32_t x = 64u; x < 127u; ++x) { ml += v[y * 256u + x]; mr += v[y * 256u + x + 1u]; }
        ml /= 8064.0; mr /= 8064.0;
        for (uint32_t y = 0; y < 128u; ++y)
            for (uint32_t x = 64u; x < 127u; ++x)
            {
                const double l = v[y * 256u + x] - ml, r = v[y * 256u + x + 1u] - mr;
                slr += l * r; sll += l * l; srr += r * r;
            }
        correlations.push_back(slr / std::sqrt(sll * srr));
    }
    auto Over = [](const std::vector<double>& values, double& m, double& d) {
        m = 0.0;
        for (double x : values) m += x;
        m /= double(values.size());
        d = 0.0;
        for (double x : values) d += (x - m) * (x - m);
        d = std::sqrt(d / double(values.size() - 1u));
    };
    const char* names[4] = {"A", "B", "C", "D"};
    for (uint32_t band = 0; band < 4u; ++band)
    {
        double m1, d1, m2, d2;
        Over(means[band], m1, d1);
        Over(spreads[band], m2, d2);
        std::printf("  %-9s band %s: mean %.4f, blocks %.4f +- %.4f; spread %.4f, blocks %.4f +- %.4f\n", name, names[band],
                    means[band][0], m1, d1, spreads[band][0], m2, d2);
    }
    double m, d;
    Over(correlations, m, d);
    std::printf("  %-9s band B's neighbours: correlation %.3f, blocks %.3f +- %.3f\n", name, correlations[0], m, d);
}

void Measured(const char* title, const std::string& shader)
{
    Case(title, [&] {
        const Gpu g;
        const size_t mark = g_ids.size();
        Show(Draw(g, shader));
        Said(mark);
    }, 300u);
}
} // namespace

int main(int argc, char** argv)
{
    g_shaders = argc > 1 ? argv[1] : "shaders";
    const std::string given = Given("random.comp");
    // On the CPU: how many pixels' seeds repeat an earlier pixel's.
    for (const auto& [w, h] : {std::pair<uint32_t, uint32_t>{1920u, 1080u}, std::pair<uint32_t, uint32_t>{3840u, 2160u}})
    {
        std::vector<uint32_t> old, pcg;
        for (uint32_t y = 0; y < h; ++y)
            for (uint32_t x = 0; x < w; ++x)
            {
                old.push_back(x * 9781u ^ y * 6271u ^ 0x9E3779B9u);
                pcg.push_back(FRG::PathTracing::PixelRng(x, y, w, 0u).state);
            }
        std::printf("%u x %u, %u pixels: repeated seeds, the old %llu, PixelRng's %llu\n", w, h, w * h,
                    static_cast<unsigned long long>(FRG::PathTracing::CountRepeatedSeeds(old)), static_cast<unsigned long long>(FRG::PathTracing::CountRepeatedSeeds(pcg)));
        // The old seeds' groups: how many pixels have a seed some other pixel also has, and the largest group.
        std::sort(old.begin(), old.end());
        uint64_t shared = 0u, largest = 1u;
        for (size_t i = 0; i < old.size();)
        {
            size_t j = i + 1u;
            while (j < old.size() && old[j] == old[i]) ++j;
            if (j - i > 1u) shared += j - i;
            largest = std::max<uint64_t>(largest, j - i);
            i = j;
        }
        std::printf("    the old: %llu pixels share their seed with another, at most %llu one seed\n",
                    static_cast<unsigned long long>(shared), static_cast<unsigned long long>(largest));
    }
    {
        std::vector<uint32_t> old;
        for (uint32_t y = 0; y < 128u; ++y)
            for (uint32_t x = 0; x < 256u; ++x) old.push_back(x * 9781u ^ y * 6271u ^ 0x9E3779B9u);
        std::printf("256 x 128, the image below: repeated seeds, the old %llu\n",
                    static_cast<unsigned long long>(FRG::PathTracing::CountRepeatedSeeds(old)));
    }
    std::printf("band D's spread in float on the CPU, 64 blocks of 64 x 128 pixels:\n");
    BlockSpreads("PixelRng", [](uint32_t x, uint32_t y) { FRG::PathTracing::Rng r = FRG::PathTracing::PixelRng(x, y, 256u, 0u); return double(FRG::PathTracing::NextFloat(r)); });
    BlockSpreads("the old", [](uint32_t x, uint32_t y) {
        return double(FRG::PathTracing::ToUnitFloat(OldHash(OldHash(x * 9781u ^ y * 6271u ^ 0x9E3779B9u)))); });
    std::printf("random.comp, 256 x 128, 4 bands of 64 columns; spreads 0.2887, 0.0361, 0.0361, 0.1667\n");
    const std::string oldHash = "uint OldHash(uint x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }\n";
    Measured("1. as given", given);
    // Lessons 134 to 138's generator: the seed hashed from x * 9781 ^ y * 6271 ^ the frame's * 26699 ^ a constant, each
    // number the state hashed again.
    const std::string oldNext = "uint NextUint(inout uint state) { state = OldHash(state); return state; }\n";
    std::string old = Changed(given, "uint NextUint(inout uint state) {\n  state = state * 747796405u + 2891336453u;\n  const uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;\n  return (word >> 22u) ^ word;\n}\n",
                              oldHash + oldNext);
    old = Changed(old, "uint PixelRng(uint x, uint y, uint width, uint frameIndex) { return PcgHash((y * width + x) ^ PcgHash(frameIndex)); }",
                  "uint PixelRng(uint x, uint y, uint width, uint frameIndex) { return OldHash(x * 9781u ^ y * 6271u ^ frameIndex * 26699u ^ 0x9E3779B9u); }");
    Measured("2. Lessons 134 to 138's generator", old);
    Measured("3. Lessons 134 to 138's generator without its constant",
             Changed(old, "^ frameIndex * 26699u ^ 0x9E3779B9u); }", "^ frameIndex * 26699u); }"));
    Measured("4. the frame left out of the seed",
             Changed(given, "return PcgHash((y * width + x) ^ PcgHash(frameIndex)); }", "return PcgHash(y * width + x); }"));
    Measured("5. the frame XORed in, not hashed",
             Changed(given, "return PcgHash((y * width + x) ^ PcgHash(frameIndex)); }", "return PcgHash((y * width + x) ^ frameIndex); }"));
    Measured("6. re-seeded before every draw in band C",
             Changed(given, "for (uint k = 0u; k < 64u; ++k) sum += NextFloat(s);", "for (uint k = 0u; k < 64u; ++k) { s = PixelRng(x, y, w, 0u); sum += NextFloat(s); }"));
    Measured("7. a plain LCG seeded with the pixel index, the frame XORed in unhashed",
             Changed(Changed(given, "uint PixelRng(uint x, uint y, uint width, uint frameIndex) { return PcgHash((y * width + x) ^ PcgHash(frameIndex)); }",
                             "uint PixelRng(uint x, uint y, uint width, uint frameIndex) { return (y * width + x) ^ frameIndex; }"),
                     "  const uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;\n  return (word >> 22u) ^ word;\n}\nfloat",
                     "  return state;\n}\nfloat"));
    // How far a hashed frame moves a pixel: frame f gives pixel i the frame-0 stream of pixel i ^ d, d = PcgHash(f) ^
    // PcgHash(0). Over every i, i ^ d is nearest i when d's top bit is set in i and its other bits clear: 2^k - (d - 2^k)
    // away, 2^k d's top bit.
    uint64_t nearest = ~0ull;
    uint32_t at = 0u;
    for (uint32_t f = 1u; f <= 4096u; ++f)
    {
        const uint32_t d = FRG::PathTracing::PcgHash(f) ^ FRG::PathTracing::PcgHash(0u);
        uint64_t top = 1u;
        while (top * 2u <= d) top *= 2u;
        const uint64_t gap = top - (d - top);
        if (gap < nearest) { nearest = gap; at = f; }
    }
    std::printf("frames 1 to 4096: a pixel gets frame 0's stream of one %llu or more away (frame %u)\n",
                static_cast<unsigned long long>(nearest), at);
    // How far each band's numbers stray by chance: the image's value, then the mean +- deviation over 64 blocks.
    std::printf("within chance, on the CPU in float: the image, then 64 blocks of 64 x 128 pixels, mean +- deviation\n");
    WithinChance("PixelRng", [](uint32_t x, uint32_t y, uint32_t f) { return FRG::PathTracing::PixelRng(x, y, 256u, f).state; },
                 [](uint32_t& s) { FRG::PathTracing::Rng r{s}; const float u = FRG::PathTracing::NextFloat(r); s = r.state; return u; });
    WithinChance("the old", [](uint32_t x, uint32_t y, uint32_t f) { return OldHash(x * 9781u ^ y * 6271u ^ f * 26699u ^ 0x9E3779B9u); },
                 [](uint32_t& s) { s = OldHash(s); return FRG::PathTracing::ToUnitFloat(s); });
    // Which validation layer and which device the GPU cases above ran with.
    uint32_t count = 0u;
    vkEnumerateInstanceLayerProperties(&count, nullptr);
    std::vector<VkLayerProperties> layers(count);
    vkEnumerateInstanceLayerProperties(&count, layers.data());
    for (const VkLayerProperties& l : layers)
        if (std::string(l.layerName) == "VK_LAYER_KHRONOS_validation")
            std::printf("the validation layer: %s %u.%u.%u\n", l.layerName, VK_API_VERSION_MAJOR(l.specVersion), VK_API_VERSION_MINOR(l.specVersion),
                        VK_API_VERSION_PATCH(l.specVersion));
    {
        const Gpu g;
        VkPhysicalDeviceProperties p{};
        vkGetPhysicalDeviceProperties(g.physical, &p);
        std::printf("the device: %s, Vulkan %u.%u.%u\n", p.deviceName, VK_API_VERSION_MAJOR(p.apiVersion), VK_API_VERSION_MINOR(p.apiVersion),
                    VK_API_VERSION_PATCH(p.apiVersion));
    }
    return 0;
}
