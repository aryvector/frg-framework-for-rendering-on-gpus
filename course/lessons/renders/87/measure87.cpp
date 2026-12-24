// Lesson 87's measurements, in plain Vulkan with the validation layer: what the device offers of transform feedback;
// what a capture writes for lists and strips; a buffer too small and the query that counts it; a capture resumed from
// a counter and drawn again by its byte count; the rasterizer on and off; and the rules as the layer checks them.
// Each case of section 9 runs in a child process (childprobe.hpp, beside this file), so that one the driver cannot
// survive ends only itself.
#include <vulkan/vulkan.h>
#include "childprobe.hpp"
#include <shaderc/shaderc.h>
#ifndef _WIN32
#include <execinfo.h>
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace
{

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
        const std::string key = on.empty() ? id : id + ", on " + on;
        bool before = false;
        for (size_t k = g_from; k < g_ids.size(); ++k) before = before || g_ids[k] == key;
        g_ids.push_back(key);
        if (!before)                                             // each kind once, as it first comes; Said counts them
        {
            std::printf("    the layer: %s\n", key.c_str());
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
            // the specification's words, then the layer's own (its handles differ from run to run)
            std::fprintf(stderr, "%s\n    %s\n    the layer's own words: %s\n", id.c_str(), words.c_str(),
                         text.substr(0u, at).c_str());   // at once: a case that hangs is killed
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

// A crash in a child says where it happened: the modules (the program or a DLL) of the frames from the faulting
// instruction outward, each once, as childprobe::ModuleOf names them; then the child ends with the exception's code,
// so Case still reports it.
void OnCrash(unsigned long, const void* address)
{
    void* frames[62];
#ifdef _WIN32
    const int n = CaptureStackBackTrace(0u, 62u, frames, nullptr);
#else
    const int n = backtrace(frames, 62);
#endif
    int from = 0;
    while (from < n && frames[from] != address) ++from;      // the frames before it are this handler's and the system's
    std::vector<const void*> chain;
    if (from < n) chain.assign(frames + from, frames + n);
    else chain.push_back(address);                           // the walk did not reach it: the faulting module alone
    std::string line = "    the crash was in";
    std::string last;
    for (const void* f : chain)
    {
        const std::string module = childprobe::ModuleOf(f);
        if (module.empty() || module == last) continue;
        line += (last.empty() ? " " : ", called from ") + module;
        last = module;
        if (module == "m87.exe") break;                      // this program: what called it is not of interest
    }
    std::printf("%s\n", line.c_str());
    std::fflush(stdout);
}

template <typename Body>
void Case(const char* title, Body body, unsigned seconds = 10u)
{
    std::printf("%s\n", title);
    std::fflush(stdout);
    const childprobe::Ended e = childprobe::Run([&] { childprobe::OnCrash(OnCrash); body(); }, seconds, title);
    if (e.hung || e.crashed || e.missed) std::printf("    the process %s\n", childprobe::How(e).c_str());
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

// A device with VK_EXT_transform_feedback (both features), dynamic rendering and synchronization2, under the
// validation layer with synchronization validation on; the extension's commands loaded from it.
struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};
    PFN_vkCmdBindTransformFeedbackBuffersEXT bind{};
    PFN_vkCmdBeginTransformFeedbackEXT begin{};
    PFN_vkCmdEndTransformFeedbackEXT end{};
    PFN_vkCmdBeginQueryIndexedEXT beginQuery{};
    PFN_vkCmdEndQueryIndexedEXT endQuery{};
    PFN_vkCmdDrawIndirectByteCountEXT drawByteCount{};

    Gpu()
    {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        const char* layer = "VK_LAYER_KHRONOS_validation";
        const char* exts[2] = {VK_EXT_DEBUG_UTILS_EXTENSION_NAME, "VK_EXT_validation_features"};
        VkValidationFeatureEnableEXT syncv = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
        VkValidationFeaturesEXT vf{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT};
        vf.enabledValidationFeatureCount = 1u;
        vf.pEnabledValidationFeatures = &syncv;
        // Layer 1.4.357 reports any one message at most 10 times by default (its enable_message_limit); this program
        // says what the layer reported in each case, so it turns that limit off.
        const VkBool32 off = VK_FALSE;
        const VkLayerSettingEXT noLimit{"VK_LAYER_KHRONOS_validation", "enable_message_limit",
                                        VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &off};
        const VkLayerSettingsCreateInfoEXT settings{VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT, nullptr, 1u, &noLimit};
        vf.pNext = &settings;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, &vf};
        ici.pApplicationInfo = &app;
        ici.enabledLayerCount = 1u;
        ici.ppEnabledLayerNames = &layer;
        ici.enabledExtensionCount = 2u;
        ici.ppEnabledExtensionNames = exts;
        if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) std::exit(1);
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        mi.pfnUserCallback = OnMessage;
        reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"))(
            instance, &mi, nullptr, &messenger);
        uint32_t n = 1u;
        vkEnumeratePhysicalDevices(instance, &n, &physical);
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueCount = 1u;
        qi.pQueuePriorities = &priority;
        VkPhysicalDeviceTransformFeedbackFeaturesEXT xfb{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_FEATURES_EXT};
        xfb.transformFeedback = VK_TRUE;
        xfb.geometryStreams = VK_TRUE;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, &xfb};
        v13.synchronization2 = VK_TRUE;
        v13.dynamicRendering = VK_TRUE;
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &v13};
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f2};
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        const char* ext = VK_EXT_TRANSFORM_FEEDBACK_EXTENSION_NAME;
        di.enabledExtensionCount = 1u;
        di.ppEnabledExtensionNames = &ext;
        if (vkCreateDevice(physical, &di, nullptr, &device) != VK_SUCCESS) std::exit(1);
        vkGetDeviceQueue(device, 0u, 0u, &queue);
        bind = reinterpret_cast<PFN_vkCmdBindTransformFeedbackBuffersEXT>(vkGetDeviceProcAddr(device, "vkCmdBindTransformFeedbackBuffersEXT"));
        begin = reinterpret_cast<PFN_vkCmdBeginTransformFeedbackEXT>(vkGetDeviceProcAddr(device, "vkCmdBeginTransformFeedbackEXT"));
        end = reinterpret_cast<PFN_vkCmdEndTransformFeedbackEXT>(vkGetDeviceProcAddr(device, "vkCmdEndTransformFeedbackEXT"));
        beginQuery = reinterpret_cast<PFN_vkCmdBeginQueryIndexedEXT>(vkGetDeviceProcAddr(device, "vkCmdBeginQueryIndexedEXT"));
        endQuery = reinterpret_cast<PFN_vkCmdEndQueryIndexedEXT>(vkGetDeviceProcAddr(device, "vkCmdEndQueryIndexedEXT"));
        drawByteCount = reinterpret_cast<PFN_vkCmdDrawIndirectByteCountEXT>(vkGetDeviceProcAddr(device, "vkCmdDrawIndirectByteCountEXT"));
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

uint32_t TypeFor(const Gpu& gpu, uint32_t bits, VkMemoryPropertyFlags want)
{
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(gpu.physical, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
        if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
    return 0u;
}

// A host-visible buffer of `size` bytes and `usage`, every byte 0xFF: a slot nothing wrote reads as all ones.
struct Buf
{
    const Gpu& gpu;
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    uint8_t* bytes{};
    VkDeviceSize size;

    Buf(const Gpu& g, VkDeviceSize s, VkBufferUsageFlags usage) : gpu(g), size(s)
    {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = s;
        bi.usage = usage;
        vkCreateBuffer(g.device, &bi, nullptr, &buffer);
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(g.device, buffer, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = TypeFor(g, r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        vkAllocateMemory(g.device, &ai, nullptr, &memory);
        vkBindBufferMemory(g.device, buffer, memory, 0u);
        void* p = nullptr;
        vkMapMemory(g.device, memory, 0u, VK_WHOLE_SIZE, 0u, &p);
        bytes = static_cast<uint8_t*>(p);
        std::memset(bytes, 0xFF, s);
    }
    ~Buf()
    {
        vkDestroyBuffer(gpu.device, buffer, nullptr);
        vkFreeMemory(gpu.device, memory, nullptr);
    }
    uint32_t Word(VkDeviceSize at) const
    {
        uint32_t w;
        std::memcpy(&w, bytes + at, 4u);
        return w;
    }
    Buf(const Buf&) = delete;
    Buf& operator=(const Buf&) = delete;
};

// Each vertex is captured as (its index, its instance, 0, 1), 16 bytes; it sits on a circle, so strips and fans make
// real triangles. A point list must write its points' size.
const char* kCapture = R"(#version 450
layout(xfb_buffer = 0, xfb_stride = 16) out;
layout(location = 0, xfb_buffer = 0, xfb_offset = 0) out vec4 captured;
void main()
{
    const float a = float(gl_VertexIndex) * 0.7;
    gl_Position = vec4(0.8 * cos(a), 0.8 * sin(a), 0.5, 1.0);
    gl_PointSize = 1.0;
    captured = vec4(float(gl_VertexIndex), float(gl_InstanceIndex), 0.0, 1.0);
}
)";
// The same capture, with the vertices of two triangles that cover the whole target.
const char* kQuad = R"(#version 450
layout(xfb_buffer = 0, xfb_stride = 16) out;
layout(location = 0, xfb_buffer = 0, xfb_offset = 0) out vec4 captured;
void main()
{
    const vec2 c[6] = vec2[6](vec2(-1, -1), vec2(1, -1), vec2(-1, 1), vec2(1, -1), vec2(1, 1), vec2(-1, 1));
    gl_Position = vec4(c[gl_VertexIndex], 0.5, 1.0);
    captured = vec4(float(gl_VertexIndex), float(gl_InstanceIndex), 0.0, 1.0);
}
)";
const char* kWhite = R"(#version 450
layout(location = 0) out vec4 colour;
void main() { colour = vec4(1.0); }
)";
// Reads a captured vertex as a vertex attribute and captures it again with 100 added to its index: what comes out says
// which vertices a draw read.
const char* kRelay = R"(#version 450
layout(location = 0) in vec4 value;
layout(xfb_buffer = 0, xfb_stride = 16) out;
layout(location = 0, xfb_buffer = 0, xfb_offset = 0) out vec4 captured;
void main()
{
    gl_Position = vec4(0.0, 0.0, 0.5, 1.0);
    gl_PointSize = 1.0;
    captured = value + vec4(100.0, 0.0, 0.0, 0.0);
}
)";
// No capture at all: a pipeline without the Xfb execution mode.
const char* kPlain = R"(#version 450
void main() { gl_Position = vec4(0.0, 0.0, 0.5, 1.0); }
)";

VkShaderModule Module(VkDevice d, const std::vector<uint32_t>& w)
{
    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = w.size() * 4u;
    ci.pCode = w.data();
    VkShaderModule m{};
    vkCreateShaderModule(d, &ci, nullptr, &m);
    return m;
}

const VkFormat kColour = VK_FORMAT_R8G8B8A8_UNORM;

// A graphics pipeline of `vs` (and `fs` when given), `topology`, the rasterizer discarding everything when `discard`;
// for a rendering with one R8G8B8A8 attachment when there is a fragment shader or `colour`; with `vertexInput`, one
// vec4 attribute at location 0 from binding 0, 16 bytes a vertex.
VkPipeline MakePipeline(const Gpu& g, VkPipelineLayout layout, const char* vs, const char* fs, VkPrimitiveTopology topology,
                        bool discard, bool vertexInput = false, bool colour = false)
{
    const uint32_t attachments = fs || colour ? 1u : 0u;
    const VkShaderModule v = Module(g.device, Compile(vs, shaderc_vertex_shader));
    const VkShaderModule f = fs ? Module(g.device, Compile(fs, shaderc_fragment_shader)) : VK_NULL_HANDLE;
    VkPipelineShaderStageCreateInfo stages[2] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_VERTEX_BIT, v, "main", nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_FRAGMENT_BIT, f, "main", nullptr}};
    const VkVertexInputBindingDescription binding{0u, 16u, VK_VERTEX_INPUT_RATE_VERTEX};
    const VkVertexInputAttributeDescription attribute{0u, 0u, VK_FORMAT_R32G32B32A32_SFLOAT, 0u};
    VkPipelineVertexInputStateCreateInfo vin{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    if (vertexInput)
    {
        vin.vertexBindingDescriptionCount = vin.vertexAttributeDescriptionCount = 1u;
        vin.pVertexBindingDescriptions = &binding;
        vin.pVertexAttributeDescriptions = &attribute;
    }
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = topology;
    const VkViewport vp{0.0f, 0.0f, 32.0f, 32.0f, 0.0f, 1.0f};
    const VkRect2D sc{{0, 0}, {32u, 32u}};
    VkPipelineViewportStateCreateInfo vps{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vps.viewportCount = vps.scissorCount = 1u;
    vps.pViewports = &vp;
    vps.pScissors = &sc;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.rasterizerDiscardEnable = discard ? VK_TRUE : VK_FALSE;
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState cba{};
    cba.colorWriteMask = 0xFu;
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cb.attachmentCount = attachments;
    cb.pAttachments = &cba;
    VkPipelineRenderingCreateInfo ri{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    ri.colorAttachmentCount = attachments;
    ri.pColorAttachmentFormats = &kColour;
    VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &ri};
    gp.stageCount = fs ? 2u : 1u;
    gp.pStages = stages;
    gp.pVertexInputState = &vin;
    gp.pInputAssemblyState = &ia;
    gp.pViewportState = &vps;
    gp.pRasterizationState = &rs;
    gp.pMultisampleState = &ms;
    gp.pColorBlendState = &cb;
    gp.layout = layout;
    VkPipeline p{};
    vkCreateGraphicsPipelines(g.device, VK_NULL_HANDLE, 1u, &gp, nullptr, &p);
    vkDestroyShaderModule(g.device, v, nullptr);
    if (f) vkDestroyShaderModule(g.device, f, nullptr);
    return p;
}

// A command pool, one primary command buffer at a time, and a 32 x 32 colour attachment for the cases that draw.
struct Rig
{
    const Gpu& gpu;
    VkCommandPool pool{};
    VkPipelineLayout layout{};
    VkImage image{};
    VkDeviceMemory imageMemory{};
    VkImageView view{};

    explicit Rig(const Gpu& g) : gpu(g)
    {
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        vkCreateCommandPool(g.device, &pci, nullptr, &pool);
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        vkCreatePipelineLayout(g.device, &pli, nullptr, &layout);
        VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ii.imageType = VK_IMAGE_TYPE_2D;
        ii.format = kColour;
        ii.extent = {32u, 32u, 1u};
        ii.mipLevels = ii.arrayLayers = 1u;
        ii.samples = VK_SAMPLE_COUNT_1_BIT;
        ii.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        vkCreateImage(g.device, &ii, nullptr, &image);
        VkMemoryRequirements r;
        vkGetImageMemoryRequirements(g.device, image, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = TypeFor(g, r.memoryTypeBits, 0u);
        vkAllocateMemory(g.device, &ai, nullptr, &imageMemory);
        vkBindImageMemory(g.device, image, imageMemory, 0u);
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = image;
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = kColour;
        vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        vkCreateImageView(g.device, &vi, nullptr, &view);
    }
    ~Rig()
    {
        vkDeviceWaitIdle(gpu.device);
        vkDestroyImageView(gpu.device, view, nullptr);
        vkDestroyImage(gpu.device, image, nullptr);
        vkFreeMemory(gpu.device, imageMemory, nullptr);
        vkDestroyPipelineLayout(gpu.device, layout, nullptr);
        vkDestroyCommandPool(gpu.device, pool, nullptr);
    }
    VkCommandBuffer Begin()
    {
        vkResetCommandPool(gpu.device, pool, 0u);
        VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cai.commandPool = pool;
        cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cai.commandBufferCount = 1u;
        VkCommandBuffer cb{};
        vkAllocateCommandBuffers(gpu.device, &cai, &cb);
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(cb, &bi);
        return cb;
    }
    // A rendering with no attachments (the rasterizer discards), or with the colour attachment cleared to 0.
    void BeginRendering(VkCommandBuffer cb, bool colour)
    {
        if (colour)
        {
            VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
            b.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
            b.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
            b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
            b.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            b.image = image;
            b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
            VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
            dep.imageMemoryBarrierCount = 1u;
            dep.pImageMemoryBarriers = &b;
            vkCmdPipelineBarrier2(cb, &dep);
        }
        VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        ca.imageView = view;
        ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
        ri.renderArea = {{0, 0}, {32u, 32u}};
        ri.layerCount = 1u;
        ri.colorAttachmentCount = colour ? 1u : 0u;
        ri.pColorAttachments = &ca;
        vkCmdBeginRendering(cb, &ri);
    }
    // Every transform feedback write, the counters' too, made visible to what comes next: the host, a vertex input, an
    // indirect read of a counter, or a capture resumed from one.
    static void AfterCapture(VkCommandBuffer cb)
    {
        VkMemoryBarrier2 m{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        m.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFORM_FEEDBACK_BIT_EXT;
        m.srcAccessMask = VK_ACCESS_2_TRANSFORM_FEEDBACK_WRITE_BIT_EXT | VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT;
        m.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT | VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT |
                         VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_TRANSFORM_FEEDBACK_BIT_EXT;
        m.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT | VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT |
                          VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_READ_BIT_EXT | VK_ACCESS_2_TRANSFORM_FEEDBACK_WRITE_BIT_EXT |
                          VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT;
        VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        dep.memoryBarrierCount = 1u;
        dep.pMemoryBarriers = &m;
        vkCmdPipelineBarrier2(cb, &dep);
    }
    void Submit(VkCommandBuffer cb)
    {
        vkEndCommandBuffer(cb);
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1u;
        si.pCommandBuffers = &cb;
        vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(gpu.queue);
    }
    // The pixels of the colour attachment that are not 0, read back after a rendering that drew into it.
    uint32_t LitPixels()
    {
        Buf readback(gpu, 32u * 32u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        VkCommandBuffer cb = Begin();
        VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        b.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        b.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        b.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
        b.dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
        b.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.image = image;
        b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        dep.imageMemoryBarrierCount = 1u;
        dep.pImageMemoryBarriers = &b;
        vkCmdPipelineBarrier2(cb, &dep);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        region.imageExtent = {32u, 32u, 1u};
        vkCmdCopyImageToBuffer(cb, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.buffer, 1u, &region);
        VkMemoryBarrier2 host{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        host.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
        host.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        host.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
        host.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
        VkDependencyInfo d2{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d2.memoryBarrierCount = 1u;
        d2.pMemoryBarriers = &host;
        vkCmdPipelineBarrier2(cb, &d2);
        Submit(cb);
        uint32_t lit = 0u;
        for (uint32_t t = 0; t < 32u * 32u; ++t) lit += readback.Word(4u * t) != 0u ? 1u : 0u;
        return lit;
    }
};

// What a capture buffer holds, slot by slot of 16 bytes: the captured vertex's index (and its instance when not 0),
// until a slot nothing wrote (all bytes 0xFF); then how many bytes after it are still untouched.
void Show(const Buf& b, VkDeviceSize from = 0u)
{
    std::string line = "    captured, in order:";
    VkDeviceSize at = from;
    uint32_t vertices = 0u;
    for (; at + 16u <= b.size; at += 16u)
    {
        if (b.Word(at) == 0xFFFFFFFFu) break;
        float v[2];
        std::memcpy(v, b.bytes + at, 8u);
        line += " " + std::to_string(int(v[0]));
        if (v[1] != 0.0f) line += "/" + std::to_string(int(v[1]));
        ++vertices;
    }
    std::printf("%s\n", line.c_str());
    VkDeviceSize untouched = 0u;
    for (VkDeviceSize k = at; k < b.size && b.bytes[k] == 0xFFu; ++k) ++untouched;
    std::printf("    %u vertices, %llu bytes; after them, %llu of %llu bytes untouched\n", vertices,
                (unsigned long long)(at - from), (unsigned long long)untouched, (unsigned long long)(b.size - at));
}

void Draw(VkCommandBuffer cb, uint32_t vertices, uint32_t first = 0u, uint32_t instances = 1u)
{
    vkCmdDraw(cb, vertices, instances, first, 0u);
}

// A name for a buffer, so that a hazard the layer reports says which buffer it is on.
void Name(const Gpu& gpu, VkBuffer buffer, const char* name)
{
    VkDebugUtilsObjectNameInfoEXT ni{VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT};
    ni.objectType = VK_OBJECT_TYPE_BUFFER;
    ni.objectHandle = reinterpret_cast<uint64_t>(buffer);
    ni.pObjectName = name;
    reinterpret_cast<PFN_vkSetDebugUtilsObjectNameEXT>(vkGetInstanceProcAddr(gpu.instance, "vkSetDebugUtilsObjectNameEXT"))(
        gpu.device, &ni);
}

// One capture: `vertices` of `topology` through kCapture into a 256-byte buffer, the rasterizer discarding.
void CaptureOne(Gpu& gpu, Rig& rig, VkPrimitiveTopology topology, uint32_t vertices, const char* what)
{
    std::printf("  %s\n", what);
    const size_t mark = g_ids.size();
    const VkPipeline p = MakePipeline(gpu, rig.layout, kCapture, nullptr, topology, true);
    Buf out(gpu, 256u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT);
    VkCommandBuffer cb = rig.Begin();
    rig.BeginRendering(cb, false);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
    const VkDeviceSize offset = 0u, size = 256u;
    gpu.bind(cb, 0u, 1u, &out.buffer, &offset, &size);
    gpu.begin(cb, 0u, 0u, nullptr, nullptr);
    Draw(cb, vertices);
    gpu.end(cb, 0u, 0u, nullptr, nullptr);
    vkCmdEndRendering(cb);
    Rig::AfterCapture(cb);
    rig.Submit(cb);
    Show(out);
    Said(mark);
    vkDestroyPipeline(gpu.device, p, nullptr);
}

// The values of one query of the transform feedback stream type: primitives written, primitives needed.
std::pair<uint64_t, uint64_t> ReadStreamQuery(const Gpu& gpu, VkQueryPool pool, uint32_t query = 0u)
{
    uint64_t v[2]{};
    vkGetQueryPoolResults(gpu.device, pool, query, 1u, sizeof v, v, sizeof v, VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
    return {v[0], v[1]};
}

VkQueryPool StreamPool(const Gpu& gpu, uint32_t count = 1u)
{
    VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
    qi.queryType = VK_QUERY_TYPE_TRANSFORM_FEEDBACK_STREAM_EXT;
    qi.queryCount = count;
    VkQueryPool pool{};
    vkCreateQueryPool(gpu.device, &qi, nullptr, &pool);
    return pool;
}

// A rule broken while recording, never submitted: what the layer says. `record` gets the command buffer with a
// rendering begun (when `inside`) and the capture pipeline bound.
// Each in a child process (Case), so that one the driver cannot survive ends only itself.
template <typename Record>
void Rule(Gpu& gpu, Rig& rig, VkPipeline p, const char* what, bool inside, Record record)
{
    Case((std::string("  ") + what).c_str(), [&] {
        const size_t mark = g_ids.size();
        g_from = mark;
        VkCommandBuffer cb = rig.Begin();
        if (inside) rig.BeginRendering(cb, false);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
        record(cb);
        if (inside) vkCmdEndRendering(cb);
        vkEndCommandBuffer(cb);
        Said(mark);
    });
}
} // namespace

int main()
{
    Gpu gpu;
    Rig rig(gpu);

    std::printf("1. What the course's GPU offers of VK_EXT_transform_feedback\n");
    {
        VkPhysicalDeviceTransformFeedbackFeaturesEXT f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_FEATURES_EXT};
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &f};
        vkGetPhysicalDeviceFeatures2(gpu.physical, &f2);
        VkPhysicalDeviceTransformFeedbackPropertiesEXT p{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_PROPERTIES_EXT};
        VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &p};
        vkGetPhysicalDeviceProperties2(gpu.physical, &p2);
        std::printf("    transformFeedback %u, geometryStreams %u\n", f.transformFeedback, f.geometryStreams);
        std::printf("    maxTransformFeedbackBuffers %u, maxTransformFeedbackStreams %u\n", p.maxTransformFeedbackBuffers,
                    p.maxTransformFeedbackStreams);
        std::printf("    maxTransformFeedbackBufferSize %llu\n", (unsigned long long)p.maxTransformFeedbackBufferSize);
        std::printf("    maxTransformFeedbackBufferDataStride %u\n", p.maxTransformFeedbackBufferDataStride);
        std::printf("    transformFeedbackQueries %u, transformFeedbackDraw %u\n", p.transformFeedbackQueries,
                    p.transformFeedbackDraw);
    }

    std::printf("2. One capture of each topology, the rasterizer discarding, into 256 bytes\n");
    CaptureOne(gpu, rig, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, 6u, "a triangle list of 6 vertices");
    CaptureOne(gpu, rig, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, 7u, "a triangle list of 7 vertices");
    CaptureOne(gpu, rig, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, 5u, "a triangle strip of 5 vertices");
    CaptureOne(gpu, rig, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN, 5u, "a triangle fan of 5 vertices");
    CaptureOne(gpu, rig, VK_PRIMITIVE_TOPOLOGY_LINE_STRIP, 4u, "a line strip of 4 vertices");
    CaptureOne(gpu, rig, VK_PRIMITIVE_TOPOLOGY_POINT_LIST, 3u, "a point list of 3 vertices");

    std::printf("3. Two instances of a triangle\n");
    {
        const VkPipeline p = MakePipeline(gpu, rig.layout, kCapture, nullptr, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, true);
        Buf out(gpu, 256u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT);
        const size_t mark = g_ids.size();
        VkCommandBuffer cb = rig.Begin();
        rig.BeginRendering(cb, false);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
        const VkDeviceSize offset = 0u, size = 256u;
        gpu.bind(cb, 0u, 1u, &out.buffer, &offset, &size);
        gpu.begin(cb, 0u, 0u, nullptr, nullptr);
        Draw(cb, 3u, 0u, 2u);
        gpu.end(cb, 0u, 0u, nullptr, nullptr);
        vkCmdEndRendering(cb);
        Rig::AfterCapture(cb);
        rig.Submit(cb);
        Show(out);
        Said(mark);
        vkDestroyPipeline(gpu.device, p, nullptr);
    }

    std::printf("4. Three triangles into 100 bytes, room for 6.25 vertices; a query of stream 0 and one\n   of stream 1 around the draw\n");
    {
        const VkPipeline p = MakePipeline(gpu, rig.layout, kCapture, nullptr, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, true);
        Buf out(gpu, 256u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT);
        Buf counter(gpu, 16u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_COUNTER_BUFFER_BIT_EXT);
        const VkQueryPool pool = StreamPool(gpu, 2u);
        const size_t mark = g_ids.size();
        VkCommandBuffer cb = rig.Begin();
        vkCmdResetQueryPool(cb, pool, 0u, 2u);
        rig.BeginRendering(cb, false);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
        const VkDeviceSize offset = 0u, size = 100u, counterOffset = 0u;
        gpu.bind(cb, 0u, 1u, &out.buffer, &offset, &size);
        gpu.begin(cb, 0u, 0u, nullptr, nullptr);
        gpu.beginQuery(cb, pool, 0u, 0u, 0u);
        gpu.beginQuery(cb, pool, 1u, 0u, 1u);                    // query 1, flags 0, stream 1
        Draw(cb, 9u);
        gpu.endQuery(cb, pool, 1u, 1u);
        gpu.endQuery(cb, pool, 0u, 0u);
        gpu.end(cb, 0u, 1u, &counter.buffer, &counterOffset);
        vkCmdEndRendering(cb);
        Rig::AfterCapture(cb);
        rig.Submit(cb);
        Show(out);
        const auto [written, needed] = ReadStreamQuery(gpu, pool);
        std::printf("    the query of stream 0: %llu primitives written, %llu needed\n", (unsigned long long)written,
                    (unsigned long long)needed);
        const auto [written1, needed1] = ReadStreamQuery(gpu, pool, 1u);
        std::printf("    the query of stream 1: %llu primitives written, %llu needed\n", (unsigned long long)written1,
                    (unsigned long long)needed1);
        std::printf("    the counter: %u\n", counter.Word(0u));
        Said(mark);
        vkDestroyQueryPool(gpu.device, pool, nullptr);
        vkDestroyPipeline(gpu.device, p, nullptr);
    }

    std::printf("5. Two captures, the second begun with the first's counter, then without it\n");
    for (const int way : {1, 2, 0})                             // 1 the counter, a barrier; 2 no barrier; 0 no counter
    {
        const bool resume = way != 0, barrier = way != 2;
        const VkPipeline p = MakePipeline(gpu, rig.layout, kCapture, nullptr, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, true);
        Buf out(gpu, 256u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT);
        Buf counter(gpu, 16u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_COUNTER_BUFFER_BIT_EXT);
        const size_t mark = g_ids.size();
        VkCommandBuffer cb = rig.Begin();
        const VkDeviceSize offset = 0u, size = 256u, counterOffset = 0u;
        rig.BeginRendering(cb, false);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
        gpu.bind(cb, 0u, 1u, &out.buffer, &offset, &size);
        gpu.begin(cb, 0u, 0u, nullptr, nullptr);
        Draw(cb, 6u);
        gpu.end(cb, 0u, 1u, &counter.buffer, &counterOffset);
        vkCmdEndRendering(cb);
        if (barrier) Rig::AfterCapture(cb);
        rig.BeginRendering(cb, false);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
        gpu.bind(cb, 0u, 1u, &out.buffer, &offset, &size);
        if (resume) gpu.begin(cb, 0u, 1u, &counter.buffer, &counterOffset);
        else gpu.begin(cb, 0u, 0u, nullptr, nullptr);
        Draw(cb, 3u, 6u);
        gpu.end(cb, 0u, 1u, &counter.buffer, &counterOffset);
        vkCmdEndRendering(cb);
        Rig::AfterCapture(cb);
        rig.Submit(cb);
        std::printf("  %s\n", way == 1 ? "with the counter, a barrier between: 6 vertices, then 3 more (6 to 8)"
                             : way == 2 ? "with the counter, no barrier between: the same draws"
                                        : "without the counter: the same draws");
        Show(out);
        std::printf("    the counter: %u\n", counter.Word(0u));
        Said(mark);
        vkDestroyPipeline(gpu.device, p, nullptr);
    }

    std::printf("6. Nine vertices captured, then drawn as points by the counter's byte count and\n   captured again\n");
    {
        const VkPipeline p = MakePipeline(gpu, rig.layout, kCapture, nullptr, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, true);
        const VkPipeline relay = MakePipeline(gpu, rig.layout, kRelay, nullptr, VK_PRIMITIVE_TOPOLOGY_POINT_LIST, true, true);
        struct Way { uint32_t counterOffset, stride; };
        for (const Way w : {Way{0u, 16u}, Way{16u, 16u}, Way{0u, 20u}, Way{144u, 16u}, Way{160u, 16u}})
        {
            Buf first(gpu, 256u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
            Buf second(gpu, 256u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT);
            Buf counter(gpu, 16u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_COUNTER_BUFFER_BIT_EXT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT);
            const size_t mark = g_ids.size();
            VkCommandBuffer cb = rig.Begin();
            const VkDeviceSize offset = 0u, size = 256u, counterOffset = 0u;
            rig.BeginRendering(cb, false);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
            gpu.bind(cb, 0u, 1u, &first.buffer, &offset, &size);
            gpu.begin(cb, 0u, 0u, nullptr, nullptr);
            Draw(cb, 9u);
            gpu.end(cb, 0u, 1u, &counter.buffer, &counterOffset);
            vkCmdEndRendering(cb);
            Rig::AfterCapture(cb);
            rig.BeginRendering(cb, false);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, relay);
            vkCmdBindVertexBuffers(cb, 0u, 1u, &first.buffer, &offset);
            gpu.bind(cb, 0u, 1u, &second.buffer, &offset, &size);
            gpu.begin(cb, 0u, 0u, nullptr, nullptr);
            gpu.drawByteCount(cb, 1u, 0u, counter.buffer, 0u, w.counterOffset, w.stride);
            gpu.end(cb, 0u, 0u, nullptr, nullptr);
            vkCmdEndRendering(cb);
            Rig::AfterCapture(cb);
            rig.Submit(cb);
            std::printf("  counter %u, counterOffset %u, vertexStride %u\n", counter.Word(0u), w.counterOffset, w.stride);
            Show(second);
            Said(mark);
        }
        // Every offset not 0: the capture bound from byte 16 of its buffer, its counter at byte 4 of the counter buffer,
        // 6 vertices then 3 more resumed from it; drawn again from that counter with a counterOffset of 16, the vertices
        // bound from byte 32 (16 bytes, one vertex, after the binding's start).
        {
            Buf first(gpu, 256u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
            Buf second(gpu, 256u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT);
            Buf counter(gpu, 16u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_COUNTER_BUFFER_BIT_EXT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT);
            const size_t mark = g_ids.size();
            VkCommandBuffer cb = rig.Begin();
            const VkDeviceSize at16 = 16u, at32 = 32u, zero = 0u, size = 240u, whole = 256u, counterAt = 4u;
            for (int capture = 0; capture < 2; ++capture)
            {
                rig.BeginRendering(cb, false);
                vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
                gpu.bind(cb, 0u, 1u, &first.buffer, &at16, &size);
                if (capture == 0) gpu.begin(cb, 0u, 0u, nullptr, nullptr);
                else gpu.begin(cb, 0u, 1u, &counter.buffer, &counterAt);
                if (capture == 0) Draw(cb, 6u);
                else Draw(cb, 3u, 6u);
                gpu.end(cb, 0u, 1u, &counter.buffer, &counterAt);
                vkCmdEndRendering(cb);
                Rig::AfterCapture(cb);
            }
            rig.BeginRendering(cb, false);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, relay);
            vkCmdBindVertexBuffers(cb, 0u, 1u, &first.buffer, &at32);
            gpu.bind(cb, 0u, 1u, &second.buffer, &zero, &whole);
            gpu.begin(cb, 0u, 0u, nullptr, nullptr);
            gpu.drawByteCount(cb, 1u, 0u, counter.buffer, counterAt, 16u, 16u);
            gpu.end(cb, 0u, 0u, nullptr, nullptr);
            vkCmdEndRendering(cb);
            Rig::AfterCapture(cb);
            rig.Submit(cb);
            std::printf("  every offset not 0: bound from byte 16, the counter at byte 4 of its buffer; 6\n"
                        "  vertices, then 3 more resumed from it\n");
            bool before = true;
            for (VkDeviceSize k = 0u; k < 16u; ++k) before = before && first.bytes[k] == 0xFFu;
            std::printf("    the 16 bytes before the binding: %s\n", before ? "untouched" : "written");
            Show(first, 16u);
            std::printf("    the counter at byte 4: %u; at byte 0: %s\n", counter.Word(4u),
                        counter.Word(0u) == 0xFFFFFFFFu ? "untouched" : "written");
            std::printf("  drawn again from the counter at byte 4, counterOffset 16, the vertices bound from\n"
                        "  byte 32\n");
            Show(second);
            Said(mark);
        }
        vkDestroyPipeline(gpu.device, relay, nullptr);
        vkDestroyPipeline(gpu.device, p, nullptr);
    }

    std::printf("7. The barrier between a capture and its draw by byte count: which read of the counter\n"
                "   it names, synchronization validation on\n");
    {
        const VkPipeline p = MakePipeline(gpu, rig.layout, kCapture, nullptr, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, true);
        const VkPipeline relay = MakePipeline(gpu, rig.layout, kRelay, nullptr, VK_PRIMITIVE_TOPOLOGY_POINT_LIST, true, true);
        struct Way { const char* what; bool barrier; VkAccessFlags2 counterRead; };
        for (const Way w : {Way{"TRANSFORM_FEEDBACK_COUNTER_READ_BIT_EXT at DRAW_INDIRECT_BIT", true,
                                VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_READ_BIT_EXT},
                            Way{"INDIRECT_COMMAND_READ_BIT at DRAW_INDIRECT_BIT", true, VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT},
                            Way{"no read of the counter (the vertex read only)", true, 0u},
                            Way{"no barrier at all", false, 0u}})
        {
            Buf first(gpu, 256u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
            Buf second(gpu, 256u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT);
            Buf counter(gpu, 16u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_COUNTER_BUFFER_BIT_EXT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT);
            Name(gpu, first.buffer, "the captured vertices");
            Name(gpu, counter.buffer, "the counter");
            const size_t mark = g_ids.size();
            g_from = mark;
            VkCommandBuffer cb = rig.Begin();
            const VkDeviceSize offset = 0u, size = 256u, counterOffset = 0u;
            rig.BeginRendering(cb, false);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
            gpu.bind(cb, 0u, 1u, &first.buffer, &offset, &size);
            gpu.begin(cb, 0u, 0u, nullptr, nullptr);
            Draw(cb, 9u);
            gpu.end(cb, 0u, 1u, &counter.buffer, &counterOffset);
            vkCmdEndRendering(cb);
            if (w.barrier)
            {
                VkMemoryBarrier2 m{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
                m.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFORM_FEEDBACK_BIT_EXT;
                m.srcAccessMask = VK_ACCESS_2_TRANSFORM_FEEDBACK_WRITE_BIT_EXT | VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT;
                m.dstStageMask = VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT | VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT;
                m.dstAccessMask = VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT | w.counterRead;
                VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
                dep.memoryBarrierCount = 1u;
                dep.pMemoryBarriers = &m;
                vkCmdPipelineBarrier2(cb, &dep);
            }
            rig.BeginRendering(cb, false);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, relay);
            vkCmdBindVertexBuffers(cb, 0u, 1u, &first.buffer, &offset);
            gpu.bind(cb, 0u, 1u, &second.buffer, &offset, &size);
            gpu.begin(cb, 0u, 0u, nullptr, nullptr);
            gpu.drawByteCount(cb, 1u, 0u, counter.buffer, 0u, 0u, 16u);
            gpu.end(cb, 0u, 0u, nullptr, nullptr);
            vkCmdEndRendering(cb);
            Rig::AfterCapture(cb);
            std::printf("  %s\n", w.what);
            rig.Submit(cb);
            Show(second);
            Said(mark);
        }
        vkDestroyPipeline(gpu.device, relay, nullptr);
        vkDestroyPipeline(gpu.device, p, nullptr);
    }

    std::printf("8. Two triangles covering a 32 x 32 target, captured with the rasterizer on, then\n   discarding\n");
    for (int discard = 0; discard <= 1; ++discard)
    {
        const VkPipeline p = MakePipeline(gpu, rig.layout, kQuad, discard ? nullptr : kWhite, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
                                          discard != 0, false, true);
        Buf out(gpu, 256u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT);
        std::printf("  %s\n", discard ? "rasterizerDiscardEnable VK_TRUE" : "rasterizerDiscardEnable VK_FALSE");
        std::fflush(stdout);                                     // before the recording: a report comes under it
        const size_t mark = g_ids.size();
        VkCommandBuffer cb = rig.Begin();
        rig.BeginRendering(cb, true);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
        const VkDeviceSize offset = 0u, size = 256u;
        gpu.bind(cb, 0u, 1u, &out.buffer, &offset, &size);
        gpu.begin(cb, 0u, 0u, nullptr, nullptr);
        Draw(cb, 6u);
        gpu.end(cb, 0u, 0u, nullptr, nullptr);
        vkCmdEndRendering(cb);
        Rig::AfterCapture(cb);
        rig.Submit(cb);
        Show(out);
        std::printf("    pixels drawn: %u of 1024\n", rig.LitPixels());
        Said(mark);
        vkDestroyPipeline(gpu.device, p, nullptr);
    }

    std::printf("9. Rules broken while recording, never submitted: what the layer says\n");
    {
        const VkPipeline p = MakePipeline(gpu, rig.layout, kCapture, nullptr, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, true);
        const VkPipeline plain = MakePipeline(gpu, rig.layout, kPlain, nullptr, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST, true);
        Buf out(gpu, 256u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT);
        Buf storage(gpu, 256u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        Buf counter(gpu, 16u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_COUNTER_BUFFER_BIT_EXT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT);
        const VkDeviceSize zero = 0u, two = 2u, all = 256u, past = 256u, big = 512u;
        Rule(gpu, rig, p, "a buffer made without VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT", true, [&](VkCommandBuffer cb) {
            gpu.bind(cb, 0u, 1u, &storage.buffer, &zero, &all);
        });
        Rule(gpu, rig, p, "an offset of 2", true, [&](VkCommandBuffer cb) {
            const VkDeviceSize size = 128u;
            gpu.bind(cb, 0u, 1u, &out.buffer, &two, &size);
        });
        Rule(gpu, rig, p, "an offset of 256 in a buffer of 256 bytes", true, [&](VkCommandBuffer cb) {
            gpu.bind(cb, 0u, 1u, &out.buffer, &past, nullptr);
        });
        Rule(gpu, rig, p, "a size of 512 from offset 0 in a buffer of 256 bytes", true, [&](VkCommandBuffer cb) {
            gpu.bind(cb, 0u, 1u, &out.buffer, &zero, &big);
        });
        Rule(gpu, rig, p, "a size of 200 from offset 100 in a buffer of 256 bytes", true, [&](VkCommandBuffer cb) {
            const VkDeviceSize hundred = 100u, size = 200u;
            gpu.bind(cb, 0u, 1u, &out.buffer, &hundred, &size);
        });
        Rule(gpu, rig, p, "binding 4, with maxTransformFeedbackBuffers 4", true, [&](VkCommandBuffer cb) {
            gpu.bind(cb, 4u, 1u, &out.buffer, &zero, &all);
        });
        Rule(gpu, rig, p, "a counter buffer made without TRANSFORM_FEEDBACK_COUNTER_BUFFER_BIT_EXT", true,
             [&](VkCommandBuffer cb) {
                 gpu.bind(cb, 0u, 1u, &out.buffer, &zero, &all);
                 gpu.begin(cb, 0u, 1u, &storage.buffer, &zero);
                 Draw(cb, 3u);
                 gpu.end(cb, 0u, 0u, nullptr, nullptr);
             });
        Rule(gpu, rig, p, "a counter written at offset 16 of a 16-byte counter buffer", true, [&](VkCommandBuffer cb) {
            const VkDeviceSize sixteen = 16u;
            gpu.bind(cb, 0u, 1u, &out.buffer, &zero, &all);
            gpu.begin(cb, 0u, 0u, nullptr, nullptr);
            Draw(cb, 3u);
            gpu.end(cb, 0u, 1u, &counter.buffer, &sixteen);
        });
        Rule(gpu, rig, p, "begun twice", true, [&](VkCommandBuffer cb) {
            gpu.bind(cb, 0u, 1u, &out.buffer, &zero, &all);
            gpu.begin(cb, 0u, 0u, nullptr, nullptr);
            gpu.begin(cb, 0u, 0u, nullptr, nullptr);
            gpu.end(cb, 0u, 0u, nullptr, nullptr);
        });
        Rule(gpu, rig, p, "ended without being begun", true, [&](VkCommandBuffer cb) { gpu.end(cb, 0u, 0u, nullptr, nullptr); });
        Rule(gpu, rig, p, "a buffer bound while capturing", true, [&](VkCommandBuffer cb) {
            gpu.bind(cb, 0u, 1u, &out.buffer, &zero, &all);
            gpu.begin(cb, 0u, 0u, nullptr, nullptr);
            gpu.bind(cb, 0u, 1u, &out.buffer, &zero, &all);
            gpu.end(cb, 0u, 0u, nullptr, nullptr);
        });
        Rule(gpu, rig, p, "begun outside a rendering", false, [&](VkCommandBuffer cb) {
            gpu.bind(cb, 0u, 1u, &out.buffer, &zero, &all);
            gpu.begin(cb, 0u, 0u, nullptr, nullptr);
            std::printf("    vkCmdBeginTransformFeedbackEXT returned; next, vkCmdEndTransformFeedbackEXT\n");
            std::fflush(stdout);
            gpu.end(cb, 0u, 0u, nullptr, nullptr);
        });
        Rule(gpu, rig, p, "the rendering ended while capturing", true, [&](VkCommandBuffer cb) {
            gpu.bind(cb, 0u, 1u, &out.buffer, &zero, &all);
            gpu.begin(cb, 0u, 0u, nullptr, nullptr);
            Draw(cb, 3u);
        });
        Rule(gpu, rig, p, "a capture with no buffer bound", true, [&](VkCommandBuffer cb) {
            gpu.begin(cb, 0u, 0u, nullptr, nullptr);
            Draw(cb, 3u);
            gpu.end(cb, 0u, 0u, nullptr, nullptr);
        });
        Rule(gpu, rig, plain, "a pipeline that captures nothing, drawn while capturing", true, [&](VkCommandBuffer cb) {
            gpu.bind(cb, 0u, 1u, &out.buffer, &zero, &all);
            gpu.begin(cb, 0u, 0u, nullptr, nullptr);
            Draw(cb, 3u);
            gpu.end(cb, 0u, 0u, nullptr, nullptr);
        });
        VkPhysicalDeviceTransformFeedbackPropertiesEXT limits{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_PROPERTIES_EXT};
        VkPhysicalDeviceProperties2 limits2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &limits};
        vkGetPhysicalDeviceProperties2(gpu.physical, &limits2);
        const uint32_t most = limits.maxTransformFeedbackBufferDataStride;
        Rule(gpu, rig, p, ("a draw by byte count with a vertexStride of " + std::to_string(2u * most) + " (the limit " + std::to_string(most) + ")").c_str(), true, [&](VkCommandBuffer cb) {
            gpu.drawByteCount(cb, 1u, 0u, counter.buffer, 0u, 0u, 2u * most);
        });
        Rule(gpu, rig, p, "a draw by byte count from a counter offset of 2", true, [&](VkCommandBuffer cb) {
            gpu.drawByteCount(cb, 1u, 0u, counter.buffer, 2u, 0u, 16u);
        });
        Buf plainCounter(gpu, 16u, VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_COUNTER_BUFFER_BIT_EXT);   // alive past the recording
        Rule(gpu, rig, p, "a draw by byte count from a counter made without INDIRECT_BUFFER_BIT", true, [&](VkCommandBuffer cb) {
            gpu.drawByteCount(cb, 1u, 0u, plainCounter.buffer, 0u, 0u, 16u);
        });
        vkDestroyPipeline(gpu.device, plain, nullptr);
        vkDestroyPipeline(gpu.device, p, nullptr);
    }
    return 0;
}
