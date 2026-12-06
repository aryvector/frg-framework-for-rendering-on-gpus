// Lesson 84's measurements, in plain Vulkan with the validation layer: draws, a dispatch, a clear and a copy inside
// conditional rendering with a predicate of 0 and of 1, inverted and not; a predicate written by an occlusion query on
// the GPU; and the rules of a predicate as the layer checks them.
#include <vulkan/vulkan.h>
#include <shaderc/shaderc.h>

#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace
{
bool g_layer = true;                                             // the validation layer on
const bool g_stop = std::getenv("STOP") != nullptr;              // STOP=1: the callback returns VK_TRUE, as the tests' does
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
        if (std::getenv("FULL")) std::fprintf(stderr, "FULL: %s\n", text.c_str());   // FULL=1: every message whole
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
    return g_stop ? VK_TRUE : VK_FALSE;                          // VK_TRUE: the layer stops the call it reported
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
        case VK_ERROR_VALIDATION_FAILED_EXT: return "VK_ERROR_VALIDATION_FAILED_EXT";
        default: return "another VkResult";
    }
}

// A device with dynamic rendering and synchronization2, VK_EXT_conditional_rendering and, unless feature is false, its
// conditionalRendering feature; multiDrawIndirect and drawIndirectFirstInstance when asked, and the layer's
// synchronization validation when sync is set.
struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};

    explicit Gpu(bool multi = true, bool firstInstance = true, bool sync = false, bool feature = true)
    {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        const char* layer = "VK_LAYER_KHRONOS_validation";
        const char* exts[2] = {VK_EXT_DEBUG_UTILS_EXTENSION_NAME, "VK_EXT_validation_features"};
        VkValidationFeatureEnableEXT syncv = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
        VkValidationFeaturesEXT vf{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT};
        vf.enabledValidationFeatureCount = 1u;
        vf.pEnabledValidationFeatures = &syncv;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pNext = sync ? &vf : nullptr;
        ici.pApplicationInfo = &app;
        ici.enabledLayerCount = 1u;
        ici.ppEnabledLayerNames = &layer;
        ici.enabledExtensionCount = sync ? 2u : 1u;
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
        VkPhysicalDeviceConditionalRenderingFeaturesEXT cr{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONDITIONAL_RENDERING_FEATURES_EXT};
        cr.conditionalRendering = feature ? VK_TRUE : VK_FALSE;
        VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &cr};
        v12.drawIndirectCount = VK_TRUE;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, &v12};
        v13.synchronization2 = VK_TRUE;
        v13.dynamicRendering = VK_TRUE;
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &v13};
        f2.features.multiDrawIndirect = multi ? VK_TRUE : VK_FALSE;
        f2.features.drawIndirectFirstInstance = firstInstance ? VK_TRUE : VK_FALSE;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f2};
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        const char* crExt = VK_EXT_CONDITIONAL_RENDERING_EXTENSION_NAME;
        di.enabledExtensionCount = 1u;
        di.ppEnabledExtensionNames = &crExt;
        if (vkCreateDevice(physical, &di, nullptr, &device) != VK_SUCCESS) std::exit(1);
        vkGetDeviceQueue(device, 0u, 0u, &queue);
        begin = reinterpret_cast<PFN_vkCmdBeginConditionalRenderingEXT>(vkGetDeviceProcAddr(device, "vkCmdBeginConditionalRenderingEXT"));
        end = reinterpret_cast<PFN_vkCmdEndConditionalRenderingEXT>(vkGetDeviceProcAddr(device, "vkCmdEndConditionalRenderingEXT"));
    }
    PFN_vkCmdBeginConditionalRenderingEXT begin{};
    PFN_vkCmdEndConditionalRenderingEXT end{};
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

// Runs body in a child process, which has seconds to finish; says how it ended if not normally.
template <typename Body>
void Case(const char* title, Body body, unsigned seconds = 10u)
{
    const char* only = std::getenv("CASE");                     // CASE=n: only case n
    if (only && std::strncmp(title, (std::string(only) + ".").c_str(), std::strlen(only) + 1u) != 0) return;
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

// A pool of 9 vertices: a triangle at 0 to 2, a quad at 3 to 8 (two triangles). Draw i, from gl_InstanceIndex, is
// placed in quadrant i of a 64 x 64 target, its red i + 1; gl_VertexIndex picks the pool's vertex.
const char* kVert = R"(#version 450
const vec2 kPool[9] = vec2[9](
    vec2(-0.4, -0.4), vec2( 0.4, -0.4), vec2( 0.0,  0.4),
    vec2(-0.4, -0.4), vec2( 0.4, -0.4), vec2( 0.4,  0.4),
    vec2(-0.4, -0.4), vec2( 0.4,  0.4), vec2(-0.4,  0.4));
layout(location = 0) flat out uint id;
void main()
{
    const uint i = uint(gl_InstanceIndex);
    const vec2 centre = vec2((i & 1u) != 0u ? 0.5 : -0.5, (i & 2u) != 0u ? 0.5 : -0.5);
    gl_Position = vec4(centre + kPool[gl_VertexIndex], 0.5, 1.0);
    id = i;
}
)";
const char* kFrag = R"(#version 450
layout(location = 0) flat in uint id;
layout(location = 0) out vec4 colour;
void main() { colour = vec4(float(id + 1u) / 255.0, 0.0, 0.0, 1.0); }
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
            ii.usage = k == 0 ? VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT : VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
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
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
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
    // Records: the targets' layouts, pre(cb), rendering begun with both cleared, body(cb), rendering ended, the colour
    // copied to the host; submits and waits. Returns, for each draw id 1 to 16, the pixels of its colour.
    VkResult submitted = VK_SUCCESS;   // what the last Run's vkQueueSubmit returned
    template <typename Pre, typename Body>
    std::vector<uint32_t> Run(Pre pre, Body body)
    {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = 64u * 64u * 4u;
        bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        VkBuffer readback{};
        vkCreateBuffer(gpu.device, &bi, nullptr, &readback);
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(gpu.device, readback, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = TypeFor(gpu, r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        VkDeviceMemory rm{};
        vkAllocateMemory(gpu.device, &ai, nullptr, &rm);
        vkBindBufferMemory(gpu.device, readback, rm, 0u);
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
        da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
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
        VkImageMemoryBarrier2 toCopy{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        toCopy.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        toCopy.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        toCopy.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
        toCopy.dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
        toCopy.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        toCopy.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        toCopy.srcQueueFamilyIndex = toCopy.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        toCopy.image = colour;
        toCopy.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        VkDependencyInfo d2{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d2.imageMemoryBarrierCount = 1u;
        d2.pImageMemoryBarriers = &toCopy;
        vkCmdPipelineBarrier2(cb, &d2);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        region.imageExtent = {64u, 64u, 1u};
        vkCmdCopyImageToBuffer(cb, colour, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback, 1u, &region);
        VkMemoryBarrier2 host{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        host.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
        host.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        host.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
        host.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
        VkDependencyInfo d3{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d3.memoryBarrierCount = 1u;
        d3.pMemoryBarriers = &host;
        vkCmdPipelineBarrier2(cb, &d3);
        vkEndCommandBuffer(cb);
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1u;
        si.pCommandBuffers = &cb;
        submitted = vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(gpu.queue);
        void* p = nullptr;
        vkMapMemory(gpu.device, rm, 0u, VK_WHOLE_SIZE, 0u, &p);
        std::vector<uint32_t> pixels(17u, 0u);
        const auto* texels = static_cast<const uint8_t*>(p);
        for (uint32_t t = 0; t < 64u * 64u; ++t)
        {
            const uint8_t red = texels[4u * t];
            if (red >= 1u && red <= 16u) ++pixels[red];
        }
        vkUnmapMemory(gpu.device, rm);
        vkDestroyBuffer(gpu.device, readback, nullptr);
        vkFreeMemory(gpu.device, rm, nullptr);
        return pixels;
    }
};

// A buffer of usage, host-visible, holding bytes.
struct Buf
{
    const Gpu& gpu;
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    void* data{};
    Buf(const Gpu& g, VkDeviceSize bytes, VkBufferUsageFlags usage) : gpu(g)
    {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = bytes;
        bi.usage = usage;
        vkCreateBuffer(g.device, &bi, nullptr, &buffer);
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(g.device, buffer, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = TypeFor(g, r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        vkAllocateMemory(g.device, &ai, nullptr, &memory);
        vkBindBufferMemory(g.device, buffer, memory, 0u);
        vkMapMemory(g.device, memory, 0u, VK_WHOLE_SIZE, 0u, &data);
    }
    ~Buf()
    {
        vkDeviceWaitIdle(gpu.device);
        vkDestroyBuffer(gpu.device, buffer, nullptr);
        vkFreeMemory(gpu.device, memory, nullptr);
    }
};

const VkBufferUsageFlags kPredicate = VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

std::string Drawn(const std::vector<uint32_t>& pixels)
{
    std::string s;
    const char* where[4] = {"top-left", "top-right", "bottom-left", "bottom-right"};
    for (uint32_t id = 1; id <= 4u; ++id)
        s += std::string(id > 1u ? "; " : "") + where[id - 1u] + " " + std::to_string(pixels[id]);
    return "    pixels: " + s;
}

void Begin(const Gpu& gpu, VkCommandBuffer cb, VkBuffer buffer, VkDeviceSize offset, bool inverted)
{
    VkConditionalRenderingBeginInfoEXT info{VK_STRUCTURE_TYPE_CONDITIONAL_RENDERING_BEGIN_INFO_EXT};
    info.buffer = buffer;
    info.offset = offset;
    info.flags = inverted ? VK_CONDITIONAL_RENDERING_INVERTED_BIT_EXT : 0u;
    gpu.begin(cb, &info);
}

// Draws 0 and 1 outside any condition, draws 2 and 3 inside one on a predicate of value; each draw the triangle of
// Lesson 83's pool, one a quadrant.
void Draws(uint32_t value, bool inverted, VkDeviceSize offset = 0u, VkBufferUsageFlags usage = kPredicate)
{
    const size_t mark = g_ids.size();
    {
        Gpu gpu;
        Target t(gpu, VK_SAMPLE_COUNT_1_BIT);
        Buf predicate(gpu, 16u, usage);
        std::memset(predicate.data, 0, 16u);
        if (offset + 4u <= 16u) std::memcpy(static_cast<uint8_t*>(predicate.data) + (offset & ~VkDeviceSize(3u)), &value, 4u);
        const std::vector<uint32_t> px = t.Run([](VkCommandBuffer) {}, [&](VkCommandBuffer cb) {
            vkCmdDraw(cb, 3u, 1u, 0u, 0u);
            vkCmdDraw(cb, 3u, 1u, 0u, 1u);
            Begin(gpu, cb, predicate.buffer, offset, inverted);
            vkCmdDraw(cb, 3u, 1u, 0u, 2u);
            vkCmdDraw(cb, 3u, 1u, 0u, 3u);
            gpu.end(cb);
        });
        std::printf("%s\n", Drawn(px).c_str());
    }
    Said(mark);
}

// Other commands inside a condition of 0: a dispatch that writes 7, a fill of 9, and a clear of the colour attachment.
void Others()
{
    const size_t mark = g_ids.size();
    {
        Gpu gpu;
        Target t(gpu, VK_SAMPLE_COUNT_1_BIT);
        Buf predicate(gpu, 4u, kPredicate);
        std::memset(predicate.data, 0, 4u);
        Buf out(gpu, 16u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        std::memset(out.data, 0, 16u);
        const char* glsl = "#version 450\nlayout(local_size_x = 1) in;\nlayout(set = 0, binding = 0) buffer O { uint v[]; } o;\n"
                           "void main() { o.v[0] = 7u; }\n";
        VkDescriptorSetLayoutBinding binding{0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
        VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        li.bindingCount = 1u;
        li.pBindings = &binding;
        VkDescriptorSetLayout setLayout{};
        vkCreateDescriptorSetLayout(gpu.device, &li, nullptr, &setLayout);
        VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u};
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
        VkDescriptorBufferInfo bi{out.buffer, 0u, VK_WHOLE_SIZE};
        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.dstSet = set;
        w.descriptorCount = 1u;
        w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        w.pBufferInfo = &bi;
        vkUpdateDescriptorSets(gpu.device, 1u, &w, 0u, nullptr);
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pli.setLayoutCount = 1u;
        pli.pSetLayouts = &setLayout;
        VkPipelineLayout layout{};
        vkCreatePipelineLayout(gpu.device, &pli, nullptr, &layout);
        const VkShaderModule m = Module(gpu.device, Compile(glsl, shaderc_compute_shader));
        VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, m, "main", nullptr};
        cpi.layout = layout;
        VkPipeline writer{};
        vkCreateComputePipelines(gpu.device, VK_NULL_HANDLE, 1u, &cpi, nullptr, &writer);
        const std::vector<uint32_t> px = t.Run(
            [&](VkCommandBuffer cb) {
                Begin(gpu, cb, predicate.buffer, 0u, false);
                vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, writer);
                vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0u, 1u, &set, 0u, nullptr);
                vkCmdDispatch(cb, 1u, 1u, 1u);
                vkCmdFillBuffer(cb, out.buffer, 4u, 4u, 9u);
                gpu.end(cb);
            },
            [&](VkCommandBuffer cb) {
                vkCmdDraw(cb, 3u, 1u, 0u, 0u);   // draw 0, unconditional
                Begin(gpu, cb, predicate.buffer, 0u, false);
                VkClearAttachment clear{VK_IMAGE_ASPECT_COLOR_BIT, 0u, {}};
                clear.clearValue.color = {{3.0f / 255.0f, 0.0f, 0.0f, 1.0f}};   // draw 2's red
                VkClearRect rect{{{0, 0}, {64u, 64u}}, 0u, 1u};
                vkCmdClearAttachments(cb, 1u, &clear, 1u, &rect);
                gpu.end(cb);
            });
        vkDeviceWaitIdle(gpu.device);
        const uint32_t* o = static_cast<const uint32_t*>(out.data);
        std::printf("    the dispatch's word: %u (7 if it ran); the fill's word: %u (9 if it ran)\n", o[0], o[1]);
        std::printf("    the clear to draw 2's colour: %u pixels of it; draw 0's triangle: %u pixels\n", px[3], px[1]);
        vkDestroyPipeline(gpu.device, writer, nullptr);
        vkDestroyShaderModule(gpu.device, m, nullptr);
        vkDestroyPipelineLayout(gpu.device, layout, nullptr);
        vkDestroyDescriptorPool(gpu.device, dpool, nullptr);
        vkDestroyDescriptorSetLayout(gpu.device, setLayout, nullptr);
    }
    Said(mark);
}

// Draw 0, an occluder, top-left; a box in an occlusion query, top-left behind it (instance 0) or top-right in the open
// (instance 1); the rendering ended, the query's result copied into the predicate on the GPU, a barrier (or none), and
// rendering begun again; then the object, draw 2, bottom-left, inside conditional rendering on the predicate. Nothing
// is read by the CPU in between.
// how: 0 as described; 1 the predicate made without TRANSFER_DST usage; 2 a device made with the extension and without
// its conditionalRendering feature; 3 the box's query reset and never begun, so it never becomes available.
void FromOcclusion(uint32_t boxInstance, bool barrier, int how = 0)
{
    const size_t mark = g_ids.size();
    {
        Gpu gpu(true, true, true, how != 2);
        Target t(gpu, VK_SAMPLE_COUNT_1_BIT);
        Buf predicate(gpu, 4u, how == 1 ? VkBufferUsageFlags(VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT) : kPredicate);
        std::memset(predicate.data, 0xEE, 4u);
        VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        qi.queryType = VK_QUERY_TYPE_OCCLUSION;
        qi.queryCount = 1u;
        VkQueryPool pool{};
        vkCreateQueryPool(gpu.device, &qi, nullptr, &pool);
        const std::vector<uint32_t> px = t.Run(
            [&](VkCommandBuffer cb) { vkCmdResetQueryPool(cb, pool, 0u, 1u); },
            [&](VkCommandBuffer cb) {
                vkCmdDraw(cb, 3u, 1u, 0u, 0u);   // the occluder
                if (how != 3) vkCmdBeginQuery(cb, pool, 0u, 0u);
                vkCmdDraw(cb, 3u, 1u, 0u, boxInstance);   // the box; the same depth, so behind the occluder it fails LESS
                if (how != 3) vkCmdEndQuery(cb, pool, 0u);
                vkCmdEndRendering(cb);
                vkCmdCopyQueryPoolResults(cb, pool, 0u, 1u, predicate.buffer, 0u, 4u, VK_QUERY_RESULT_WAIT_BIT);
                if (barrier)
                {
                    VkMemoryBarrier2 mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
                    mb.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
                    mb.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
                    mb.dstStageMask = VK_PIPELINE_STAGE_2_CONDITIONAL_RENDERING_BIT_EXT;
                    mb.dstAccessMask = VK_ACCESS_2_CONDITIONAL_RENDERING_READ_BIT_EXT;
                    VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
                    dep.memoryBarrierCount = 1u;
                    dep.pMemoryBarriers = &mb;
                    vkCmdPipelineBarrier2(cb, &dep);
                }
                VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
                ca.imageView = t.colourView;
                ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
                ca.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
                ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
                VkRenderingAttachmentInfo da{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
                da.imageView = t.depthView;
                da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
                da.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
                da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
                VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
                ri.renderArea = {{0, 0}, {64u, 64u}};
                ri.layerCount = 1u;
                ri.colorAttachmentCount = 1u;
                ri.pColorAttachments = &ca;
                ri.pDepthAttachment = &da;
                vkCmdBeginRendering(cb, &ri);
                vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, t.pipeline);
                Begin(gpu, cb, predicate.buffer, 0u, false);
                vkCmdDraw(cb, 3u, 1u, 0u, 2u);   // the object, bottom-left
                gpu.end(cb);
            });
        uint32_t samples = 0u;
        std::memcpy(&samples, predicate.data, 4u);
        if (samples == 0xEEEEEEEEu)   // the bytes it was filled with: nothing was written
            std::printf("    the predicate: not written, still 0xEEEEEEEE; the object, bottom-left: %u pixels\n", px[3]);
        else
            std::printf("    the predicate the GPU wrote: %u samples; the object, bottom-left: %u pixels\n", samples, px[3]);
        // the whole command buffer: did the submit take it, and what was drawn (occluder top-left, box, object)
        std::printf("    vkQueueSubmit: %s\n%s\n", Name(t.submitted), Drawn(px).c_str());
        vkDestroyQueryPool(gpu.device, pool, nullptr);
    }
    Said(mark);
}

void Support()
{
    Gpu gpu;
    VkPhysicalDeviceConditionalRenderingFeaturesEXT cr{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONDITIONAL_RENDERING_FEATURES_EXT};
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &cr};
    vkGetPhysicalDeviceFeatures2(gpu.physical, &f2);
    std::printf("    conditionalRendering %u, inheritedConditionalRendering %u\n", cr.conditionalRendering,
                cr.inheritedConditionalRendering);
}

// Which of the two commands vkGetDeviceProcAddr gives on a device made without the extension, and with it (no layer).
void Commands()
{
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    VkInstance instance{};
    if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) std::exit(1);
    uint32_t n = 1u;
    VkPhysicalDevice physical{};
    vkEnumeratePhysicalDevices(instance, &n, &physical);
    const float priority = 1.0f;
    VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qi.queueCount = 1u;
    qi.pQueuePriorities = &priority;
    for (uint32_t with = 0u; with < 2u; ++with)
    {
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        const char* crExt = VK_EXT_CONDITIONAL_RENDERING_EXTENSION_NAME;
        di.enabledExtensionCount = with;
        di.ppEnabledExtensionNames = &crExt;
        VkDevice device{};
        if (vkCreateDevice(physical, &di, nullptr, &device) != VK_SUCCESS) std::exit(1);
        std::printf("    a device made %s the extension: vkCmdBeginConditionalRenderingEXT %s, vkCmdEndConditionalRenderingEXT %s\n",
                    with ? "with" : "without",
                    vkGetDeviceProcAddr(device, "vkCmdBeginConditionalRenderingEXT") ? "not null" : "null",
                    vkGetDeviceProcAddr(device, "vkCmdEndConditionalRenderingEXT") ? "not null" : "null");
        vkDestroyDevice(device, nullptr);
    }
    vkDestroyInstance(instance, nullptr);
}

// The first line of every run: the validation layer's version (the specification it was built from) and the GPU.
void Versions()
{
    uint32_t count = 0u;
    vkEnumerateInstanceLayerProperties(&count, nullptr);
    std::vector<VkLayerProperties> layers(count);
    vkEnumerateInstanceLayerProperties(&count, layers.data());
    uint32_t layer = 0u;
    for (const VkLayerProperties& l : layers)
        if (std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation") == 0) layer = l.specVersion;
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    VkInstance instance{};
    if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) std::exit(1);
    uint32_t n = 1u;
    VkPhysicalDevice physical{};
    vkEnumeratePhysicalDevices(instance, &n, &physical);
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(physical, &props);
    std::printf("validation layer %u.%u.%u; the GPU: %s, Vulkan %u.%u.%u; the callback returns %s\n",
                VK_API_VERSION_MAJOR(layer), VK_API_VERSION_MINOR(layer), VK_API_VERSION_PATCH(layer), props.deviceName,
                VK_API_VERSION_MAJOR(props.apiVersion), VK_API_VERSION_MINOR(props.apiVersion),
                VK_API_VERSION_PATCH(props.apiVersion), g_stop ? "VK_TRUE" : "VK_FALSE");
    vkDestroyInstance(instance, nullptr);
}
} // namespace

int main()
{
    std::fflush(stdout);
    if (fork() == 0) { Versions(); std::fflush(stdout); _exit(0); }   // in a child, as every case: the parent holds no Vulkan state
    wait(nullptr);
    Case("1. the device:", [] { Support(); });
    std::printf("Lesson 83's triangle in each quadrant; draws 2 and 3 inside the condition:\n");
    Case("2. a predicate of 1:", [] { Draws(1u, false); }, 60u);
    Case("3. a predicate of 0:", [] { Draws(0u, false); }, 60u);
    Case("4. a predicate of 0, inverted:", [] { Draws(0u, true); }, 60u);
    Case("5. a predicate of 256: only its 32 bits count, and any not 0 is true:", [] { Draws(256u, false); }, 60u);
    std::printf("other commands inside a condition of 0:\n");
    Case("6. a dispatch, a fill, a clear of the attachment:", [] { Others(); }, 60u);
    std::printf("the predicate written on the GPU from an occlusion query, then the object drawn on it:\n");
    Case("7. the box behind the occluder, a barrier:", [] { FromOcclusion(0u, true); }, 60u);
    Case("8. the box in the open, a barrier:", [] { FromOcclusion(1u, true); }, 60u);
    Case("9. the box in the open, no barrier, synchronization validation on:", [] { FromOcclusion(1u, false); }, 60u);
    std::printf("predicates that break a rule:\n");
    Case("10. an offset of 2:", [] { Draws(1u, false, 2u); }, 60u);
    Case("11. a buffer made without CONDITIONAL_RENDERING usage:", [] {
        Draws(1u, false, 0u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT); }, 60u);
    Case("12. an offset of 16 in a buffer of 16 bytes:", [] { Draws(1u, false, 16u); }, 60u);
    std::printf("Step 4's case 8, the box in the open with a barrier, each time with one thing wrong:\n");
    Case("13. the predicate made without TRANSFER_DST usage:", [] { FromOcclusion(1u, true, 1); }, 60u);
    Case("14. a device made with the extension, without the conditionalRendering feature:", [] {
        FromOcclusion(1u, true, 2); }, 60u);
    Case("15. the box's query reset and never begun, copied with WAIT:", [] { FromOcclusion(1u, true, 3); }, 60u);
    std::printf("the two commands, asked of vkGetDeviceProcAddr:\n");
    Case("16. a device made without the extension, then one made with it:", [] { Commands(); });
    return 0;
}
