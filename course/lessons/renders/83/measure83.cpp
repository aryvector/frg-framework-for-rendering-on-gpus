// Lesson 83's measurements, in plain Vulkan with the validation layer: several shapes from one pool of vertices, drawn
// by one indirect call, each command choosing its shape; the two mistakes of a command that chooses wrong; the same with
// an index buffer, where vertexOffset and firstIndex choose; and a count read from a buffer (vkCmdDrawIndirectCount).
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
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace
{
bool g_layer = true;                                             // the validation layer on; case 4 runs once without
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

// A device with dynamic rendering and synchronization2; multiDrawIndirect and drawIndirectFirstInstance when asked, and
// the layer's synchronization validation when sync is set.
struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};

    explicit Gpu(bool multi = true, bool firstInstance = true, bool sync = false)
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
        VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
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
        if (vkCreateDevice(physical, &di, nullptr, &device) != VK_SUCCESS) std::exit(1);
        vkGetDeviceQueue(device, 0u, 0u, &queue);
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
        vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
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

std::string Drawn(const std::vector<uint32_t>& pixels)
{
    std::string s;
    const char* where[4] = {"top-left", "top-right", "bottom-left", "bottom-right"};
    for (uint32_t id = 1; id <= 4u; ++id)
        s += std::string(id > 1u ? "; " : "") + where[id - 1u] + " " + std::to_string(pixels[id]);
    return "    pixels: " + s;
}

// The four commands into an indirect buffer, drawn with one vkCmdDrawIndirect.
void Draws(const std::vector<VkDrawIndirectCommand>& commands)
{
    const size_t mark = g_ids.size();
    {
        Gpu gpu;
        Target t(gpu, VK_SAMPLE_COUNT_1_BIT);
        Buf draws(gpu, commands.size() * 16u, VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT);
        std::memcpy(draws.data, commands.data(), commands.size() * 16u);
        const std::vector<uint32_t> px = t.Run([](VkCommandBuffer) {}, [&](VkCommandBuffer cb) {
            vkCmdDrawIndirect(cb, draws.buffer, 0u, uint32_t(commands.size()), 16u);
        });
        std::printf("%s\n", Drawn(px).c_str());
    }
    Said(mark);
}

// An index buffer of a triangle (0 1 2) then a quad (0 1 2 0 2 3), the quad's indices counted from its own first vertex;
// four indexed commands drawn with one vkCmdDrawIndexedIndirect.
void Indexed(int32_t quadOffset, uint32_t quadFirstIndex)
{
    const size_t mark = g_ids.size();
    {
        Gpu gpu;
        Target t(gpu, VK_SAMPLE_COUNT_1_BIT);
        // The quad's six vertices in the pool are 3 4 5 6 7 8: as indices from vertex 3, 0 1 2 3 4 5.
        const uint32_t indices[9] = {0u, 1u, 2u, 0u, 1u, 2u, 3u, 4u, 5u};
        Buf ib(gpu, sizeof(indices), VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
        std::memcpy(ib.data, indices, sizeof(indices));
        const VkDrawIndexedIndirectCommand c[4] = {{3u, 1u, 0u, 0, 0u}, {6u, 1u, quadFirstIndex, quadOffset, 1u},
                                                   {3u, 1u, 0u, 0, 2u}, {6u, 1u, quadFirstIndex, quadOffset, 3u}};
        Buf draws(gpu, sizeof(c), VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT);
        std::memcpy(draws.data, c, sizeof(c));
        const std::vector<uint32_t> px = t.Run([](VkCommandBuffer) {}, [&](VkCommandBuffer cb) {
            vkCmdBindIndexBuffer(cb, ib.buffer, 0u, VK_INDEX_TYPE_UINT32);
            vkCmdDrawIndexedIndirect(cb, draws.buffer, 0u, 4u, sizeof(VkDrawIndexedIndirectCommand));
        });
        std::printf("%s\n", Drawn(px).c_str());
    }
    Said(mark);
}

// The four commands, and a count buffer holding count; vkCmdDrawIndirectCount with a maxDrawCount of 4.
void Counted(uint32_t count)
{
    const size_t mark = g_ids.size();
    {
        Gpu gpu;
        Target t(gpu, VK_SAMPLE_COUNT_1_BIT);
        const VkDrawIndirectCommand c[4] = {{3u, 1u, 0u, 0u}, {6u, 1u, 3u, 1u}, {3u, 1u, 0u, 2u}, {6u, 1u, 3u, 3u}};
        Buf draws(gpu, sizeof(c), VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT);
        std::memcpy(draws.data, c, sizeof(c));
        Buf counter(gpu, 4u, VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT);
        std::memcpy(counter.data, &count, 4u);
        const std::vector<uint32_t> px = t.Run([](VkCommandBuffer) {}, [&](VkCommandBuffer cb) {
            vkCmdDrawIndirectCount(cb, draws.buffer, 0u, counter.buffer, 0u, 4u, 16u);
        });
        std::printf("%s\n", Drawn(px).c_str());
    }
    Said(mark);
}

void Limits()
{
    Gpu gpu;
    VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &v12};
    vkGetPhysicalDeviceFeatures2(gpu.physical, &f2);
    std::printf("    multiDrawIndirect %u, drawIndirectFirstInstance %u, drawIndirectCount %u\n", f2.features.multiDrawIndirect,
                f2.features.drawIndirectFirstInstance, v12.drawIndirectCount);
}
} // namespace

int main()
{
    Case("1. the device:", [] { Limits(); });
    std::printf("a triangle at vertices 0 to 2, a quad at 3 to 8; draw i in quadrant i; one call of 4:\n");
    Case("2. triangle, quad, triangle, quad: firstVertex 0, 3, 0, 3; vertexCount 3, 6, 3, 6:", [] {
        Draws({{3u, 1u, 0u, 0u}, {6u, 1u, 3u, 1u}, {3u, 1u, 0u, 2u}, {6u, 1u, 3u, 3u}}); }, 60u);
    Case("3. the quads with firstVertex 0:", [] {
        Draws({{3u, 1u, 0u, 0u}, {6u, 1u, 0u, 1u}, {3u, 1u, 0u, 2u}, {6u, 1u, 0u, 3u}}); }, 60u);
    Case("4. the quads with vertexCount 3:", [] {
        Draws({{3u, 1u, 0u, 0u}, {3u, 1u, 3u, 1u}, {3u, 1u, 0u, 2u}, {3u, 1u, 3u, 3u}}); }, 60u);
    std::printf("with an index buffer: 0 1 2 for the triangle, then 0 1 2 3 4 5 for the quad:\n");
    Case("5. the quads: firstIndex 3, vertexOffset 3:", [] { Indexed(3, 3u); }, 60u);
    Case("6. the quads: firstIndex 3, vertexOffset 0:", [] { Indexed(0, 3u); }, 60u);
    Case("7. the quads: firstIndex 0, vertexOffset 3:", [] { Indexed(3, 0u); }, 60u);
    std::printf("the count read from a buffer, vkCmdDrawIndirectCount, maxDrawCount 4:\n");
    Case("8. a count of 4:", [] { Counted(4u); }, 60u);
    Case("9. a count of 2:", [] { Counted(2u); }, 60u);
    Case("10. a count of 9, above maxDrawCount:", [] { Counted(9u); }, 60u);
    return 0;
}
