// Lesson 145's measurements, in plain Vulkan with the validation layer: renders/shaders/reservoir.comp, the engine's
// reservoir in GLSL, each pixel of a 256 x 128 image in four bands: one of four weighted candidates kept; RIS for the
// integral of x^2 from 8 candidates; one plain sample; two reservoirs of 4 combined. Each band's mean and spread, and
// every pixel against what the engine's own functions predict on the CPU; then the shader changed one way at a time.
// Each case in a child process of its own. bash make.sh COURSE > make.out 2> words.out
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
#include <PathTracing/Reservoir.hpp>

using namespace FRG::PathTracing;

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



std::string g_shaders;                                            // the folder the shader is read from
std::string g_dir;                                                // where the picture goes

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

// What a pixel of each band should be, from the engine's functions on the CPU, drawing the random numbers in the
// shader's order and computing its float expressions in float.
Reservoir Ris(Rng& rng, uint32_t m, std::vector<float>& xs)
{
    Reservoir r;
    for (uint32_t i = 0; i < m; ++i)
    {
        const float x = NextFloat(rng);
        xs.push_back(x);
        UpdateReservoir(r, uint32_t(xs.size() - 1u), x, x, NextFloat(rng));
    }
    FinalizeReservoir(r);
    return r;
}

float Estimate(const Reservoir& r, const std::vector<float>& xs)
{
    if (!(r.contributionWeight > 0.0f)) return 0.0f;
    volatile float y2 = xs[r.sample] * xs[r.sample];               // two roundings, as the shader's two multiplications
    return y2 * r.contributionWeight;
}

int Byte(float v) { return int(std::lround(double(std::min(1.0f, std::max(0.0f, v))) * 255.0)); }

float PredictedValue(uint32_t x, uint32_t y);
int Predicted(uint32_t x, uint32_t y) { return Byte(PredictedValue(x, y)); }

// What the pixel's value should be, before the 8-bit store, from the engine's functions on the CPU.
float PredictedValue(uint32_t x, uint32_t y)
{
    const uint32_t band = x / 64u;
    Rng rng = PixelRng(x, y, W, 0u);
    std::vector<float> xs;
    if (band == 0u)
    {
        Reservoir r;
        for (uint32_t k = 0; k < 4u; ++k) UpdateReservoir(r, k, float(k + 1u), 1.0f, NextFloat(rng));
        return (float(r.sample) + 0.5f) / 4.0f;
    }
    if (band == 1u) return Estimate(Ris(rng, 8u, xs), xs);
    if (band == 2u) { const float v = NextFloat(rng); return v * v; }
    const Reservoir a = Ris(rng, 4u, xs), b = Ris(rng, 4u, xs);
    Reservoir c;
    CombineReservoirs(c, a, a.targetPdf, NextFloat(rng));
    CombineReservoirs(c, b, b.targetPdf, NextFloat(rng));
    FinalizeReservoir(c);
    return Estimate(c, xs);
}

// Each band's mean and spread, each pixel taken as RunApps takes it, its red byte over 255; the pixels that differ from
// the CPU's prediction at all, and by more than one step; and band A's share of each kept candidate.
void Show(const std::vector<uint8_t>& f)
{
    const char* names[4] = {"A, 1:2:3:4:", "B, RIS of 8:", "C, plain:", "D, 4 + 4:"};
    int differ = 0, far = 0;
    std::vector<std::string> off;                                 // the pixels that differ, while they are few
    for (uint32_t band = 0; band < 4u; ++band)
    {
        double sum = 0.0, squares = 0.0;
        for (uint32_t y = 0; y < H; ++y)
            for (uint32_t x = band * 64u; x < (band + 1u) * 64u; ++x)
            {
                const double v = f[(y * W + x) * 4u] / 255.0;
                sum += v;
                squares += v * v;
                const int d = std::abs(int(f[(y * W + x) * 4u]) - Predicted(x, y));
                differ += d != 0;
                far += d > 1;
                if (d != 0 && off.size() < 3u)
                {
                    char line[160];
                    std::snprintf(line, sizeof line, "      (%u, %u): the GPU %d, the CPU %d, from %.6f x 255 = %.6f", x, y,
                                  int(f[(y * W + x) * 4u]), Predicted(x, y), double(PredictedValue(x, y)),
                                  double(std::min(1.0f, std::max(0.0f, PredictedValue(x, y)))) * 255.0);
                    off.push_back(line);
                }
            }
        const double mean = sum / 8192.0;
        std::printf("    %-13s mean %.4f, spread %.4f\n", names[band], mean, std::sqrt(std::max(0.0, squares / 8192.0 - mean * mean)));
    }
    int kept[4] = {};
    for (uint32_t y = 0; y < H; ++y)
        for (uint32_t x = 0; x < 64u; ++x) ++kept[std::min(3, int(f[(y * W + x) * 4u] / 64))];
    std::printf("    band A kept each %.1f%%, %.1f%%, %.1f%%, %.1f%%\n", kept[0] / 81.92, kept[1] / 81.92, kept[2] / 81.92, kept[3] / 81.92);
    std::printf("    pixels not as the CPU predicts: %d of 32768; by more than one step: %d\n", differ, far);
    if (differ <= 3) for (const std::string& line : off) std::printf("%s\n", line.c_str());
}

void Measured(const char* title, const std::string& shader, const char* picture = nullptr)
{
    Case(title, [&] {
        const Gpu g;
        const size_t mark = g_ids.size();
        const std::vector<uint8_t> f = Draw(g, shader);
        Show(f);
        Said(mark);
        if (picture)
        {
            std::FILE* o = std::fopen((g_dir + "/" + picture + ".rgba").c_str(), "wb");
            std::fwrite(f.data(), 1u, f.size(), o);
            std::fclose(o);
        }
    }, 300u);
}
} // namespace

int main(int argc, char** argv)
{
    g_shaders = argc > 1 ? argv[1] : "shaders";
    g_dir = argc > 2 ? argv[2] : ".";
    const std::string given = Given("reservoir.comp");
    // On the CPU: RIS of the integral of x^2 over [0, 1], target x, by the number of candidates; one plain sample; two
    // reservoirs of 4 combined. 1,000,000 estimates each, from one stream.
    std::printf("on the CPU, 1,000,000 estimates of the integral of x^2 over [0, 1], exact 1/3:\n");
    Rng rng{PcgHash(145u)};
    std::vector<float> xs;
    auto stats = [&](auto one) {
        double s = 0.0, q = 0.0;
        for (int i = 0; i < 1000000; ++i) { const double v = one(); s += v; q += v * v; }
        const double mean = s / 1e6;
        return std::pair<double, double>{mean, std::sqrt(q / 1e6 - mean * mean)};
    };
    const auto plain = stats([&] { const float v = NextFloat(rng); return double(v) * v; });
    std::printf("  one plain sample:        mean %.4f, spread %.4f\n", plain.first, plain.second);
    for (uint32_t m : {2u, 4u, 8u, 16u, 32u})
    {
        const auto r = stats([&] { xs.clear(); return double(Estimate(Ris(rng, m, xs), xs)); });
        std::printf("  RIS of %2u candidates:    mean %.4f, spread %.4f\n", m, r.first, r.second);
    }
    const auto c = stats([&] {
        xs.clear();
        const Reservoir a = Ris(rng, 4u, xs), b = Ris(rng, 4u, xs);
        Reservoir into;
        CombineReservoirs(into, a, a.targetPdf, NextFloat(rng));
        CombineReservoirs(into, b, b.targetPdf, NextFloat(rng));
        FinalizeReservoir(into);
        return double(Estimate(into, xs));
    });
    std::printf("  4 and 4, combined:       mean %.4f, spread %.4f\n", c.first, c.second);
    std::printf("on the GPU:\n");
    std::printf("reservoir.comp, 256 x 128, bands of 64 columns; exact: A 0.625, B to D 1/3\n");
    std::printf("A: one of 4 kept, weights 1:2:3:4, shown (kept + 0.5) / 4\n");
    std::printf("B: RIS of x^2, 8 candidates, target x; C: one plain sample; D: two reservoirs of 4\n");
    Measured("1. as given", given, "given");
    Measured("2. the weight added after the keep test",
             Changed(given, "  r.weightSum += weight; r.count += 1u;\n  if (u * r.weightSum < weight) {",
                     "  const bool keep = u * r.weightSum < weight; r.weightSum += weight; r.count += 1u;\n  if (keep) {"));
    Measured("3. W without M", Changed(given, "r.weightSum / (float(r.count) * r.targetPdf)", "r.weightSum / r.targetPdf"));
    Measured("4. a combine without the other's M in its weight",
             Changed(given, "targetPdfHere * other.contributionWeight * float(other.count)", "targetPdfHere * other.contributionWeight"));
    Measured("5. the combined count not summed", Changed(given, "  into.count = before + other.count;\n", ""));
    return 0;
}
