// Lesson 81's measurements, in plain Vulkan with the validation layer: occlusion queries around draws that are seen,
// hidden, half hidden, off screen and multisampled; pipeline statistics of draws and a dispatch; and the rules of a
// query as the layer checks them.
#include <vulkan/vulkan.h>
#include "childprobe.hpp"
#include <shaderc/shaderc.h>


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
#ifdef _MSC_VER
#define COMPILER "MSVC", _MSC_VER / 100, _MSC_VER % 100
#elif defined(__clang__)
#define COMPILER "Clang", __clang_major__, __clang_minor__
#else
#define COMPILER "GCC", __GNUC__, __GNUC_MINOR__
#endif

namespace
{
bool g_layer = true;                                             // the validation layer on; case 11 runs without it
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
    if (!g_layer) std::printf("    no layer to report anything; the program ran to its end\n");
    else if (g_ids.size() == mark) std::printf("    the layer: nothing\n");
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

// A device with dynamic rendering and synchronization2, and the two query features when stats is set.
struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};

    explicit Gpu(bool stats = true)
    {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        const char* layer = "VK_LAYER_KHRONOS_validation";
        const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pApplicationInfo = &app;
        ici.enabledLayerCount = g_layer ? 1u : 0u;
        ici.ppEnabledLayerNames = &layer;
        ici.enabledExtensionCount = g_layer ? 1u : 0u;
        ici.ppEnabledExtensionNames = &ext;
        if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) std::exit(1);
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
        mi.pfnUserCallback = OnMessage;
        if (g_layer)
            reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"))(
                instance, &mi, nullptr, &messenger);
        uint32_t n = 1u;
        vkEnumeratePhysicalDevices(instance, &n, &physical);
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueCount = 1u;
        qi.pQueuePriorities = &priority;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        v13.synchronization2 = VK_TRUE;
        v13.dynamicRendering = VK_TRUE;
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &v13};
        f2.features.pipelineStatisticsQuery = stats ? VK_TRUE : VK_FALSE;
        f2.features.occlusionQueryPrecise = stats ? VK_TRUE : VK_FALSE;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f2};
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        if (vkCreateDevice(physical, &di, nullptr, &device) != VK_SUCCESS) std::exit(1);
        vkGetDeviceQueue(device, 0u, 0u, &queue);
    }
    ~Gpu()
    {
        vkDeviceWaitIdle(device);
        vkDestroyDevice(device, nullptr);
        if (messenger)
            reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"))(
                instance, messenger, nullptr);
        vkDestroyInstance(instance, nullptr);
    }
    Gpu(const Gpu&) = delete;
    Gpu& operator=(const Gpu&) = delete;
};

using childprobe::Case;


uint32_t TypeFor(const Gpu& gpu, uint32_t bits, VkMemoryPropertyFlags want)
{
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(gpu.physical, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
        if ((bits & (1u << i)) && (mp.memoryTypes[i].propertyFlags & want) == want) return i;
    return 0u;
}

std::vector<uint32_t> CompileWith(const char* glsl, const std::vector<const char*>& defines)
{
    shaderc_compiler_t c = shaderc_compiler_initialize();
    shaderc_compile_options_t o = shaderc_compile_options_initialize();
    shaderc_compile_options_set_target_env(o, shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_3);
    for (const char* d : defines) shaderc_compile_options_add_macro_definition(o, d, std::strlen(d), "1", 1u);
    shaderc_compilation_result_t r = shaderc_compile_into_spv(c, glsl, std::strlen(glsl), shaderc_compute_shader, "d.comp", "main", o);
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

// A rectangle from push constants: x0, y0, x1, y1 in pixels of a 64 x 64 target, and its depth; two triangles.
const char* kVert = R"(#version 450
layout(push_constant) uniform Rect { vec4 box; float z; } rect;
void main()
{
    const vec2 corner[6] = vec2[6](vec2(0, 0), vec2(1, 0), vec2(0, 1), vec2(1, 0), vec2(1, 1), vec2(0, 1));
    const vec2 c = corner[gl_VertexIndex];
    const vec2 p = mix(rect.box.xy, rect.box.zw, c) / 32.0 - 1.0;
    gl_Position = vec4(p, rect.z, 1.0);
}
)";
const char* kFrag = R"(#version 450
layout(location = 0) out vec4 colour;
void main() { colour = vec4(1.0, 0.5, 0.0, 1.0); }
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

struct Target
{
    const Gpu& gpu;
    VkSampleCountFlagBits samples;
    VkImage colour{}, depth{};
    VkDeviceMemory memory[2]{};
    VkImageView colourView{}, depthView{};
    VkPipelineLayout layout{};
    VkPipeline pipeline{};
    VkCommandPool pool{};

    Target(const Gpu& g, VkSampleCountFlagBits s) : gpu(g), samples(s)
    {
        const VkFormat formats[2] = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_D32_SFLOAT};
        VkImage* images[2] = {&colour, &depth};
        VkImageView* views[2] = {&colourView, &depthView};
        for (int k = 0; k < 2; ++k)
        {
            VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
            ii.imageType = VK_IMAGE_TYPE_2D;
            ii.format = formats[k];
            ii.extent = {64u, 64u, 1u};
            ii.mipLevels = ii.arrayLayers = 1u;
            ii.samples = s;
            ii.usage = k == 0 ? VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT : VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
            vkCreateImage(g.device, &ii, nullptr, images[k]);
            VkMemoryRequirements r;
            vkGetImageMemoryRequirements(g.device, *images[k], &r);
            VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
            ai.allocationSize = r.size;
            ai.memoryTypeIndex = TypeFor(g, r.memoryTypeBits, 0u);
            vkAllocateMemory(g.device, &ai, nullptr, &memory[k]);
            vkBindImageMemory(g.device, *images[k], memory[k], 0u);
            VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
            vi.image = *images[k];
            vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
            vi.format = formats[k];
            vi.subresourceRange = {k == 0 ? VkImageAspectFlags(VK_IMAGE_ASPECT_COLOR_BIT) : VkImageAspectFlags(VK_IMAGE_ASPECT_DEPTH_BIT), 0u, 1u, 0u, 1u};
            vkCreateImageView(g.device, &vi, nullptr, views[k]);
        }
        VkPushConstantRange range{VK_SHADER_STAGE_VERTEX_BIT, 0u, 20u};
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pli.pushConstantRangeCount = 1u;
        pli.pPushConstantRanges = &range;
        vkCreatePipelineLayout(g.device, &pli, nullptr, &layout);
        const VkShaderModule vs = Module(g.device, Compile(kVert, shaderc_vertex_shader));
        const VkShaderModule fs = Module(g.device, Compile(kFrag, shaderc_fragment_shader));
        VkPipelineShaderStageCreateInfo stages[2] = {
            {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr},
            {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr}};
        VkPipelineVertexInputStateCreateInfo vin{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
        ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkViewport vp{0.0f, 0.0f, 64.0f, 64.0f, 0.0f, 1.0f};
        VkRect2D sc{{0, 0}, {64u, 64u}};
        VkPipelineViewportStateCreateInfo vps{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
        vps.viewportCount = 1u;
        vps.pViewports = &vp;
        vps.scissorCount = 1u;
        vps.pScissors = &sc;
        VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        rs.polygonMode = VK_POLYGON_MODE_FILL;
        rs.cullMode = VK_CULL_MODE_NONE;
        rs.lineWidth = 1.0f;
        VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
        ms.rasterizationSamples = s;
        VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        ds.depthTestEnable = VK_TRUE;
        ds.depthWriteEnable = VK_TRUE;
        ds.depthCompareOp = VK_COMPARE_OP_LESS;
        VkPipelineColorBlendAttachmentState cba{};
        cba.colorWriteMask = 0xFu;
        VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        cb.attachmentCount = 1u;
        cb.pAttachments = &cba;
        VkPipelineRenderingCreateInfo ri{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
        ri.colorAttachmentCount = 1u;
        ri.pColorAttachmentFormats = &formats[0];
        ri.depthAttachmentFormat = formats[1];
        VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &ri};
        gp.stageCount = 2u;
        gp.pStages = stages;
        gp.pVertexInputState = &vin;
        gp.pInputAssemblyState = &ia;
        gp.pViewportState = &vps;
        gp.pRasterizationState = &rs;
        gp.pMultisampleState = &ms;
        gp.pDepthStencilState = &ds;
        gp.pColorBlendState = &cb;
        gp.layout = layout;
        vkCreateGraphicsPipelines(g.device, VK_NULL_HANDLE, 1u, &gp, nullptr, &pipeline);
        vkDestroyShaderModule(g.device, vs, nullptr);
        vkDestroyShaderModule(g.device, fs, nullptr);
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        vkCreateCommandPool(g.device, &pci, nullptr, &pool);
    }
    ~Target()
    {
        vkDeviceWaitIdle(gpu.device);
        vkDestroyCommandPool(gpu.device, pool, nullptr);
        vkDestroyPipeline(gpu.device, pipeline, nullptr);
        vkDestroyPipelineLayout(gpu.device, layout, nullptr);
        vkDestroyImageView(gpu.device, colourView, nullptr);
        vkDestroyImageView(gpu.device, depthView, nullptr);
        vkDestroyImage(gpu.device, colour, nullptr);
        vkDestroyImage(gpu.device, depth, nullptr);
        vkFreeMemory(gpu.device, memory[0], nullptr);
        vkFreeMemory(gpu.device, memory[1], nullptr);
    }
    // Records into a command buffer: the targets' layouts, rendering begun with both cleared (depth to 1), body(cb), and
    // rendering ended; pre(cb) before the rendering begins. Submits and waits.
    template <typename Pre, typename Body>
    void Run(Pre pre, Body body)
    {
        VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cai.commandPool = pool;
        cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cai.commandBufferCount = 1u;
        VkCommandBuffer cb{};
        vkAllocateCommandBuffers(gpu.device, &cai, &cb);
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(cb, &begin);
        VkImageMemoryBarrier2 b[2]{};
        for (int k = 0; k < 2; ++k)
        {
            b[k].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
            b[k].srcStageMask = VK_PIPELINE_STAGE_2_NONE;
            b[k].dstStageMask = k == 0 ? VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT
                                       : VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
            b[k].dstAccessMask = k == 0 ? VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT
                                        : VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
            b[k].oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
            b[k].newLayout = k == 0 ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
            b[k].srcQueueFamilyIndex = b[k].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            b[k].image = k == 0 ? colour : depth;
            b[k].subresourceRange = {k == 0 ? VkImageAspectFlags(VK_IMAGE_ASPECT_COLOR_BIT) : VkImageAspectFlags(VK_IMAGE_ASPECT_DEPTH_BIT), 0u, 1u, 0u, 1u};
        }
        VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        dep.imageMemoryBarrierCount = 2u;
        dep.pImageMemoryBarriers = b;
        vkCmdPipelineBarrier2(cb, &dep);
        pre(cb);
        VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        ca.imageView = colourView;
        ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingAttachmentInfo da{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        da.imageView = depthView;
        da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        da.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        da.clearValue.depthStencil = {1.0f, 0u};
        VkRenderingInfo rinfo{VK_STRUCTURE_TYPE_RENDERING_INFO};
        rinfo.renderArea = {{0, 0}, {64u, 64u}};
        rinfo.layerCount = 1u;
        rinfo.colorAttachmentCount = 1u;
        rinfo.pColorAttachments = &ca;
        rinfo.pDepthAttachment = &da;
        vkCmdBeginRendering(cb, &rinfo);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        body(cb);
        vkCmdEndRendering(cb);
        vkEndCommandBuffer(cb);
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1u;
        si.pCommandBuffers = &cb;
        vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(gpu.queue);
    }
    void Rect(VkCommandBuffer cb, float x0, float y0, float x1, float y1, float z)
    {
        const float pc[5] = {x0, y0, x1, y1, z};
        vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(pc), pc);
        vkCmdDraw(cb, 6u, 1u, 0u, 0u);
    }
};

VkQueryPool MakePool(const Gpu& g, VkQueryType type, uint32_t count, VkQueryPipelineStatisticFlags stats = 0u)
{
    VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
    qi.queryType = type;
    qi.queryCount = count;
    qi.pipelineStatistics = stats;
    VkQueryPool p{};
    const VkResult r = vkCreateQueryPool(g.device, &qi, nullptr, &p);
    if (r != VK_SUCCESS) std::printf("    vkCreateQueryPool: %s\n", Name(r));
    return p;
}

void Features()
{
    Gpu gpu;
    VkPhysicalDeviceProperties p;
    vkGetPhysicalDeviceProperties(gpu.physical, &p);
    uint32_t n = 0u, layer = 0u;
    vkEnumerateInstanceLayerProperties(&n, nullptr);
    std::vector<VkLayerProperties> layers(n);
    vkEnumerateInstanceLayerProperties(&n, layers.data());
    for (const VkLayerProperties& l : layers)
        if (std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation") == 0) layer = l.specVersion;
    std::printf("    %s, Vulkan %u.%u.%u; validation layer %u.%u.%u; built with %s %d.%d\n", p.deviceName,
                VK_API_VERSION_MAJOR(p.apiVersion), VK_API_VERSION_MINOR(p.apiVersion), VK_API_VERSION_PATCH(p.apiVersion),
                VK_API_VERSION_MAJOR(layer), VK_API_VERSION_MINOR(layer), VK_API_VERSION_PATCH(layer), COMPILER);
    VkPhysicalDeviceFeatures f;
    vkGetPhysicalDeviceFeatures(gpu.physical, &f);
    std::printf("    occlusionQueryPrecise %u, pipelineStatisticsQuery %u\n", f.occlusionQueryPrecise,
                f.pipelineStatisticsQuery);
}

// Each query around one draw; the samples that passed, read with WAIT.
void Occlusion(VkSampleCountFlagBits samples)
{
    const size_t mark = g_ids.size();
    {
        Gpu gpu;
        Target t(gpu, samples);
        const VkQueryPool pool = MakePool(gpu, VK_QUERY_TYPE_OCCLUSION, 6u);
        struct R { const char* what; float x0, y0, x1, y1, z; VkQueryControlFlags flags; };
        const R rects[6] = {{"a 32 x 32 square, nothing in front", 0, 0, 32, 32, 0.5f, 0u},
                            {"the same square behind it", 0, 0, 32, 32, 0.7f, 0u},
                            {"a 32 x 32 square, half behind the first", 16, 0, 48, 32, 0.6f, 0u},
                            {"between the two, half seen, PRECISE", 16, 0, 48, 32, 0.55f, VK_QUERY_CONTROL_PRECISE_BIT},
                            {"a square off the target", 80, 80, 112, 112, 0.1f, 0u},
                            {"a 1 x 1 square in front", 40, 40, 41, 41, 0.1f, 0u}};
        t.Run([&](VkCommandBuffer cb) { vkCmdResetQueryPool(cb, pool, 0u, 6u); },
              [&](VkCommandBuffer cb) {
                  for (uint32_t k = 0; k < 6u; ++k)
                  {
                      vkCmdBeginQuery(cb, pool, k, rects[k].flags);
                      t.Rect(cb, rects[k].x0, rects[k].y0, rects[k].x1, rects[k].y1, rects[k].z);
                      vkCmdEndQuery(cb, pool, k);
                  }
              });
        uint64_t v[6]{};
        vkGetQueryPoolResults(gpu.device, pool, 0u, 6u, sizeof(v), v, 8u, VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
        for (uint32_t k = 0; k < 6u; ++k) std::printf("    %s: %llu\n", rects[k].what, (unsigned long long)v[k]);
        vkDestroyQueryPool(gpu.device, pool, nullptr);
    }
    Said(mark);
}

const VkQueryPipelineStatisticFlags kAll =
    VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_VERTICES_BIT | VK_QUERY_PIPELINE_STATISTIC_INPUT_ASSEMBLY_PRIMITIVES_BIT |
    VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT | VK_QUERY_PIPELINE_STATISTIC_CLIPPING_INVOCATIONS_BIT |
    VK_QUERY_PIPELINE_STATISTIC_CLIPPING_PRIMITIVES_BIT | VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT |
    VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT;
const char* kNames[7] = {"input assembly vertices", "input assembly primitives", "vertex shader invocations",
                         "clipping invocations", "clipping primitives", "fragment shader invocations",
                         "compute shader invocations"};

void Statistics()
{
    const size_t mark = g_ids.size();
    {
        Gpu gpu;
        Target t(gpu, VK_SAMPLE_COUNT_1_BIT);
        const VkQueryPool pool = MakePool(gpu, VK_QUERY_TYPE_PIPELINE_STATISTICS, 3u, kAll);
        t.Run([&](VkCommandBuffer cb) { vkCmdResetQueryPool(cb, pool, 0u, 3u); },
              [&](VkCommandBuffer cb) {
                  vkCmdBeginQuery(cb, pool, 0u, 0u);
                  t.Rect(cb, 0, 0, 32, 32, 0.5f);   // 1024 pixels, nothing in front
                  vkCmdEndQuery(cb, pool, 0u);
                  vkCmdBeginQuery(cb, pool, 1u, 0u);
                  t.Rect(cb, 0, 0, 32, 32, 0.7f);   // the same square, behind the first
                  vkCmdEndQuery(cb, pool, 1u);
                  vkCmdBeginQuery(cb, pool, 2u, 0u);
                  t.Rect(cb, 48, 48, 112, 112, 0.1f);   // 64 x 64, only its 16 x 16 corner on the target
                  vkCmdEndQuery(cb, pool, 2u);
              });
        uint64_t v[3][7]{};
        const VkResult r = vkGetQueryPoolResults(gpu.device, pool, 0u, 3u, sizeof(v), v, sizeof(v[0]),
                                                 VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
        std::printf("    %s; 7 values a query, in the order of their bits\n", Name(r));
        std::printf("    %-28s %10s %10s %10s\n", "", "in front", "behind", "corner");
        for (int s = 0; s < 7; ++s)
            std::printf("    %-28s %10llu %10llu %10llu\n", kNames[s], (unsigned long long)v[0][s], (unsigned long long)v[1][s],
                        (unsigned long long)v[2][s]);
        vkDestroyQueryPool(gpu.device, pool, nullptr);
    }
    Said(mark);
}

void ComputeStatistics()
{
    const size_t mark = g_ids.size();
    {
        Gpu gpu;
        const VkQueryPool pool = MakePool(gpu, VK_QUERY_TYPE_PIPELINE_STATISTICS, 1u,
                                          VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT |
                                              VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT);
        const char* glsl = "#version 450\nlayout(local_size_x = 64) in;\nvoid main() {}\n";
        const VkShaderModule m = Module(gpu.device, Compile(glsl, shaderc_compute_shader));
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        VkPipelineLayout layout{};
        vkCreatePipelineLayout(gpu.device, &pli, nullptr, &layout);
        VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, m, "main", nullptr};
        cpi.layout = layout;
        VkPipeline pipeline{};
        vkCreateComputePipelines(gpu.device, VK_NULL_HANDLE, 1u, &cpi, nullptr, &pipeline);
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        VkCommandPool cpool{};
        vkCreateCommandPool(gpu.device, &pci, nullptr, &cpool);
        VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cai.commandPool = cpool;
        cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cai.commandBufferCount = 1u;
        VkCommandBuffer cb{};
        vkAllocateCommandBuffers(gpu.device, &cai, &cb);
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(cb, &begin);
        vkCmdResetQueryPool(cb, pool, 0u, 1u);
        vkCmdBeginQuery(cb, pool, 0u, 0u);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        vkCmdDispatch(cb, 8u, 1u, 1u);
        vkCmdEndQuery(cb, pool, 0u);
        vkEndCommandBuffer(cb);
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1u;
        si.pCommandBuffers = &cb;
        vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(gpu.queue);
        uint64_t v[2]{};
        vkGetQueryPoolResults(gpu.device, pool, 0u, 1u, sizeof(v), v, sizeof(v), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
        std::printf("    8 groups of 64, two statistics asked for: vertex shader invocations %llu, compute %llu\n",
                    (unsigned long long)v[0], (unsigned long long)v[1]);
        vkDestroyCommandPool(gpu.device, cpool, nullptr);
        vkDestroyPipeline(gpu.device, pipeline, nullptr);
        vkDestroyPipelineLayout(gpu.device, layout, nullptr);
        vkDestroyShaderModule(gpu.device, m, nullptr);
        vkDestroyQueryPool(gpu.device, pool, nullptr);
    }
    Said(mark);
}

// Query rules: which = 0, a statistics pool without the feature; 1, a query begun twice; 2, PRECISE without the
// feature; 3, a query begun outside the rendering and ended inside it; 4, ended without being begun.
void Rules(int which)
{
    const size_t mark = g_ids.size();
    {
        Gpu gpu(which != 0 && which != 2);
        if (which == 0)
        {
            const VkQueryPool pool = MakePool(gpu, VK_QUERY_TYPE_PIPELINE_STATISTICS, 1u, kAll);
            vkDestroyQueryPool(gpu.device, pool, nullptr);
        }
        else
        {
            Target t(gpu, VK_SAMPLE_COUNT_1_BIT);
            const VkQueryPool pool = MakePool(gpu, VK_QUERY_TYPE_OCCLUSION, 2u);
            t.Run([&](VkCommandBuffer cb) {
                      vkCmdResetQueryPool(cb, pool, 0u, 2u);
                      if (which == 3) vkCmdBeginQuery(cb, pool, 0u, 0u);
                  },
                  [&](VkCommandBuffer cb) {
                      if (which == 1)
                      {
                          vkCmdBeginQuery(cb, pool, 0u, 0u);
                          vkCmdBeginQuery(cb, pool, 1u, 0u);
                          t.Rect(cb, 0, 0, 8, 8, 0.5f);
                          vkCmdEndQuery(cb, pool, 1u);
                          vkCmdEndQuery(cb, pool, 0u);
                      }
                      if (which == 2)
                      {
                          vkCmdBeginQuery(cb, pool, 0u, VK_QUERY_CONTROL_PRECISE_BIT);
                          t.Rect(cb, 0, 0, 8, 8, 0.5f);
                          vkCmdEndQuery(cb, pool, 0u);
                      }
                      if (which == 3)
                      {
                          t.Rect(cb, 0, 0, 8, 8, 0.5f);
                          vkCmdEndQuery(cb, pool, 0u);
                      }
                      if (which == 4)
                      {
                          t.Rect(cb, 0, 0, 8, 8, 0.5f);
                          vkCmdEndQuery(cb, pool, 0u);
                      }
                  });
            vkDestroyQueryPool(gpu.device, pool, nullptr);
        }
    }
    Said(mark);
}
} // namespace

int main()
{
    Case("1. the device:", [] { Features(); });
    std::printf("a 64 x 64 target, depth cleared to 1, tested LESS; each draw in its own query:\n");
    Case("2. one sample a pixel:", [] { Occlusion(VK_SAMPLE_COUNT_1_BIT); }, 60u);
    Case("3. four samples a pixel:", [] { Occlusion(VK_SAMPLE_COUNT_4_BIT); }, 60u);
    std::printf("pipeline statistics, each draw two triangles from six vertices:\n");
    Case("4. three draws:", [] { Statistics(); }, 60u);
    Case("5. a dispatch:", [] { ComputeStatistics(); }, 60u);
    std::printf("queries that break a rule:\n");
    Case("6. a statistics pool without the pipelineStatisticsQuery feature:", [] { Rules(0); }, 60u);
    Case("7. a query begun while another of the pool is active:", [] { Rules(1); }, 60u);
    Case("8. PRECISE without the occlusionQueryPrecise feature:", [] { Rules(2); }, 60u);
    Case("9. begun outside the rendering, ended inside it:", [] { Rules(3); }, 60u);
    Case("10. ended without being begun:", [] { Rules(4); }, 60u);
    Case("11. ended without being begun, the validation layer off:", [] { g_layer = false; Rules(4); }, 60u);
    return 0;
}
