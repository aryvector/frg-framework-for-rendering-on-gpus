// Lesson 70's measurements, in plain Vulkan, with the validation layer's synchronization checks on: Lesson 68's two
// dispatches in two submissions, as work on another queue would be, with a semaphore between them, a barrier, nothing,
// and the next frame's write of what this frame still reads.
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
#ifdef SHADER_ACCESSES
        // Built so by make14.sh only: the setting the course's framework adds (Lesson 37, Step 14), with which layer
        // 1.4.357 counts what a shader reads and writes through its descriptors.
        static const VkBool32 on = VK_TRUE;
        static const VkLayerSettingEXT shaderAccesses{"VK_LAYER_KHRONOS_validation", "syncval_shader_accesses_heuristic",
                                                      VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &on};
        static VkLayerSettingsCreateInfoEXT settings{VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT, nullptr, 1u,
                                                     &shaderAccesses};
        features.pNext = &settings;
#endif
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


// The app's shader.comp, both ways it is compiled: with FIRST defined, pass 0, which writes A; without, pass 1.
const char* kFirst = R"(#version 450
layout(local_size_x = 64) in;
layout(set = 0, binding = 0, rgba8) uniform writeonly image2D a;
void main()                                       // A at x: a grey of 4x + 3
{
    const int x = int(gl_LocalInvocationID.x);
    imageStore(a, ivec2(x, 0), vec4(vec3(float(4 * x + 3) / 255.0), 1.0));
}
)";
const char* kSecond = R"(#version 450
layout(local_size_x = 64) in;
layout(set = 0, binding = 0, rgba8) uniform readonly image2D a;
layout(set = 0, binding = 1, rgba8) uniform writeonly image2D b;
void main()                                       // B at x: A at x + 1, another invocation's value
{
    const int x = int(gl_LocalInvocationID.x);
    imageStore(b, ivec2(x, 0), imageLoad(a, ivec2((x + 1) % 64, 0)));
}
)";
// One shader for both passes, the pass chosen by a push constant.
const char* kBoth = R"(#version 450
layout(local_size_x = 64) in;
layout(set = 0, binding = 0, rgba8) uniform image2D a;
layout(set = 0, binding = 1, rgba8) uniform writeonly image2D b;
layout(push_constant) uniform Pass { uint pass; };
void main()
{
    const int x = int(gl_LocalInvocationID.x);
    if (pass == 0u)
        imageStore(a, ivec2(x, 0), vec4(vec3(float(4 * x + 3) / 255.0), 1.0));
    else
        imageStore(b, ivec2(x, 0), imageLoad(a, ivec2((x + 1) % 64, 0)));
}
)";
// The same two, with A declared neither readonly nor writeonly.
const char* kFirstPlain = R"(#version 450
layout(local_size_x = 64) in;
layout(set = 0, binding = 0, rgba8) uniform image2D a;
void main()
{
    const int x = int(gl_LocalInvocationID.x);
    imageStore(a, ivec2(x, 0), vec4(vec3(float(4 * x + 3) / 255.0), 1.0));
}
)";
const char* kSecondPlain = R"(#version 450
layout(local_size_x = 64) in;
layout(set = 0, binding = 0, rgba8) uniform image2D a;
layout(set = 0, binding = 1, rgba8) uniform writeonly image2D b;
void main()
{
    const int x = int(gl_LocalInvocationID.x);
    imageStore(b, ivec2(x, 0), imageLoad(a, ivec2((x + 1) % 64, 0)));
}
)";


struct Choice
{
    bool semaphore = true;                            // submit 1 signals a timeline semaphore, submit 2 waits for it
    VkPipelineStageFlags2 waitStage = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    bool barrier = false;                             // a barrier at the start of submit 2's command buffer
    bool third = false;                               // a third submission writes A again, the next frame's first pass
    bool thirdWaits = false;                          // and waits with the semaphore
    uint64_t thirdValue = 2u;                         // for this value: 2, submit 2's signal; 1, submit 1's
    bool oneBatch = false;                            // both command buffers in one submission
};

void ImageBarrier(VkCommandBuffer cb, VkImage image, VkPipelineStageFlags2 ss, VkAccessFlags2 sa, VkPipelineStageFlags2 ds,
                  VkAccessFlags2 da, VkImageLayout from, VkImageLayout to)
{
    VkImageMemoryBarrier2 m{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    m.srcStageMask = ss;
    m.srcAccessMask = sa;
    m.dstStageMask = ds;
    m.dstAccessMask = da;
    m.oldLayout = from;
    m.newLayout = to;
    m.srcQueueFamilyIndex = m.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    m.image = image;
    m.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.imageMemoryBarrierCount = 1u;
    d.pImageMemoryBarriers = &m;
    vkCmdPipelineBarrier2(cb, &d);
}

VkResult SubmitOne(const Gpu& gpu, VkCommandBuffer cb, VkSemaphore wait, uint64_t waitValue, VkPipelineStageFlags2 waitStage,
                   VkSemaphore signal, uint64_t signalValue)
{
    VkCommandBufferSubmitInfo c{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO};
    c.commandBuffer = cb;
    VkSemaphoreSubmitInfo w{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO};
    w.semaphore = wait;
    w.value = waitValue;
    w.stageMask = waitStage;
    VkSemaphoreSubmitInfo s{VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO};
    s.semaphore = signal;
    s.value = signalValue;
    s.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    VkSubmitInfo2 si{VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
    si.commandBufferInfoCount = 1u;
    si.pCommandBufferInfos = &c;
    si.waitSemaphoreInfoCount = wait ? 1u : 0u;
    si.pWaitSemaphoreInfos = &w;
    si.signalSemaphoreInfoCount = signal ? 1u : 0u;
    si.pSignalSemaphoreInfos = &s;
    return vkQueueSubmit2(gpu.queue, 1u, &si, VK_NULL_HANDLE);
}

void Run(Choice choice)
{
    Gpu gpu;
    VkImage images[2]{};
    VkDeviceMemory memory[2]{};
    VkImageView views[2]{};
    for (int k = 0; k < 2; ++k)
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
    VkDescriptorSetLayoutBinding bindings[2]{
        {0u, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
        {1u, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 2u;
    li.pBindings = bindings;
    VkDescriptorSetLayout setLayout{};
    vkCreateDescriptorSetLayout(gpu.device, &li, nullptr, &setLayout);
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.setLayoutCount = 1u;
    pli.pSetLayouts = &setLayout;
    VkPipelineLayout layout{};
    vkCreatePipelineLayout(gpu.device, &pli, nullptr, &layout);
    VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2u};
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
    VkDescriptorImageInfo ii[2]{{VK_NULL_HANDLE, views[0], VK_IMAGE_LAYOUT_GENERAL}, {VK_NULL_HANDLE, views[1], VK_IMAGE_LAYOUT_GENERAL}};
    VkWriteDescriptorSet w[2]{};
    for (uint32_t k = 0; k < 2u; ++k)
    {
        w[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        w[k].dstSet = set;
        w[k].dstBinding = k;
        w[k].descriptorCount = 1u;
        w[k].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        w[k].pImageInfo = &ii[k];
    }
    vkUpdateDescriptorSets(gpu.device, 2u, w, 0u, nullptr);
    VkShaderModule modules[2]{};
    VkPipeline pipelines[2]{};
    for (int k = 0; k < 2; ++k)
    {
        const std::vector<uint32_t> words = Compile(k == 0 ? kFirst : kSecond, shaderc_compute_shader);
        VkShaderModuleCreateInfo mci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        mci.codeSize = words.size() * 4u;
        mci.pCode = words.data();
        vkCreateShaderModule(gpu.device, &mci, nullptr, &modules[k]);
        VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, modules[k], "main", nullptr};
        cpi.layout = layout;
        vkCreateComputePipelines(gpu.device, VK_NULL_HANDLE, 1u, &cpi, nullptr, &pipelines[k]);
    }
    VkSemaphoreTypeCreateInfo type{VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO};
    type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
    VkSemaphoreCreateInfo sci{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
    sci.pNext = &type;
    VkSemaphore timeline{};
    vkCreateSemaphore(gpu.device, &sci, nullptr, &timeline);

    const VkCommandPool pool = Pool(gpu, 0u);
    VkCommandBuffer cbs[3]{Allocate(gpu, pool), Allocate(gpu, pool), Allocate(gpu, pool)};
    // Submit 1: A and B into GENERAL, then the first pass, writing A.
    Begin(cbs[0], 0u);
    for (VkImage image : images)
        ImageBarrier(cbs[0], image, VK_PIPELINE_STAGE_2_NONE, 0u, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                     VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    vkCmdBindDescriptorSets(cbs[0], VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0u, 1u, &set, 0u, nullptr);
    vkCmdBindPipeline(cbs[0], VK_PIPELINE_BIND_POINT_COMPUTE, pipelines[0]);
    vkCmdDispatch(cbs[0], 1u, 1u, 1u);
    vkEndCommandBuffer(cbs[0]);
    // Submit 2: the second pass, reading A and writing B, then B copied out.
    Begin(cbs[1], 0u);
    if (choice.barrier)
        ImageBarrier(cbs[1], images[0], VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                     VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT, VK_IMAGE_LAYOUT_GENERAL,
                     VK_IMAGE_LAYOUT_GENERAL);
    vkCmdBindDescriptorSets(cbs[1], VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0u, 1u, &set, 0u, nullptr);
    vkCmdBindPipeline(cbs[1], VK_PIPELINE_BIND_POINT_COMPUTE, pipelines[1]);
    vkCmdDispatch(cbs[1], 1u, 1u, 1u);
    ImageBarrier(cbs[1], images[1], VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                 VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT, VK_IMAGE_LAYOUT_GENERAL,
                 VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    VkBufferImageCopy copy{};
    copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    copy.imageExtent = {64u, 1u, 1u};
    vkCmdCopyImageToBuffer(cbs[1], images[1], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.buffer, 1u, &copy);
    vkEndCommandBuffer(cbs[1]);
    // Submit 3, the next frame's first pass: A written again.
    Begin(cbs[2], 0u);
    vkCmdBindDescriptorSets(cbs[2], VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0u, 1u, &set, 0u, nullptr);
    vkCmdBindPipeline(cbs[2], VK_PIPELINE_BIND_POINT_COMPUTE, pipelines[0]);
    vkCmdDispatch(cbs[2], 1u, 1u, 1u);
    vkEndCommandBuffer(cbs[2]);

    const size_t mark = g_ids.size();
    if (choice.oneBatch)
    {
        VkCommandBufferSubmitInfo c[2]{{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO}, {VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO}};
        c[0].commandBuffer = cbs[0];
        c[1].commandBuffer = cbs[1];
        VkSubmitInfo2 si{VK_STRUCTURE_TYPE_SUBMIT_INFO_2};
        si.commandBufferInfoCount = 2u;
        si.pCommandBufferInfos = c;
        vkQueueSubmit2(gpu.queue, 1u, &si, VK_NULL_HANDLE);
    }
    else
    {
        SubmitOne(gpu, cbs[0], VK_NULL_HANDLE, 0u, 0u, choice.semaphore ? timeline : VK_NULL_HANDLE, 1u);
        SubmitOne(gpu, cbs[1], choice.semaphore ? timeline : VK_NULL_HANDLE, 1u, choice.waitStage,
                  choice.semaphore ? timeline : VK_NULL_HANDLE, 2u);
    }
    if (choice.third)
        SubmitOne(gpu, cbs[2], choice.thirdWaits ? timeline : VK_NULL_HANDLE, choice.thirdValue, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                  VK_NULL_HANDLE, 0u);
    vkQueueWaitIdle(gpu.queue);
    Said(mark);
    void* p = nullptr;
    vkMapMemory(gpu.device, out.memory, 0u, VK_WHOLE_SIZE, 0u, &p);
    const auto* px = static_cast<const uint32_t*>(p);
    uint32_t wrong = 0u;
    for (uint32_t x = 0; x < 64u; ++x)
        if ((px[x] & 255u) != 4u * ((x + 1u) % 64u) + 3u) ++wrong;
    std::printf("    B at 0: %u (7 expected); columns of B that differ: %u of 64\n", px[0] & 255u, wrong);
    vkUnmapMemory(gpu.device, out.memory);
    vkDestroySemaphore(gpu.device, timeline, nullptr);
    vkDestroyCommandPool(gpu.device, pool, nullptr);
    for (int k = 0; k < 2; ++k)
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
    {
        Gpu gpu;
        uint32_t n = 0u;
        vkGetPhysicalDeviceQueueFamilyProperties(gpu.physical, &n, nullptr);
        std::vector<VkQueueFamilyProperties> families(n);
        vkGetPhysicalDeviceQueueFamilyProperties(gpu.physical, &n, families.data());
        std::printf("this GPU: %u queue family; family 0 has %u queue\n", n, families[0].queueCount);
    }
    Case("1. two submissions, a timeline semaphore between, waited for at COMPUTE_SHADER:", [] { Run({}); });
    Case("2. two submissions, nothing between:", [] {
        Choice c;
        c.semaphore = false;
        Run(c);
    });
    Case("3. the semaphore waited for at VERTEX_SHADER:", [] {
        Choice c;
        c.waitStage = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT;
        Run(c);
    });
    Case("4. no semaphore, a barrier at the start of the second command buffer:", [] {
        Choice c;
        c.semaphore = false;
        c.barrier = true;
        Run(c);
    });
    Case("5. both command buffers in one submission, nothing between:", [] {
        Choice c;
        c.oneBatch = true;
        Run(c);
    });
    Case("6. case 1, then the next frame's first pass writing A, waiting for nothing:", [] {
        Choice c;
        c.third = true;
        Run(c);
    });
    Case("7. the same, the next frame waiting for the second submission's semaphore value:", [] {
        Choice c;
        c.third = true;
        c.thirdWaits = true;
        Run(c);
    });
    // Added 8 November (REVIEW1 finding 1): ordered after this frame's write, not after its read.
    Case("8. the same, the next frame waiting for 1, the first submission's value:", [] {
        Choice c;
        c.third = true;
        c.thirdWaits = true;
        c.thirdValue = 1u;
        Run(c);
    });
    Case("9. no semaphores: case 4, then the next frame's first pass writing A:", [] {
        Choice c;
        c.semaphore = false;
        c.barrier = true;
        c.third = true;
        Run(c);
    });
    Case("10. case 5's one submission with a barrier, then the next frame's first pass, its own:", [] {
        Choice c;
        c.oneBatch = true;
        c.barrier = true;
        c.third = true;
        Run(c);
    });
    return 0;
}
