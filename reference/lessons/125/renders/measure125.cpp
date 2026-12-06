// Lesson 125's measurements, in plain Vulkan with the validation layer: a rasterised scene, a backdrop and Lesson 114's
// arrow in front of it, scaled by 2; the arrow's bottom level three geometries, its head opaque, its shaft not, and two
// panes out of the camera's view, not opaque either; the backdrop's fragment shader asks a ray query whether anything
// lies between it and a light. The program's three shaders are read from a folder, renders/shaders beside this file.
// As written, then changed one way at a time, each case in a child process of its own.
// bash make.sh > make.out 2> words.out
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
            Barrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);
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
            Barrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);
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


std::string g_shaders;                                            // the shaders' folder (renders/shaders): they are read from it

std::string Read(const char* name)
{
    std::ifstream f(g_shaders + "/" + name);
    std::stringstream t;
    t << f.rdbuf();
    if (t.str().empty()) { std::printf("could not read %s\n", name); std::exit(1); }
    return t.str();
}

std::string Changed(std::string text, const char* from, const char* to)
{
    const size_t at = text.find(from);
    if (at == std::string::npos || text.find(from, at + 1u) != std::string::npos) { std::printf("not once: %s\n", from); std::exit(1); }
    return text.replace(at, std::strlen(from), to);
}

// Column-major 4 x 4 products and the camera: a 45-degree perspective from (0, 0, 3) towards -z, Vulkan's clip space
// (y down, depth 0 to 1).
using Mat = std::array<float, 16>;
Mat Mul(const Mat& a, const Mat& b)
{
    Mat m{};
    for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 4; ++r)
            for (int k = 0; k < 4; ++k) m[c * 4 + r] += a[k * 4 + r] * b[c * 4 + k];
    return m;
}
Mat ViewProj()
{
    const float f = 1.f / std::tan(22.5f * 3.14159265358979f / 180.f), n = 0.1f, fa = 10.f;
    const Mat proj = {f, 0.f, 0.f, 0.f, 0.f, -f, 0.f, 0.f, 0.f, 0.f, fa / (n - fa), -1.f, 0.f, 0.f, n * fa / (n - fa), 0.f};
    const Mat view = {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, -3.f, 1.f};
    return Mul(proj, view);
}
const Mat kArrowModel = {2.f, 0.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.3f, 0.35f, 0.f, 1.f};   // scaled by 2, moved
const Mat kIdentity = {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f};

struct Shaders { std::string vert, arrow, backdrop; };
struct Scene
{
    bool shaftOpaque = false;                                     // the shaft's geometry built opaque
    bool pane = true;                                             // the panes, the bottom level's third geometry
    VkShaderStageFlags asStages = VK_SHADER_STAGE_FRAGMENT_BIT;   // the stages the acceleration structure is visible to
};

VkPipeline Raster(const Gpu& g, VkPipelineLayout layout, const std::string& vert, const std::string& frag)
{
    const VkShaderModule vs = Module(g.device, Compile(vert.c_str(), shaderc_vertex_shader));
    const VkShaderModule fs = Module(g.device, Compile(frag.c_str(), shaderc_fragment_shader));
    VkPipelineShaderStageCreateInfo stages[2] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr}};
    const VkVertexInputBindingDescription binding{0u, 12u, VK_VERTEX_INPUT_RATE_VERTEX};
    const VkVertexInputAttributeDescription attr{0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u};
    VkPipelineVertexInputStateCreateInfo vin{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vin.vertexBindingDescriptionCount = 1u;
    vin.pVertexBindingDescriptions = &binding;
    vin.vertexAttributeDescriptionCount = 1u;
    vin.pVertexAttributeDescriptions = &attr;
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    const VkViewport vp{0.0f, 0.0f, 128.f, 128.f, 0.0f, 1.0f};
    const VkRect2D sc{{0, 0}, {128u, 128u}};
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
    if (vkCreateGraphicsPipelines(g.device, VK_NULL_HANDLE, 1u, &gp, nullptr, &pipeline) != VK_SUCCESS) { std::printf("    no pipeline\n"); std::exit(1); }
    vkDestroyShaderModule(g.device, vs, nullptr);
    vkDestroyShaderModule(g.device, fs, nullptr);
    return pipeline;
}

// The scene drawn: the clear, the backdrop with its ray query, then the arrow; the 128 x 128 RGBA8 frame.
std::vector<uint8_t> Draw(const Gpu& g, const Shaders& sh, const Scene& sc)
{
    Builder b(g);
    // The arrow, vertices 0 to 6; the near pane, vertices 7 to 10, at z 0.5 in the arrow's space, z 1.0 in the world,
    // between the shaft and the light; the far pane, vertices 11 to 14, at z 1.25, z 2.5 in the world, beyond the light.
    const float vertices[] = {-0.25f, -0.18f, 0.f, 0.30f, 0.f, 0.f, -0.25f, 0.18f, 0.f, -0.25f, -0.06f, 0.f,
                              -0.25f, 0.06f, 0.f, -0.45f, -0.06f, 0.f, -0.45f, 0.06f, 0.f,
                              -0.17f, 0.29f, 0.5f, -0.13f, 0.29f, 0.5f, -0.17f, 0.33f, 0.5f, -0.13f, 0.33f, 0.5f,
                              -0.045f, 0.845f, 1.25f, -0.015f, 0.845f, 1.25f, -0.045f, 0.875f, 1.25f, -0.015f, 0.875f, 1.25f};
    const uint32_t indices[] = {0u, 1u, 2u, 3u, 4u, 5u, 5u, 4u, 6u};
    const uint32_t paneIndices[] = {7u, 8u, 9u, 8u, 10u, 9u, 11u, 12u, 13u, 12u, 14u, 13u};
    const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT |
                                     VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
    b.keep.push_back(std::make_unique<Buf>(g, sizeof vertices, input));
    std::memcpy(b.keep.back()->data, vertices, sizeof vertices);
    const Buf& vb = *b.keep.back();
    b.keep.push_back(std::make_unique<Buf>(g, sizeof indices, input));
    std::memcpy(b.keep.back()->data, indices, sizeof indices);
    const Buf& ib = *b.keep.back();
    // Geometry 0, the head, indices 0 to 2, opaque; geometry 1, the shaft, indices 3 to 8, not opaque: its own index
    // buffer, a copy of those six; geometry 2, the panes, indices 7 to 14, not opaque, its own index buffer.
    b.keep.push_back(std::make_unique<Buf>(g, 24u, input));
    std::memcpy(b.keep.back()->data, indices + 3, 24u);
    const Buf& shaft = *b.keep.back();
    b.keep.push_back(std::make_unique<Buf>(g, sizeof paneIndices, input));
    std::memcpy(b.keep.back()->data, paneIndices, sizeof paneIndices);
    const Buf& pane = *b.keep.back();
    const VkAccelerationStructureGeometryKHR three[3] = {Triangles(vb.at, 15u, ib.at, true), Triangles(vb.at, 15u, shaft.at, sc.shaftOpaque),
                                                         Triangles(vb.at, 15u, pane.at, false)};
    const VkAccelerationStructureGeometryKHR two[2] = {three[0], three[1]};
    const Structure blas = sc.pane ? b.BuildMany(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, three, {1u, 2u, 4u})
                                   : b.BuildMany(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, two, {1u, 2u});
    VkAccelerationStructureInstanceKHR record{};
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 4; ++c) record.transform.matrix[r][c] = kArrowModel[c * 4 + r];
    record.mask = 0xFFu;
    record.accelerationStructureReference = blas.address;
    b.keep.push_back(std::make_unique<Buf>(g, sizeof record, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR));
    std::memcpy(b.keep.back()->data, &record, sizeof record);
    const Structure tlas = b.Build(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, Instances(b.keep.back()->at), 1u, 0u);
    // The backdrop: a square 2.6 wide at z -0.6.
    const float square[] = {-1.3f, -1.3f, -0.6f, 1.3f, -1.3f, -0.6f, 1.3f, 1.3f, -0.6f, -1.3f, 1.3f, -0.6f};
    const uint32_t squareIndices[] = {0u, 1u, 2u, 0u, 2u, 3u};
    b.keep.push_back(std::make_unique<Buf>(g, sizeof square, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT));
    std::memcpy(b.keep.back()->data, square, sizeof square);
    const Buf& sv = *b.keep.back();
    b.keep.push_back(std::make_unique<Buf>(g, sizeof squareIndices, VK_BUFFER_USAGE_INDEX_BUFFER_BIT));
    std::memcpy(b.keep.back()->data, squareIndices, sizeof squareIndices);
    const Buf& si = *b.keep.back();

    // The frame: a 128 x 128 RGBA8 colour attachment, copied out to a buffer.
    VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ii.imageType = VK_IMAGE_TYPE_2D;
    ii.format = VK_FORMAT_R8G8B8A8_UNORM;
    ii.extent = {128u, 128u, 1u};
    ii.mipLevels = 1u;
    ii.arrayLayers = 1u;
    ii.samples = VK_SAMPLE_COUNT_1_BIT;
    ii.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    VkImage image{};
    vkCreateImage(g.device, &ii, nullptr, &image);
    VkMemoryRequirements mr;
    vkGetImageMemoryRequirements(g.device, image, &mr);
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(g.physical, &mp);
    uint32_t type = 0u;
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
        if (mr.memoryTypeBits & (1u << i)) { type = i; break; }
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = mr.size;
    ai.memoryTypeIndex = type;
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
    Buf out(g, 128u * 128u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT);

    // Set 0, binding 0: the top level, for the stages given; push constants, 128 bytes, for the vertex stage.
    VkDescriptorSetLayoutBinding binding{0u, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u, sc.asStages, nullptr};
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 1u;
    li.pBindings = &binding;
    VkDescriptorSetLayout setLayout{};
    vkCreateDescriptorSetLayout(g.device, &li, nullptr, &setLayout);
    VkDescriptorPoolSize poolSize{VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1u};
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpi.maxSets = 1u;
    dpi.poolSizeCount = 1u;
    dpi.pPoolSizes = &poolSize;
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
    wa.pAccelerationStructures = &tlas.handle;
    VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, &wa};
    write.dstSet = set;
    write.dstBinding = 0u;
    write.descriptorCount = 1u;
    write.descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
    vkUpdateDescriptorSets(g.device, 1u, &write, 0u, nullptr);
    const VkPushConstantRange range{VK_SHADER_STAGE_VERTEX_BIT, 0u, 128u};
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.setLayoutCount = 1u;
    pli.pSetLayouts = &setLayout;
    pli.pushConstantRangeCount = 1u;
    pli.pPushConstantRanges = &range;
    VkPipelineLayout layout{};
    vkCreatePipelineLayout(g.device, &pli, nullptr, &layout);
    const VkPipeline backdrop = Raster(g, layout, sh.vert, sh.backdrop), arrow = Raster(g, layout, sh.vert, sh.arrow);

    Submit(g, [&](VkCommandBuffer cb) {
        VkImageMemoryBarrier2 ib2{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        ib2.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
        ib2.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        ib2.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        ib2.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        ib2.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ib2.image = image;
        ib2.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d.imageMemoryBarrierCount = 1u;
        d.pImageMemoryBarriers = &ib2;
        vkCmdPipelineBarrier2(cb, &d);
        VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        ca.imageView = view;
        ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        ca.clearValue.color = {{0.39f, 0.47f, 0.67f, 1.0f}};
        VkRenderingInfo rinfo{VK_STRUCTURE_TYPE_RENDERING_INFO};
        rinfo.renderArea = {{0, 0}, {128u, 128u}};
        rinfo.layerCount = 1u;
        rinfo.colorAttachmentCount = 1u;
        rinfo.pColorAttachments = &ca;
        vkCmdBeginRendering(cb, &rinfo);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0u, 1u, &set, 0u, nullptr);
        const Mat vpm = ViewProj();
        const VkDeviceSize zero = 0u;
        // The backdrop, then the arrow in front of it.
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, backdrop);
        Mat pc[2] = {vpm, kIdentity};
        vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_VERTEX_BIT, 0u, 128u, pc);
        vkCmdBindVertexBuffers(cb, 0u, 1u, &sv.buffer, &zero);
        vkCmdBindIndexBuffer(cb, si.buffer, 0u, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cb, 6u, 1u, 0u, 0, 0u);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, arrow);
        pc[1] = kArrowModel;
        vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_VERTEX_BIT, 0u, 128u, pc);
        vkCmdBindVertexBuffers(cb, 0u, 1u, &vb.buffer, &zero);
        vkCmdBindIndexBuffer(cb, ib.buffer, 0u, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cb, 9u, 1u, 0u, 0, 0u);
        vkCmdEndRendering(cb);
        ib2.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        ib2.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        ib2.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
        ib2.dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
        ib2.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ib2.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        vkCmdPipelineBarrier2(cb, &d);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        copy.imageExtent = {128u, 128u, 1u};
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
    std::vector<uint8_t> frame(px, px + 128 * 128 * 4);
    vkDestroyPipeline(g.device, backdrop, nullptr);
    vkDestroyPipeline(g.device, arrow, nullptr);
    vkDestroyPipelineLayout(g.device, layout, nullptr);
    vkDestroyDescriptorPool(g.device, dpool, nullptr);
    vkDestroyDescriptorSetLayout(g.device, setLayout, nullptr);
    vkDestroyImageView(g.device, view, nullptr);
    vkDestroyImage(g.device, image, nullptr);
    vkFreeMemory(g.device, imageMemory, nullptr);
    return frame;
}

std::vector<uint8_t> g_right;                                     // the frame as written

void Save(const std::vector<uint8_t>& f, const char* picture)
{
    std::FILE* o = std::fopen((g_dir + "/" + picture + ".rgba").c_str(), "wb");
    std::fwrite(f.data(), 1u, f.size(), o);
    std::fclose(o);
}

// The backdrop's shadowed and lit pixels, the arrow's, the clear colour's; the pixels unlike the frame as written.
void Show(const std::vector<uint8_t>& f, const char* picture)
{
    int shadow = 0, lit = 0, arrow = 0, clear = 0, other = 0, unlike = 0;
    for (int i = 0; i < 128 * 128; ++i)
    {
        const uint8_t r = f[i * 4], gg = f[i * 4 + 1], bb = f[i * 4 + 2];
        if (r == 54 && gg == 54 && bb == 54) ++shadow;
        else if (r == 153 && gg == 153 && bb == 153) ++lit;
        else if (r == 230 && (gg == 51 || gg == 204) && bb == 51) ++arrow;
        else if (r == 99 && gg == 120 && bb == 171) ++clear;
        else ++other;
        if (!g_right.empty() && (r != g_right[i * 4] || gg != g_right[i * 4 + 1] || bb != g_right[i * 4 + 2])) ++unlike;
    }
    std::printf("    backdrop shadowed %d, lit %d; arrow %d; clear %d", shadow, lit, arrow, clear);
    if (other) std::printf("; other %d", other);
    if (!g_right.empty()) std::printf("; unlike as written %d", unlike);
    std::printf("\n");
    if (picture) Save(f, picture);
}

void Measured(const char* title, const Shaders& sh, const Scene& sc, const char* picture)
{
    Case(title, [&] {
        const Gpu g;
        const size_t mark = g_ids.size();
        Show(Draw(g, sh, sc), picture);
        Said(mark);
    });
}
} // namespace

int main(int argc, char** argv)
{
    g_shaders = argc > 1 ? argv[1] : ".";
    g_dir = argc > 2 ? argv[2] : ".";
    const Shaders written{Read("scene.vert"), Read("arrow.frag"), Read("shader.frag")};
    std::printf("the program's three shaders; the arrow's head opaque, its shaft and the panes not\n");
    {
        std::printf("1. as written\n");
        const Gpu g;
        const size_t mark = g_ids.size();
        g_right = Draw(g, written, Scene{});
        Show(g_right, "right");
        Said(mark);
    }
    // The backdrop's shader with one piece of its text replaced.
    auto changed = [&](const char* from, const char* to) {
        Shaders s = written;
        s.backdrop = Changed(written.backdrop, from, to);
        return s;
    };
    const char* loop = "  while (rayQueryProceedEXT(q)) {         // stops at every candidate the traversal cannot decide alone\n";
    const char* once = "  rayQueryProceedEXT(q);\n  {\n";
    // How many candidates the loop was handed: counted, the most of any pixel written as the backdrop's red.
    auto counted = [&](const char* title, const Scene& sc) {
        Shaders s = written;
        s.backdrop = Changed(written.backdrop, "  rayQueryEXT q;\n", "  rayQueryEXT q;\n  int met = 0;\n");
        s.backdrop = Changed(s.backdrop, "    if (rayQueryGetIntersectionTypeEXT(q, false) == gl_RayQueryCandidateIntersectionTriangleEXT) {\n",
                             "    ++met;\n    if (rayQueryGetIntersectionTypeEXT(q, false) == gl_RayQueryCandidateIntersectionTriangleEXT) {\n");
        s.backdrop = Changed(s.backdrop, "  colour = vec4(vec3(0.6) * (shadowed ? 0.35 : 1.0), 1.0);",
                             "  colour = vec4(float(met) / 255.0, 0.0, 0.0, 1.0);");
        Case(title, [&] {
            const Gpu g;
            const std::vector<uint8_t> f = Draw(g, s, sc);
            int most = 0, rays = 0, some = 0, two = 0;
            for (int i = 0; i < 128 * 128; ++i)
                if (f[i * 4 + 1] == 0 && f[i * 4 + 2] == 0)
                {
                    ++rays;
                    most = std::max(most, int(f[i * 4]));
                    some += f[i * 4] > 0;
                    two += f[i * 4] > 1;
                }
            std::printf("    backdrop pixels %d; handed a candidate %d; handed two or more %d; the most one ray was handed %d\n", rays, some,
                        two, most);
        });
    };
    counted("the candidates the loop was handed, counted", Scene{});
    Measured("2. candidates never confirmed",
             changed("      if (fract(o.x * 10.0) >= 0.5) rayQueryConfirmIntersectionEXT(q);   // a solid stripe blocks the light\n", ""), Scene{},
             "noconfirm");
    Measured("3. the ray flagged gl_RayFlagsOpaqueEXT", changed("gl_RayFlagsTerminateOnFirstHitEXT", "gl_RayFlagsOpaqueEXT"), Scene{}, "opaque");
    Measured("4. the ray's origin without its depth", changed("0xFF, worldPos, 0.001,", "0xFF, vec3(worldPos.xy, 0.0), 0.001,"), Scene{}, nullptr);
    Measured("5. rayQueryProceedEXT called once, not in a loop", changed(loop, once), Scene{}, "once");
    Measured("5b. the ray's tmax 100, past the light", changed("normalize(toLight), length(toLight));", "normalize(toLight), 100.0);"), Scene{},
             "tmax");
    Scene opaqueShaft, vertexOnly, noPane;
    opaqueShaft.shaftOpaque = true;
    vertexOnly.asStages = VK_SHADER_STAGE_VERTEX_BIT;
    noPane.pane = false;
    Measured("6. the shaft's geometry built opaque", written, opaqueShaft, nullptr);
    Measured("7. the acceleration structure visible to the vertex stage only", written, vertexOnly, nullptr);
    // Without the panes, the scene as the lesson had it before them: no ray is handed two candidates, and the loop
    // and one call draw the same frame.
    Measured("8. without the panes", written, noPane, nullptr);
    counted("the candidates the loop was handed without the panes, counted", noPane);
    Case("9. without the panes, rayQueryProceedEXT called once: the frame against case 8's", [&] {
        const Gpu g;
        const std::vector<uint8_t> a = Draw(g, written, noPane), b = Draw(g, changed(loop, once), noPane);
        int unlike = 0;
        for (int i = 0; i < 128 * 128 * 4; ++i) unlike += (i % 4 != 3) && a[i] != b[i];
        std::printf("    channel values unlike case 8's frame: %d\n", unlike);
    });
    g_rayQueryFeature = false;
    Measured("10. the rayQuery feature not enabled", written, Scene{}, nullptr);
    return 0;
}
