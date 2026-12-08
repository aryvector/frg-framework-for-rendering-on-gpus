// Lesson 67's measurements, in plain Vulkan, with the validation layer's synchronization checks on: a render pass of
// two subpasses, the second reading the first's colour as an input attachment, with its dependencies as Lesson 67
// derives them, without them, and with each likely mistake; and what each draws. Cases 12 to 18 measure a NONE
// store, the dependency as derived with both draws, and a pipeline that also chains
// VkPipelineRenderingCreateInfo. Each case runs in a child process (childprobe.hpp, beside this file).
#include <vulkan/vulkan.h>
#include "childprobe.hpp"
#include <shaderc/shaderc.h>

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
        if (at == std::string::npos)                             // no specification words: the layer's own message, each one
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

// The layer's errors are printed as they come (OnMessage), each kind once; this says so when there were none since the
// mark, and when there were more errors than kinds, how many of each kind, in the order the kinds were printed.
void Said(size_t mark)
{
    if (g_ids.size() == mark) std::printf("    the layer: nothing\n");
    if (g_ids.size() - mark <= 1u) return;
    std::vector<std::pair<std::string, size_t>> kinds;
    for (size_t k = mark; k < g_ids.size(); ++k)
    {
        auto it = std::find_if(kinds.begin(), kinds.end(), [&](const auto& x) { return x.first == g_ids[k]; });
        if (it == kinds.end()) kinds.emplace_back(g_ids[k], 1u);
        else ++it->second;
    }
    std::string each;
    for (size_t k = 0; k < kinds.size(); ++k)
        each += (k == 0u ? "" : (k + 1u == kinds.size() ? " and " : ", ")) + std::to_string(kinds[k].second);
    if (kinds.size() == 1u)
        std::printf("    the layer's errors in all: %zu, all of the kind above\n", g_ids.size() - mark);
    else
        std::printf("    the layer's errors in all: %zu: %s of the %zu kinds above, in order\n", g_ids.size() - mark,
                    each.c_str(), kinds.size());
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
        // what a shader reads and writes, the input attachment's subpassLoad among them; and no cap on how often one
        // message is reported, so that every error is counted.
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

using childprobe::Case;   // the case in a child process: a crash or a hang is one line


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

const char* kVertex = R"(#version 450
void main()                                       // one triangle over the whole 16 x 16 target
{
    const vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
}
)";
const char* kFirst = R"(#version 450
layout(location = 0) out vec4 colour;
void main() { colour = vec4(0.2, 0.4, 0.6, 1.0); }  // subpass 0: A becomes (51, 102, 153)
)";
const char* kSecond = R"(#version 450
layout(input_attachment_index = 0, set = 0, binding = 0) uniform subpassInput a;
layout(location = 0) out vec4 colour;
void main()                                       // subpass 1: B is A with red and blue swapped
{
    const vec4 v = subpassLoad(a);
    colour = vec4(v.b, v.g, v.r, 1.0);
}
)";

VkShaderModule Module(const Gpu& gpu, const std::vector<uint32_t>& words)
{
    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = words.size() * 4u;
    ci.pCode = words.data();
    VkShaderModule m{};
    vkCreateShaderModule(gpu.device, &ci, nullptr, &m);
    return m;
}

// What a case changes about the render pass and its recording.
struct Choice
{
    bool between = true;                          // the dependency from subpass 0 to subpass 1
    bool byRegion = true;
    VkPipelineStageFlags2 betweenDst = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
    bool external = true;                         // the dependency from subpass 1 to what comes after the render pass
    bool firstPipelineInSecond = false;           // bind the pipeline made for subpass 0 in subpass 1
    bool endAfterFirst = false;                   // end the render pass after subpass 0
    bool draws = true;                            // a draw in each subpass; without, the render pass only clears
    bool storeInDst = false;                      // the dependency 0 to 1 also waits at COLOR_ATTACHMENT_OUTPUT, writes
    VkAttachmentStoreOp storeA = VK_ATTACHMENT_STORE_OP_STORE;
    bool drawSecond = true;                       // with draws: subpass 1's draw too
    bool renderingToo = false;                    // each pipeline also chains a VkPipelineRenderingCreateInfo
};

VkSubpassDependency2 Dependency(uint32_t src, uint32_t dst, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
                                VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess, bool byRegion,
                                VkMemoryBarrier2& barrier)
{
    barrier = VkMemoryBarrier2{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    barrier.srcStageMask = srcStage;
    barrier.srcAccessMask = srcAccess;
    barrier.dstStageMask = dstStage;
    barrier.dstAccessMask = dstAccess;
    VkSubpassDependency2 d{VK_STRUCTURE_TYPE_SUBPASS_DEPENDENCY_2};
    d.pNext = &barrier;                           // the synchronization2 masks, which replace the 32-bit ones
    d.srcSubpass = src;
    d.dstSubpass = dst;
    d.dependencyFlags = byRegion ? VK_DEPENDENCY_BY_REGION_BIT : 0u;
    return d;
}

void Run(Choice choice)
{
    Gpu gpu;
    constexpr VkImageUsageFlags use = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT |
                                      VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    Image a(gpu, VK_FORMAT_R8G8B8A8_UNORM, use, VK_IMAGE_ASPECT_COLOR_BIT);
    Image b(gpu, VK_FORMAT_R8G8B8A8_UNORM, use, VK_IMAGE_ASPECT_COLOR_BIT);
    Buffer out(gpu);

    VkAttachmentDescription2 att[2]{};
    for (auto& x : att)
    {
        x.sType = VK_STRUCTURE_TYPE_ATTACHMENT_DESCRIPTION_2;
        x.format = VK_FORMAT_R8G8B8A8_UNORM;
        x.samples = VK_SAMPLE_COUNT_1_BIT;
        x.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        x.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        x.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        x.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        x.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        x.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;   // ready for the copy out
    }
    att[0].storeOp = choice.storeA;
    VkAttachmentReference2 aColour{VK_STRUCTURE_TYPE_ATTACHMENT_REFERENCE_2};
    aColour.attachment = 0u;
    aColour.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    aColour.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    VkAttachmentReference2 aInput = aColour;
    aInput.layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    VkAttachmentReference2 bColour = aColour;
    bColour.attachment = 1u;
    VkSubpassDescription2 sub[2]{};
    for (auto& s : sub)
    {
        s.sType = VK_STRUCTURE_TYPE_SUBPASS_DESCRIPTION_2;
        s.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        s.colorAttachmentCount = 1u;
    }
    sub[0].pColorAttachments = &aColour;
    sub[1].pColorAttachments = &bColour;
    sub[1].inputAttachmentCount = 1u;
    sub[1].pInputAttachments = &aInput;
    VkMemoryBarrier2 masks[2]{};
    std::vector<VkSubpassDependency2> deps;
    if (choice.between)
        deps.push_back(Dependency(0u, 1u, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                                  choice.betweenDst | (choice.storeInDst ? VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT : 0u),
                                  VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT | (choice.storeInDst ? VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT : 0u),
                                  choice.byRegion, masks[0]));
    if (choice.external)
        deps.push_back(Dependency(1u, VK_SUBPASS_EXTERNAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                                  VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT,
                                  VK_ACCESS_2_TRANSFER_READ_BIT, false, masks[1]));
    VkRenderPassCreateInfo2 rpi{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO_2};
    rpi.attachmentCount = 2u;
    rpi.pAttachments = att;
    rpi.subpassCount = 2u;
    rpi.pSubpasses = sub;
    rpi.dependencyCount = static_cast<uint32_t>(deps.size());
    rpi.pDependencies = deps.data();
    VkRenderPass pass{};
    vkCreateRenderPass2(gpu.device, &rpi, nullptr, &pass);

    const VkImageView views[2]{a.view, b.view};
    VkFramebufferCreateInfo fi{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
    fi.renderPass = pass;
    fi.attachmentCount = 2u;
    fi.pAttachments = views;
    fi.width = 16u;
    fi.height = 16u;
    fi.layers = 1u;
    VkFramebuffer framebuffer{};
    vkCreateFramebuffer(gpu.device, &fi, nullptr, &framebuffer);

    VkDescriptorSetLayoutBinding binding{0u, VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1u, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 1u;
    li.pBindings = &binding;
    VkDescriptorSetLayout setLayout{};
    vkCreateDescriptorSetLayout(gpu.device, &li, nullptr, &setLayout);
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    VkPipelineLayout emptyLayout{}, inputLayout{};
    vkCreatePipelineLayout(gpu.device, &pli, nullptr, &emptyLayout);
    pli.setLayoutCount = 1u;
    pli.pSetLayouts = &setLayout;
    vkCreatePipelineLayout(gpu.device, &pli, nullptr, &inputLayout);
    VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1u};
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
    VkDescriptorImageInfo ii{VK_NULL_HANDLE, a.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    w.dstSet = set;
    w.descriptorCount = 1u;
    w.descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
    w.pImageInfo = &ii;
    vkUpdateDescriptorSets(gpu.device, 1u, &w, 0u, nullptr);

    const VkShaderModule vs = Module(gpu, Compile(kVertex, shaderc_vertex_shader));
    const VkShaderModule fs[2]{Module(gpu, Compile(kFirst, shaderc_fragment_shader)),
                               Module(gpu, Compile(kSecond, shaderc_fragment_shader))};
    VkPipeline pipelines[2]{};
    for (uint32_t k = 0; k < 2u; ++k)
    {
        VkPipelineShaderStageCreateInfo st[2]{};
        st[0] = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr};
        st[1] = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_FRAGMENT_BIT, fs[k], "main", nullptr};
        VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
        ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        const VkViewport viewport{0.0f, 0.0f, 16.0f, 16.0f, 0.0f, 1.0f};
        const VkRect2D scissor{{0, 0}, {16u, 16u}};
        VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
        vp.viewportCount = 1u;
        vp.pViewports = &viewport;
        vp.scissorCount = 1u;
        vp.pScissors = &scissor;
        VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        rs.lineWidth = 1.0f;
        VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
        ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineColorBlendAttachmentState blend{};
        blend.colorWriteMask = 0xFu;
        VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        cb.attachmentCount = 1u;
        cb.pAttachments = &blend;
        VkGraphicsPipelineCreateInfo gi{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
        gi.stageCount = 2u;
        gi.pStages = st;
        gi.pVertexInputState = &vi;
        gi.pInputAssemblyState = &ia;
        gi.pViewportState = &vp;
        gi.pRasterizationState = &rs;
        gi.pMultisampleState = &ms;
        gi.pColorBlendState = &cb;
        gi.layout = k == 0u ? emptyLayout : inputLayout;
        gi.renderPass = pass;                     // a pipeline is made for one render pass ...
        gi.subpass = k;                           // ... and one subpass of it
        const VkFormat fmt = VK_FORMAT_R8G8B8A8_UNORM;
        VkPipelineRenderingCreateInfo pr{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
        pr.colorAttachmentCount = 1u;
        pr.pColorAttachmentFormats = &fmt;
        if (choice.renderingToo) gi.pNext = &pr;  // dynamic rendering's formats, beside a render pass
        vkCreateGraphicsPipelines(gpu.device, VK_NULL_HANDLE, 1u, &gi, nullptr, &pipelines[k]);
    }

    const VkCommandPool pool = Pool(gpu, 0u);
    const VkCommandBuffer cmd = Allocate(gpu, pool);
    Begin(cmd, 0u);
    const size_t mark = g_ids.size();
    VkClearValue clears[2]{};
    clears[0].color.float32[3] = 1.0f;
    clears[1].color.float32[3] = 1.0f;
    VkRenderPassBeginInfo bi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    bi.renderPass = pass;
    bi.framebuffer = framebuffer;
    bi.renderArea = {{0, 0}, {16u, 16u}};
    bi.clearValueCount = 2u;
    bi.pClearValues = clears;
    VkSubpassBeginInfo sbi{VK_STRUCTURE_TYPE_SUBPASS_BEGIN_INFO};
    sbi.contents = VK_SUBPASS_CONTENTS_INLINE;
    VkSubpassEndInfo sei{VK_STRUCTURE_TYPE_SUBPASS_END_INFO};
    vkCmdBeginRenderPass2(cmd, &bi, &sbi);
    if (choice.draws)
    {
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelines[0]);
        vkCmdDraw(cmd, 3u, 1u, 0u, 0u);
    }
    if (!choice.endAfterFirst)
    {
        vkCmdNextSubpass2(cmd, &sbi, &sei);
        if (choice.draws && choice.drawSecond)
        {
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelines[choice.firstPipelineInSecond ? 0 : 1]);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, inputLayout, 0u, 1u, &set, 0u, nullptr);
            vkCmdDraw(cmd, 3u, 1u, 0u, 0u);
        }
    }
    vkCmdEndRenderPass2(cmd, &sei);
    VkBufferImageCopy copy{};
    copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    copy.imageExtent = {1u, 1u, 1u};
    copy.imageOffset = {8, 8, 0};
    vkCmdCopyImageToBuffer(cmd, a.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.buffer, 1u, &copy);
    copy.bufferOffset = 4u;
    vkCmdCopyImageToBuffer(cmd, b.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.buffer, 1u, &copy);
    vkEndCommandBuffer(cmd);
    Submit(gpu, cmd);
    vkQueueWaitIdle(gpu.queue);
    Said(mark);
    void* p = nullptr;
    vkMapMemory(gpu.device, out.memory, 0u, VK_WHOLE_SIZE, 0u, &p);
    const auto* px = static_cast<const uint32_t*>(p);
    for (int k = 0; k < 2; ++k)
        std::printf("    %s pixel (8, 8): rgb(%u, %u, %u)\n", k ? "B's" : "A's", px[k] & 255u, (px[k] >> 8) & 255u,
                    (px[k] >> 16) & 255u);
    vkUnmapMemory(gpu.device, out.memory);

    vkDestroyCommandPool(gpu.device, pool, nullptr);
    for (VkPipeline pl : pipelines) vkDestroyPipeline(gpu.device, pl, nullptr);
    vkDestroyShaderModule(gpu.device, vs, nullptr);
    for (VkShaderModule m : fs) vkDestroyShaderModule(gpu.device, m, nullptr);
    vkDestroyDescriptorPool(gpu.device, dpool, nullptr);
    vkDestroyPipelineLayout(gpu.device, emptyLayout, nullptr);
    vkDestroyPipelineLayout(gpu.device, inputLayout, nullptr);
    vkDestroyDescriptorSetLayout(gpu.device, setLayout, nullptr);
    vkDestroyFramebuffer(gpu.device, framebuffer, nullptr);
    vkDestroyRenderPass(gpu.device, pass, nullptr);
}
} // namespace

int main()
{
    {   // the layer this run loads (the parent prints it; each child runs this with its output off)
        uint32_t n = 0;
        vkEnumerateInstanceLayerProperties(&n, nullptr);
        std::vector<VkLayerProperties> ls(n);
        vkEnumerateInstanceLayerProperties(&n, ls.data());
        for (auto& l : ls)
            if (std::string(l.layerName) == "VK_LAYER_KHRONOS_validation")
                std::printf("the validation layer: %s %u.%u.%u\n", l.layerName, VK_API_VERSION_MAJOR(l.specVersion),
                            VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
    }
    Case("1. both dependencies, 0 to 1 by region, and 1 to the copy after the render pass:", [] { Run({}); });
    Case("2. no dependency from subpass 0 to subpass 1:", [] {
        Choice c;
        c.between = false;
        Run(c);
    });
    Case("3. the dependency 0 to 1 without BY_REGION:", [] {
        Choice c;
        c.byRegion = false;
        Run(c);
    });
    Case("4. the dependency 0 to 1 waiting at COLOR_ATTACHMENT_OUTPUT, not FRAGMENT_SHADER:", [] {
        Choice c;
        c.betweenDst = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        Run(c);
    });
    Case("5. no dependency from subpass 1 to the copy after the render pass:", [] {
        Choice c;
        c.external = false;
        Run(c);
    });
    Case("6. subpass 0's pipeline bound in subpass 1:", [] {
        Choice c;
        c.firstPipelineInSecond = true;
        Run(c);
    });
    Case("7. the render pass ended after subpass 0:", [] {
        Choice c;
        c.endAfterFirst = true;
        Run(c);
    });
    Case("8. both dependencies, and no draw in either subpass: A is stored after its input use:", [] {
        Choice c;
        c.draws = false;
        Run(c);
    });
    Case("9. as 8, the dependency 0 to 1 also waiting for A's store, COLOR_ATTACHMENT_OUTPUT:", [] {
        Choice c;
        c.draws = false;
        c.storeInDst = true;
        Run(c);
    });
    Case("10. as 8, A's store DONT_CARE, its contents not kept:", [] {
        Choice c;
        c.draws = false;
        c.storeA = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        Run(c);
    });
    Case("11. as 9, A's store DONT_CARE:", [] {
        Choice c;
        c.draws = false;
        c.storeInDst = true;
        c.storeA = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        Run(c);
    });
    Case("12. a draw in subpass 0 only, A's store STORE, 0 to 1 waiting for the read alone:", [] {
        Choice c;
        c.drawSecond = false;
        Run(c);
    });
    Case("13. as 12, A's store NONE:", [] {
        Choice c;
        c.drawSecond = false;
        c.storeA = VK_ATTACHMENT_STORE_OP_NONE;
        Run(c);
    });
    Case("14. as 13, 0 to 1 also waiting for A's store:", [] {
        Choice c;
        c.drawSecond = false;
        c.storeA = VK_ATTACHMENT_STORE_OP_NONE;
        c.storeInDst = true;
        Run(c);
    });
    Case("15. no draws, A's store NONE, 0 to 1 waiting for the read alone:", [] {
        Choice c;
        c.draws = false;
        c.storeA = VK_ATTACHMENT_STORE_OP_NONE;
        Run(c);
    });
    Case("16. both draws, A's store NONE, 0 to 1 waiting for the read alone:", [] {
        Choice c;
        c.storeA = VK_ATTACHMENT_STORE_OP_NONE;
        Run(c);
    });
    Case("17. both draws, 0 to 1 also waiting for A's store (as Step 8 derives it):", [] {
        Choice c;
        c.storeInDst = true;
        Run(c);
    });
    Case("18. both pipelines with a VkPipelineRenderingCreateInfo chained too:", [] {
        Choice c;
        c.renderingToo = true;
        Run(c);
    });
    return 0;
}
