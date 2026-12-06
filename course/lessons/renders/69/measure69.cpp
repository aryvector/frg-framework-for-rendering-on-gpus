// Lesson 69's measurements, in plain Vulkan, with the validation layer's synchronization checks on: a barrier split
// into an event's set and wait, with other work between them; and each likely mistake with events.
#include <vulkan/vulkan.h>
#include <shaderc/shaderc.h>

#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace
{
std::vector<std::string> g_ids;                                  // the layer's errors in this process, in order
std::vector<std::pair<std::string, std::string>> g_words;        // each VUID once, with the specification's words

VKAPI_ATTR VkBool32 VKAPI_CALL OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
    {
        const std::string id = data->pMessageIdName ? data->pMessageIdName : "?";
        bool before = false;
        for (const auto& seen : g_ids) before = before || seen == id;
        g_ids.push_back(id);
        if (!before)                                             // each kind once, as it first comes; Said counts them
        {
            std::printf("    the layer: %s\n", id.c_str());
            std::fflush(stdout);
        }
        const std::string text = data->pMessage ? data->pMessage : "";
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
    for (size_t i = mark; i < g_ids.size(); ++i)                  // a kind reported more than once: how often
    {
        size_t count = 0u;
        bool first = true;
        for (size_t k = mark; k < g_ids.size(); ++k)
            if (g_ids[k] == g_ids[i]) { ++count; first = first && k >= i; }
        if (first && count > 1u) std::printf("    of them, %s: %zu\n", g_ids[i].c_str(), count);
    }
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

struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};
    VkResult created{VK_SUCCESS};

    explicit Gpu(uint32_t queueCount = 1u, bool validation = true)
    {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        const char* layer = "VK_LAYER_KHRONOS_validation";
        const char* exts[2]{VK_KHR_SURFACE_EXTENSION_NAME, VK_EXT_DEBUG_UTILS_EXTENSION_NAME};   // the surface: swapchain needs it
        // The layer's synchronization validation too: it is off unless asked for, and it is what checks hazards.
        const VkValidationFeatureEnableEXT sync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
        VkValidationFeaturesEXT features{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT};
        features.enabledValidationFeatureCount = 1u;
        features.pEnabledValidationFeatures = &sync;
        // Two settings of layer 1.4.357: the one the course's framework adds (Lesson 37, Step 14), with which it counts
        // what a shader reads and writes through its descriptors (without it, it reports no hazard on a dispatch's
        // storage images); and no cap on how often one message is reported, so that every error is counted.
        static const VkBool32 on = VK_TRUE, off = VK_FALSE;
        static const VkLayerSettingEXT layerSettings[2]{
            {"VK_LAYER_KHRONOS_validation", "syncval_shader_accesses_heuristic", VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &on},
            {"VK_LAYER_KHRONOS_validation", "enable_message_limit", VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &off}};
        static VkLayerSettingsCreateInfoEXT settings{VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT, nullptr, 2u, layerSettings};
        features.pNext = &settings;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pNext = validation ? &features : nullptr;
        ici.pApplicationInfo = &app;
        ici.enabledLayerCount = validation ? 1u : 0u;
        ici.ppEnabledLayerNames = &layer;
        ici.enabledExtensionCount = validation ? 2u : 1u;
        ici.ppEnabledExtensionNames = exts;
        if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) std::exit(1);
        if (validation)
        {
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        mi.pfnUserCallback = OnMessage;
        reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"))(
            instance, &mi, nullptr, &messenger);
        }
        uint32_t n = 1u;
        vkEnumeratePhysicalDevices(instance, &n, &physical);
        const float priorities[2]{1.0f, 1.0f};
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueFamilyIndex = 0u;
        qi.queueCount = queueCount;
        qi.pQueuePriorities = priorities;
        VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        v12.timelineSemaphore = VK_TRUE;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        v13.synchronization2 = VK_TRUE;
        v13.dynamicRendering = VK_TRUE;
        v12.pNext = &v13;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        di.pNext = &v12;
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        const char* swapchain = VK_KHR_SWAPCHAIN_EXTENSION_NAME;    // for the layout PRESENT_SRC_KHR
        di.enabledExtensionCount = 1u;
        di.ppEnabledExtensionNames = &swapchain;
        created = vkCreateDevice(physical, &di, nullptr, &device);
        if (created == VK_SUCCESS) vkGetDeviceQueue(device, 0u, 0u, &queue);
    }
    ~Gpu()
    {
        if (device) vkDestroyDevice(device, nullptr);
        if (messenger)
            reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"))(
                instance, messenger, nullptr);
        vkDestroyInstance(instance, nullptr);
    }
    Gpu(const Gpu&) = delete;
    Gpu& operator=(const Gpu&) = delete;
};

VkCommandPool Pool(const Gpu& gpu, VkCommandPoolCreateFlags flags)
{
    VkCommandPoolCreateInfo ci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    ci.flags = flags;
    ci.queueFamilyIndex = 0u;
    VkCommandPool pool{};
    vkCreateCommandPool(gpu.device, &ci, nullptr, &pool);
    return pool;
}

VkCommandBuffer Allocate(const Gpu& gpu, VkCommandPool pool)
{
    VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    ai.commandPool = pool;
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1u;
    VkCommandBuffer cb{};
    vkAllocateCommandBuffers(gpu.device, &ai, &cb);
    return cb;
}

VkResult Begin(VkCommandBuffer cb, VkCommandBufferUsageFlags usage)
{
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = usage;
    return vkBeginCommandBuffer(cb, &bi);
}

// A buffer that fills the target with value, begun with usage and ended.
// One submission: cb (may be null), an optional wait and signal (value 0 for a binary semaphore), and a fence.
VkResult Submit(const Gpu& gpu, VkCommandBuffer cb, VkSemaphore wait = VK_NULL_HANDLE, uint64_t waitValue = 0u,
                VkSemaphore signal = VK_NULL_HANDLE, uint64_t signalValue = 0u, VkFence fence = VK_NULL_HANDLE)
{
    VkCommandBufferSubmitInfo c{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO};
    c.commandBuffer = cb;
    VkSemaphoreSubmitInfo w{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO};
    w.semaphore = wait;
    w.value = waitValue;
    w.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    VkSemaphoreSubmitInfo s{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO};
    s.semaphore = signal;
    s.value = signalValue;
    s.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    VkSubmitInfo2 si{VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
    si.commandBufferInfoCount = cb ? 1u : 0u;
    si.pCommandBufferInfos = &c;
    si.waitSemaphoreInfoCount = wait ? 1u : 0u;
    si.pWaitSemaphoreInfos = &w;
    si.signalSemaphoreInfoCount = signal ? 1u : 0u;
    si.pSignalSemaphoreInfos = &s;
    return vkQueueSubmit2(gpu.queue, 1u, &si, fence);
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


uint32_t TypeFor(const Gpu& gpu, uint32_t bits, VkMemoryPropertyFlags want)
{
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(gpu.physical, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
        if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
    return 0u;
}

// A 16 x 16 image with memory of its own, and a view.
struct Image
{
    const Gpu& gpu;
    VkImage image{};
    VkDeviceMemory memory{};
    VkImageView view{};
    VkImageAspectFlags aspect{};
    Image(const Gpu& g, VkFormat format, VkImageUsageFlags usage, VkImageAspectFlags a) : gpu(g), aspect(a)
    {
        VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ci.imageType = VK_IMAGE_TYPE_2D;
        ci.format = format;
        ci.extent = {16u, 16u, 1u};
        ci.mipLevels = 1u;
        ci.arrayLayers = 1u;
        ci.samples = VK_SAMPLE_COUNT_1_BIT;
        ci.usage = usage;
        vkCreateImage(g.device, &ci, nullptr, &image);
        VkMemoryRequirements r;
        vkGetImageMemoryRequirements(g.device, image, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = TypeFor(g, r.memoryTypeBits, 0u);
        vkAllocateMemory(g.device, &ai, nullptr, &memory);
        vkBindImageMemory(g.device, image, memory, 0u);
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = image;
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = format;
        vi.subresourceRange = {a, 0u, 1u, 0u, 1u};
        vkCreateImageView(g.device, &vi, nullptr, &view);
    }
    ~Image()
    {
        vkDestroyImageView(gpu.device, view, nullptr);
        vkDestroyImage(gpu.device, image, nullptr);
        vkFreeMemory(gpu.device, memory, nullptr);
    }
};

// A host-visible buffer of 2048 bytes for copies in and out.
struct Buffer
{
    const Gpu& gpu;
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    explicit Buffer(const Gpu& g) : gpu(g)
    {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = 2048u;
        bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        vkCreateBuffer(g.device, &bi, nullptr, &buffer);
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(g.device, buffer, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = TypeFor(g, r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT);
        vkAllocateMemory(g.device, &ai, nullptr, &memory);
        vkBindBufferMemory(g.device, buffer, memory, 0u);
    }
    ~Buffer()
    {
        vkDestroyBuffer(gpu.device, buffer, nullptr);
        vkFreeMemory(gpu.device, memory, nullptr);
    }
};

std::vector<uint32_t> Compile(const char* glsl, shaderc_shader_kind kind)
{
    shaderc_compiler_t c = shaderc_compiler_initialize();
    shaderc_compile_options_t o = shaderc_compile_options_initialize();
    shaderc_compile_options_set_target_env(o, shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_3);
    shaderc_compilation_result_t r = shaderc_compile_into_spv(c, glsl, std::strlen(glsl), kind, "m.glsl", "main", o);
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



VkFence MakeFence(const Gpu& gpu, bool signalled)
{
    VkFenceCreateInfo ci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    ci.flags = signalled ? VK_FENCE_CREATE_SIGNALED_BIT : 0u;
    VkFence f{};
    vkCreateFence(gpu.device, &ci, nullptr, &f);
    return f;
}

// Three passes: W writes A (at x, 4x + 3), X writes B (independent of A), R writes C from A at x + 1.
const char* kWrite = R"(#version 450
layout(local_size_x = 64) in;
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D a;
void main() { const int x = int(gl_LocalInvocationID.x); imageStore(a, ivec2(x, 0), vec4(vec3(float(4 * x + 3) / 255.0), 1.0)); }
)";
const char* kOther = R"(#version 450
layout(local_size_x = 64) in;
layout(set = 0, binding = 1, rgba8) uniform writeonly image2D b;
void main() { const int x = int(gl_LocalInvocationID.x); imageStore(b, ivec2(x, 0), vec4(1.0)); }
)";
const char* kRead = R"(#version 450
layout(local_size_x = 64) in;
layout(set = 0, binding = 0, rgba8) uniform readonly image2D a;
layout(set = 0, binding = 2, rgba8) uniform writeonly image2D c;
void main() { const int x = int(gl_LocalInvocationID.x); imageStore(c, ivec2(x, 0), imageLoad(a, ivec2((x + 1) % 64, 0))); }
)";
// The middle pass, writing A instead of B.
const char* kOtherOnA = R"(#version 450
layout(local_size_x = 64) in;
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D a;
void main() { const int x = int(gl_LocalInvocationID.x); imageStore(a, ivec2(x, 0), vec4(0.0, 0.0, 0.0, 1.0)); }
)";

struct Choice
{
    bool event = true;                                // set after W, waited before R; otherwise nothing between them
    bool set = true;                                  // the set recorded at all
    bool sameInfo = true;                             // the wait's dependency info the same as the set's
    bool middleOnA = false;                           // the middle pass writes A
    bool hostSet = false;                             // the event set by the host, after the submit, not by the GPU
    bool resetAfter = false;                          // a reset of the event at the end of the command buffer
    bool twice = false;                               // the command buffer submitted a second time, the event not reset
    bool secondSet = false;                           // a second set after X, its info the other one (FRAGMENT_SHADER)
    bool resetNone = false;                           // the reset at the end at no stage, not at R's
};

VkImageMemoryBarrier2 OnA(VkImage a, VkPipelineStageFlags2 dstStage)
{
    VkImageMemoryBarrier2 m{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    m.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    m.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
    m.dstStageMask = dstStage;
    m.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
    m.oldLayout = m.newLayout = VK_IMAGE_LAYOUT_GENERAL;
    m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    m.image = a;
    m.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    return m;
}

void Run(Choice choice)
{
    Gpu gpu;
    VkImage images[3]{};
    VkDeviceMemory memory[3]{};
    VkImageView views[3]{};
    for (int k = 0; k < 3; ++k)
    {
        VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ci.imageType = VK_IMAGE_TYPE_2D;
        ci.format = VK_FORMAT_R8G8B8A8_UNORM;
        ci.extent = {64u, 1u, 1u};
        ci.mipLevels = 1u;
        ci.arrayLayers = 1u;
        ci.samples = VK_SAMPLE_COUNT_1_BIT;
        ci.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        vkCreateImage(gpu.device, &ci, nullptr, &images[k]);
        VkMemoryRequirements r;
        vkGetImageMemoryRequirements(gpu.device, images[k], &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = TypeFor(gpu, r.memoryTypeBits, 0u);
        vkAllocateMemory(gpu.device, &ai, nullptr, &memory[k]);
        vkBindImageMemory(gpu.device, images[k], memory[k], 0u);
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = images[k];
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = VK_FORMAT_R8G8B8A8_UNORM;
        vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        vkCreateImageView(gpu.device, &vi, nullptr, &views[k]);
    }
    Buffer out(gpu);
    VkDescriptorSetLayoutBinding bindings[3]{};
    for (uint32_t k = 0; k < 3u; ++k) bindings[k] = {k, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 3u;
    li.pBindings = bindings;
    VkDescriptorSetLayout setLayout{};
    vkCreateDescriptorSetLayout(gpu.device, &li, nullptr, &setLayout);
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.setLayoutCount = 1u;
    pli.pSetLayouts = &setLayout;
    VkPipelineLayout layout{};
    vkCreatePipelineLayout(gpu.device, &pli, nullptr, &layout);
    VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 3u};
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
    VkDescriptorImageInfo ii[3]{};
    VkWriteDescriptorSet w[3]{};
    for (uint32_t k = 0; k < 3u; ++k)
    {
        ii[k] = {VK_NULL_HANDLE, views[k], VK_IMAGE_LAYOUT_GENERAL};
        w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        w[k].dstSet = set;
        w[k].dstBinding = k;
        w[k].descriptorCount = 1u;
        w[k].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        w[k].pImageInfo = &ii[k];
    }
    vkUpdateDescriptorSets(gpu.device, 3u, w, 0u, nullptr);
    const char* sources[3]{kWrite, choice.middleOnA ? kOtherOnA : kOther, kRead};
    VkShaderModule modules[3]{};
    VkPipeline pipelines[3]{};
    for (int k = 0; k < 3; ++k)
    {
        const std::vector<uint32_t> words = Compile(sources[k], shaderc_compute_shader);
        VkShaderModuleCreateInfo mci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        mci.codeSize = words.size() * 4u;
        mci.pCode = words.data();
        vkCreateShaderModule(gpu.device, &mci, nullptr, &modules[k]);
        VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, modules[k], "main", nullptr};
        cpi.layout = layout;
        vkCreateComputePipelines(gpu.device, VK_NULL_HANDLE, 1u, &cpi, nullptr, &pipelines[k]);
    }
    VkEventCreateInfo eci{VK_STRUCTURE_TYPE_EVENT_CREATE_INFO};
    eci.flags = choice.hostSet ? 0u : VK_EVENT_CREATE_DEVICE_ONLY_BIT;
    VkEvent event{};
    vkCreateEvent(gpu.device, &eci, nullptr, &event);

    const VkCommandPool pool = Pool(gpu, 0u);
    const VkCommandBuffer cb = Allocate(gpu, pool);
    Begin(cb, 0u);
    for (VkImage image : images)
    {
        VkImageMemoryBarrier2 m = OnA(image, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
        m.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
        m.srcAccessMask = 0u;
        m.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        m.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d.imageMemoryBarrierCount = 1u;
        d.pImageMemoryBarriers = &m;
        vkCmdPipelineBarrier2(cb, &d);
    }
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0u, 1u, &set, 0u, nullptr);
    const size_t mark = g_ids.size();
    const VkImageMemoryBarrier2 setBarrier = OnA(images[0], VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
    const VkImageMemoryBarrier2 waitBarrier = OnA(images[0], choice.sameInfo ? VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT
                                                                             : VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);
    VkDependencyInfo setInfo{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    setInfo.imageMemoryBarrierCount = 1u;
    setInfo.pImageMemoryBarriers = &setBarrier;
    VkDependencyInfo waitInfo = setInfo;
    waitInfo.pImageMemoryBarriers = &waitBarrier;
    const VkImageMemoryBarrier2 otherBarrier = OnA(images[0], VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);
    VkDependencyInfo otherInfo = setInfo;             // the second set's: not the first set's
    otherInfo.pImageMemoryBarriers = &otherBarrier;
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipelines[0]);
    vkCmdDispatch(cb, 1u, 1u, 1u);                    // W
    if (choice.event && choice.set && !choice.hostSet)
        vkCmdSetEvent2(cb, event, &setInfo);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipelines[1]);
    vkCmdDispatch(cb, 1u, 1u, 1u);                    // X, between the set and the wait
    if (choice.secondSet)
        vkCmdSetEvent2(cb, event, &otherInfo);        // the event is already set, by the set after W
    if (choice.event)
        vkCmdWaitEvents2(cb, 1u, &event, &waitInfo);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipelines[2]);
    vkCmdDispatch(cb, 1u, 1u, 1u);                    // R
    if (choice.resetAfter)
        vkCmdResetEvent2(cb, event, choice.resetNone ? VK_PIPELINE_STAGE_2_NONE : VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
    for (int k : {0, 2})
    {
        VkImageMemoryBarrier2 m = OnA(images[k], VK_PIPELINE_STAGE_2_COPY_BIT);
        m.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        m.dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
        m.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d.imageMemoryBarrierCount = 1u;
        d.pImageMemoryBarriers = &m;
        vkCmdPipelineBarrier2(cb, &d);
        VkBufferImageCopy copy{};
        copy.bufferOffset = k == 0 ? 0u : 256u;
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        copy.imageExtent = {64u, 1u, 1u};
        vkCmdCopyImageToBuffer(cb, images[k], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.buffer, 1u, &copy);
    }
    vkEndCommandBuffer(cb);
    const VkFence fence = MakeFence(gpu, false);
    const VkResult submitted = Submit(gpu, cb, VK_NULL_HANDLE, 0u, VK_NULL_HANDLE, 0u, fence);
    if (choice.hostSet)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        const VkResult early = vkGetFenceStatus(gpu.device, fence);
        std::printf("    100 ms after the submit, before the host sets the event: the fence is %s\n",
                    early == VK_SUCCESS ? "signalled" : "not signalled");
        vkSetEvent(gpu.device, event);
    }
    const VkResult waited = vkWaitForFences(gpu.device, 1u, &fence, VK_TRUE, 2'000'000'000ull);
    std::printf("    submit: %s; the fence, waited for 2 s: %s\n", Name(submitted), Name(waited));
    if (choice.twice && waited == VK_SUCCESS)
    {
        vkResetFences(gpu.device, 1u, &fence);
        Submit(gpu, cb, VK_NULL_HANDLE, 0u, VK_NULL_HANDLE, 0u, fence);
        std::printf("    the second submit's fence, waited for 2 s: %s\n", Name(vkWaitForFences(gpu.device, 1u, &fence, VK_TRUE, 2'000'000'000ull)));
    }
    Said(mark);
    if (waited == VK_SUCCESS)
    {
        void* p = nullptr;
        vkMapMemory(gpu.device, out.memory, 0u, VK_WHOLE_SIZE, 0u, &p);
        const auto* px = static_cast<const uint32_t*>(p);
        uint32_t wrong = 0u;
        for (uint32_t x = 0; x < 64u; ++x)
            if ((px[64u + x] & 255u) != 4u * ((x + 1u) % 64u) + 3u) ++wrong;
        std::printf("    C at 0: %u (7 expected); columns of C that differ: %u of 64\n", px[64] & 255u, wrong);
        vkUnmapMemory(gpu.device, out.memory);
    }
    else
    {
        std::fflush(stdout);
        _exit(0);                                     // the GPU may still be waiting: nothing can be destroyed
    }
    vkDestroyFence(gpu.device, fence, nullptr);
    vkDestroyEvent(gpu.device, event, nullptr);
    vkDestroyCommandPool(gpu.device, pool, nullptr);
    for (int k = 0; k < 3; ++k)
    {
        vkDestroyPipeline(gpu.device, pipelines[k], nullptr);
        vkDestroyShaderModule(gpu.device, modules[k], nullptr);
        vkDestroyImageView(gpu.device, views[k], nullptr);
        vkDestroyImage(gpu.device, images[k], nullptr);
        vkFreeMemory(gpu.device, memory[k], nullptr);
    }
    vkDestroyDescriptorPool(gpu.device, dpool, nullptr);
    vkDestroyPipelineLayout(gpu.device, layout, nullptr);
    vkDestroyDescriptorSetLayout(gpu.device, setLayout, nullptr);
}
} // namespace

int main()
{
    uint32_t layerCount = 0u;                         // which validation layer this run had: its own number
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
    std::vector<VkLayerProperties> layers(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, layers.data());
    for (const VkLayerProperties& p : layers)
        if (std::string(p.layerName) == "VK_LAYER_KHRONOS_validation")
            std::printf("the validation layer: %s, specification %u.%u.%u\n", p.layerName, VK_API_VERSION_MAJOR(p.specVersion),
                        VK_API_VERSION_MINOR(p.specVersion), VK_API_VERSION_PATCH(p.specVersion));
    Case("1. W, set the event; X; wait for it, R: the barrier on A split around X:", [] { Run({}); });
    Case("2. no event and no barrier: nothing orders W and R (X still runs between them):", [] {
        Choice c;
        c.event = false;
        Run(c);
    });
    Case("3. the wait's dependency info not the set's (FRAGMENT_SHADER):", [] {
        Choice c;
        c.sameInfo = false;
        Run(c);
    });
    Case("4. X writes A, between the set and the wait:", [] {
        Choice c;
        c.middleOnA = true;
        Run(c);
    });
    Case("5. the wait recorded, the set not:", [] {
        Choice c;
        c.set = false;
        Run(c);
    }, 20u);
    Case("6. the event set by the host, after the submit:", [] {
        Choice c;
        c.hostSet = true;
        Run(c);
    }, 20u);
    Case("7. submitted twice, the event not reset:", [] {
        Choice c;
        c.twice = true;
        Run(c);
    }, 20u);
    Case("8. submitted twice, the event reset at the end:", [] {
        Choice c;
        c.twice = true;
        c.resetAfter = true;
        Run(c);
    }, 20u);
    Case("9. set after W, set again after X with another info (FRAGMENT_SHADER), the wait with the second set's info:", [] {
        Choice c;
        c.secondSet = true;
        c.sameInfo = false;
        Run(c);
    }, 20u);
    Case("10. the same two sets, the wait with the first set's info:", [] {
        Choice c;
        c.secondSet = true;
        Run(c);
    }, 20u);
    Case("11. the reset at the end at no stage (VK_PIPELINE_STAGE_2_NONE), not at R's:", [] {
        Choice c;
        c.resetAfter = true;
        c.resetNone = true;
        Run(c);
    }, 20u);
    return 0;
}
