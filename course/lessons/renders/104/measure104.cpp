// Lesson 104's measurements: what the course's GPU offers of VK_EXT_conservative_rasterization (nothing), what the layer
// says of a pipeline that asks for it there (after a control error, to show the layer is listening), and, on the CPU,
// what each mode would cover of Lesson 103's three triangles: overestimation as the specification words it, the pixel
// grown by an extra size, the edges pushed out instead, and underestimation; then Step 8's model in float, in double
// and exact, on those triangles and on one whose edge passes within a millionth of a pixel of six pixel corners.
#include <vulkan/vulkan.h>
#include <shaderc/shaderc.h>

#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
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
    // The messenger also takes warnings, and the general and performance types (Gpu): one that is not an error is
    // printed where it comes, and not counted among the errors.
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT))
    {
        std::printf("    the layer, not an error: %s\n", data->pMessageIdName ? data->pMessageIdName : "?");
        std::fflush(stdout);
    }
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

// The words, wrapped at 86 columns after an indent.
void PrintWrapped(const std::string& text, const char* indent)
{
    std::string line;
    size_t pos = 0u;
    while (pos < text.size())
    {
        size_t space = text.find(' ', pos);
        if (space == std::string::npos) space = text.size();
        const std::string word = text.substr(pos, space - pos);
        if (!line.empty() && std::strlen(indent) + line.size() + 1u + word.size() > 86u)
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

// A device with dynamic rendering and synchronization2 (Vulkan 1.3, where extended dynamic state 1 and 2 are core),
// fillModeNonSolid, and, with `eds3`, VK_EXT_extended_dynamic_state3 with its polygon mode feature; under the
// validation layer.
struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};
    PFN_vkCmdSetPolygonModeEXT setPolygonMode{};

    explicit Gpu(bool eds3)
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
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                         VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        mi.pfnUserCallback = OnMessage;
        reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"))(
            instance, &mi, nullptr, &messenger);
        uint32_t n = 1u;
        vkEnumeratePhysicalDevices(instance, &n, &physical);
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueCount = 1u;
        qi.pQueuePriorities = &priority;
        VkPhysicalDeviceExtendedDynamicState3FeaturesEXT e3{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT};
        e3.extendedDynamicState3PolygonMode = VK_TRUE;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, eds3 ? &e3 : nullptr};
        v13.synchronization2 = VK_TRUE;
        v13.dynamicRendering = VK_TRUE;
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &v13};
        f2.features.fillModeNonSolid = VK_TRUE;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f2};
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        const char* e3name = VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME;
        di.enabledExtensionCount = eds3 ? 1u : 0u;
        di.ppEnabledExtensionNames = &e3name;
        if (vkCreateDevice(physical, &di, nullptr, &device) != VK_SUCCESS) std::exit(1);
        vkGetDeviceQueue(device, 0u, 0u, &queue);
        if (eds3) setPolygonMode = reinterpret_cast<PFN_vkCmdSetPolygonModeEXT>(vkGetDeviceProcAddr(device, "vkCmdSetPolygonModeEXT"));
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

// Draw `id`: one triangle, centred at `offset`, its corners listed one way when id is even and the other way round
// when it is odd; x multiplied by `mirror`; at `depth`. Its colour's red is id + 1.
const char* kVert = R"(#version 450
layout(push_constant) uniform Draw { vec2 offset; float mirror; float depth; uint id; } pc;
layout(location = 0) flat out uint id;
void main()
{
    const vec2 corner[3] = vec2[3](vec2(-0.3, -0.3), vec2(0.3, -0.3), vec2(0.0, 0.3));
    vec2 p = corner[(pc.id & 1u) == 0u ? gl_VertexIndex : 2 - gl_VertexIndex];
    p.x *= pc.mirror;
    gl_Position = vec4(pc.offset + p, pc.depth, 1.0);
    id = pc.id;
}
)";
const char* kFrag = R"(#version 450
layout(location = 0) flat in uint id;
layout(location = 0) out vec4 colour;
void main() { colour = vec4(float(id + 1u) / 255.0, 0.0, 0.0, 1.0); }
)";

struct Push
{
    float offset[2];
    float mirror;
    float depth;
    uint32_t id;
};

VkShaderModule Module(VkDevice d, const std::vector<uint32_t>& w)
{
    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = w.size() * 4u;
    ci.pCode = w.data();
    VkShaderModule m{};
    vkCreateShaderModule(d, &ci, nullptr, &m);
    return m;
}

const VkFormat kColour = VK_FORMAT_R8G8B8A8_UNORM, kDepth = VK_FORMAT_D32_SFLOAT;

// What a static pipeline fixes, for the states this program varies.
struct Fixed
{
    VkCullModeFlags cull{VK_CULL_MODE_NONE};
    VkFrontFace front{VK_FRONT_FACE_COUNTER_CLOCKWISE};
    VkPrimitiveTopology topology{VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    VkPolygonMode polygon{VK_POLYGON_MODE_FILL};
    bool depthTest{false};
    float lineWidth{1.0f};
};

// A pipeline of kVert and kFrag into a 64 x 64 colour and depth target; `dynamic` lists its dynamic states besides
// the viewport and scissor; what is not dynamic comes from `fixed`.
VkPipeline MakePipeline(const Gpu& g, VkPipelineLayout layout, const std::vector<VkDynamicState>& dynamic, const Fixed& fixed,
                        const void* rasterizationNext = nullptr)
{
    const VkShaderModule v = Module(g.device, Compile(kVert, shaderc_vertex_shader));
    const VkShaderModule f = Module(g.device, Compile(kFrag, shaderc_fragment_shader));
    VkPipelineShaderStageCreateInfo stages[2] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_VERTEX_BIT, v, "main", nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_FRAGMENT_BIT, f, "main", nullptr}};
    VkPipelineVertexInputStateCreateInfo vin{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = fixed.topology;
    VkPipelineViewportStateCreateInfo vps{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vps.viewportCount = vps.scissorCount = 1u;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, rasterizationNext};
    rs.polygonMode = fixed.polygon;
    rs.cullMode = fixed.cull;
    rs.frontFace = fixed.front;
    rs.lineWidth = fixed.lineWidth;
    VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    ds.depthTestEnable = fixed.depthTest ? VK_TRUE : VK_FALSE;
    ds.depthWriteEnable = VK_TRUE;
    ds.depthCompareOp = VK_COMPARE_OP_LESS;
    VkPipelineColorBlendAttachmentState cba{};
    cba.colorWriteMask = 0xFu;
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cb.attachmentCount = 1u;
    cb.pAttachments = &cba;
    std::vector<VkDynamicState> all{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    all.insert(all.end(), dynamic.begin(), dynamic.end());
    VkPipelineDynamicStateCreateInfo dyn{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dyn.dynamicStateCount = uint32_t(all.size());
    dyn.pDynamicStates = all.data();
    VkPipelineRenderingCreateInfo ri{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    ri.colorAttachmentCount = 1u;
    ri.pColorAttachmentFormats = &kColour;
    ri.depthAttachmentFormat = kDepth;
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
    gp.pDynamicState = &dyn;
    gp.layout = layout;
    VkPipeline p{};
    vkCreateGraphicsPipelines(g.device, VK_NULL_HANDLE, 1u, &gp, nullptr, &p);
    vkDestroyShaderModule(g.device, v, nullptr);
    vkDestroyShaderModule(g.device, f, nullptr);
    return p;
}

// A 64 x 64 colour and depth target, a pool, a layout with the push constants.
struct Rig
{
    const Gpu& gpu;
    VkCommandPool pool{};
    VkPipelineLayout layout{};
    VkImage images[2]{};
    VkDeviceMemory memory[2]{};
    VkImageView views[2]{};
    VkBuffer readback{};
    VkDeviceMemory readbackMemory{};
    const uint8_t* texels{};

    explicit Rig(const Gpu& g) : gpu(g)
    {
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        vkCreateCommandPool(g.device, &pci, nullptr, &pool);
        const VkPushConstantRange range{VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(Push)};
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pli.pushConstantRangeCount = 1u;
        pli.pPushConstantRanges = &range;
        vkCreatePipelineLayout(g.device, &pli, nullptr, &layout);
        const VkFormat formats[2] = {kColour, kDepth};
        for (int k = 0; k < 2; ++k)
        {
            VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
            ii.imageType = VK_IMAGE_TYPE_2D;
            ii.format = formats[k];
            ii.extent = {64u, 64u, 1u};
            ii.mipLevels = ii.arrayLayers = 1u;
            ii.samples = VK_SAMPLE_COUNT_1_BIT;
            ii.usage = k == 0 ? VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT : VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
            vkCreateImage(g.device, &ii, nullptr, &images[k]);
            VkMemoryRequirements r;
            vkGetImageMemoryRequirements(g.device, images[k], &r);
            VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
            ai.allocationSize = r.size;
            ai.memoryTypeIndex = TypeFor(g, r.memoryTypeBits, 0u);
            vkAllocateMemory(g.device, &ai, nullptr, &memory[k]);
            vkBindImageMemory(g.device, images[k], memory[k], 0u);
            VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
            vi.image = images[k];
            vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
            vi.format = formats[k];
            vi.subresourceRange = {k == 0 ? VkImageAspectFlags(VK_IMAGE_ASPECT_COLOR_BIT) : VkImageAspectFlags(VK_IMAGE_ASPECT_DEPTH_BIT), 0u, 1u, 0u, 1u};
            vkCreateImageView(g.device, &vi, nullptr, &views[k]);
        }
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = 64u * 64u * 4u;
        bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        vkCreateBuffer(g.device, &bi, nullptr, &readback);
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(g.device, readback, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = TypeFor(g, r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        vkAllocateMemory(g.device, &ai, nullptr, &readbackMemory);
        vkBindBufferMemory(g.device, readback, readbackMemory, 0u);
        void* p = nullptr;
        vkMapMemory(g.device, readbackMemory, 0u, VK_WHOLE_SIZE, 0u, &p);
        texels = static_cast<const uint8_t*>(p);
    }
    ~Rig()
    {
        vkDeviceWaitIdle(gpu.device);
        for (int k = 0; k < 2; ++k)
        {
            vkDestroyImageView(gpu.device, views[k], nullptr);
            vkDestroyImage(gpu.device, images[k], nullptr);
            vkFreeMemory(gpu.device, memory[k], nullptr);
        }
        vkDestroyBuffer(gpu.device, readback, nullptr);
        vkFreeMemory(gpu.device, readbackMemory, nullptr);
        vkDestroyPipelineLayout(gpu.device, layout, nullptr);
        vkDestroyCommandPool(gpu.device, pool, nullptr);
    }
    VkCommandBuffer Allocate()
    {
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
    // The targets cleared, a rendering begun, the viewport and scissor set.
    void BeginRendering(VkCommandBuffer cb, bool viewportAndScissor = true)
    {
        VkImageMemoryBarrier2 b[2]{};
        for (int k = 0; k < 2; ++k)
        {
            b[k].sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
            b[k].dstStageMask = k == 0 ? VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT
                                       : VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
            b[k].dstAccessMask = k == 0 ? VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT
                                        : VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
            b[k].oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
            b[k].newLayout = k == 0 ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
            b[k].srcQueueFamilyIndex = b[k].dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            b[k].image = images[k];
            b[k].subresourceRange = {k == 0 ? VkImageAspectFlags(VK_IMAGE_ASPECT_COLOR_BIT) : VkImageAspectFlags(VK_IMAGE_ASPECT_DEPTH_BIT), 0u, 1u, 0u, 1u};
        }
        VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        dep.imageMemoryBarrierCount = 2u;
        dep.pImageMemoryBarriers = b;
        vkCmdPipelineBarrier2(cb, &dep);
        VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        ca.imageView = views[0];
        ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingAttachmentInfo da{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        da.imageView = views[1];
        da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        da.clearValue.depthStencil = {1.0f, 0u};
        VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
        ri.renderArea = {{0, 0}, {64u, 64u}};
        ri.layerCount = 1u;
        ri.colorAttachmentCount = 1u;
        ri.pColorAttachments = &ca;
        ri.pDepthAttachment = &da;
        vkCmdBeginRendering(cb, &ri);
        if (!viewportAndScissor) return;
        const VkViewport vp{0.0f, 0.0f, 64.0f, 64.0f, 0.0f, 1.0f};
        const VkRect2D sc{{0, 0}, {64u, 64u}};
        vkCmdSetViewport(cb, 0u, 1u, &vp);
        vkCmdSetScissor(cb, 0u, 1u, &sc);
    }
    void Draw(VkCommandBuffer cb, uint32_t id, float x, float mirror = 1.0f, float depth = 0.5f, uint32_t vertices = 3u)
    {
        const Push p{{x, 0.0f}, mirror, depth, id};
        vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof p, &p);
        vkCmdDraw(cb, vertices, 1u, 0u, 0u);
    }
    // The rendering ended, the colour copied out, submitted and waited for; the pixels of each draw id 0 to 3.
    std::vector<uint32_t> Finish(VkCommandBuffer cb)
    {
        vkCmdEndRendering(cb);
        VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        b.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        b.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        b.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
        b.dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
        b.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        b.image = images[0];
        b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        dep.imageMemoryBarrierCount = 1u;
        dep.pImageMemoryBarriers = &b;
        vkCmdPipelineBarrier2(cb, &dep);
        VkBufferImageCopy region{};
        region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        region.imageExtent = {64u, 64u, 1u};
        vkCmdCopyImageToBuffer(cb, images[0], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback, 1u, &region);
        VkMemoryBarrier2 host{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        host.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
        host.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        host.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
        host.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
        VkDependencyInfo d2{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d2.memoryBarrierCount = 1u;
        d2.pMemoryBarriers = &host;
        vkCmdPipelineBarrier2(cb, &d2);
        vkEndCommandBuffer(cb);
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1u;
        si.pCommandBuffers = &cb;
        vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(gpu.queue);
        vkResetCommandPool(gpu.device, pool, 0u);
        std::vector<uint32_t> px(4u, 0u);
        for (uint32_t t = 0; t < 64u * 64u; ++t)
            if (texels[4u * t] >= 1u && texels[4u * t] <= 4u) ++px[texels[4u * t] - 1u];
        return px;
    }
};

// The triangles of Lesson 103's triangles.bin, in pixels of a 32 x 32 grid: the needle, an ordinary triangle, the spike.
const uint32_t kN = 32u;
std::vector<double> g_tris;

using P = std::pair<double, double>;

// The triangle `v` (x0, y0, x1, y1, x2, y2) clipped to the square [x0, x1] x [y0, y1], boundaries included
// (Sutherland and Hodgman).
std::vector<P> Clip(const double* v, double x0, double x1, double y0, double y1)
{
    std::vector<P> poly = {{v[0], v[1]}, {v[2], v[3]}, {v[4], v[5]}};
    for (int side = 0; side < 4 && !poly.empty(); ++side)
    {
        auto inside = [&](const P& q) {
            return side == 0 ? q.first >= x0 : side == 1 ? q.first <= x1 : side == 2 ? q.second >= y0 : q.second <= y1;
        };
        auto cut = [&](const P& a, const P& b) {
            const double at = side == 0 ? x0 : side == 1 ? x1 : side == 2 ? y0 : y1;
            const double s = side < 2 ? (at - a.first) / (b.first - a.first) : (at - a.second) / (b.second - a.second);
            return P{a.first + s * (b.first - a.first), a.second + s * (b.second - a.second)};
        };
        std::vector<P> next;
        for (size_t k = 0; k < poly.size(); ++k)
        {
            const P& a = poly[k];
            const P& b = poly[(k + 1) % poly.size()];
            if (inside(b))
            {
                if (!inside(a)) next.push_back(cut(a, b));
                next.push_back(b);
            }
            else if (inside(a))
                next.push_back(cut(a, b));
        }
        poly = next;
    }
    return poly;
}
std::vector<P> Clip(int t, double x0, double x1, double y0, double y1) { return Clip(&g_tris[t * 6], x0, x1, y0, y1); }

// The triangle `v` with each edge pushed out by d, and the corners where the pushed edges meet (mitred): the
// specification's "increased in size ... at each of its edges", read one way.
std::array<double, 6> Pushed(const double* v, double d)
{
    double a[3], b[3], c[3];   // edge k pushed out: a x + b y = c
    for (int k = 0; k < 3; ++k)
    {
        const double px = v[2 * k], py = v[2 * k + 1], qx = v[(2 * k + 2) % 6], qy = v[(2 * k + 3) % 6];
        const double rx = v[(2 * k + 4) % 6], ry = v[(2 * k + 5) % 6];   // the third corner, inside
        const double len = std::hypot(qx - px, qy - py);
        double nx = (qy - py) / len, ny = -(qx - px) / len;               // a unit normal of the edge
        if (nx * (rx - px) + ny * (ry - py) > 0.0) { nx = -nx; ny = -ny; } // turned to point away from the inside
        a[k] = nx;
        b[k] = ny;
        c[k] = nx * px + ny * py + d;
    }
    std::array<double, 6> out{};
    for (int k = 0; k < 3; ++k)   // corner k is where edge k - 1 and edge k meet
    {
        const int i = (k + 2) % 3, j = k;
        const double det = a[i] * b[j] - a[j] * b[i];
        out[2 * k] = (c[i] * b[j] - c[j] * b[i]) / det;
        out[2 * k + 1] = (a[i] * c[j] - a[j] * c[i]) / det;
    }
    return out;
}
std::vector<std::array<double, 6>> g_pushed;   // [t * 2 + 0]: pushed 0.25, [t * 2 + 1]: pushed 0.5

double Area(const std::vector<P>& poly)
{
    double a = 0.0;
    for (size_t k = 0; k < poly.size(); ++k)
        a += poly[k].first * poly[(k + 1) % poly.size()].second - poly[(k + 1) % poly.size()].first * poly[k].second;
    return std::fabs(a) / 2.0;
}

// Whether point q is inside triangle t or on its edges.
bool Inside(int t, double qx, double qy)
{
    const double* v = &g_tris[t * 6];
    double s[3];
    for (int e = 0; e < 3; ++e)
    {
        const double ax = v[2 * e], ay = v[2 * e + 1], bx = v[(2 * e + 2) % 6], by = v[(2 * e + 3) % 6];
        s[e] = (bx - ax) * (qy - ay) - (by - ay) * (qx - ax);
    }
    return (s[0] >= 0.0 && s[1] >= 0.0 && s[2] >= 0.0) || (s[0] <= 0.0 && s[1] <= 0.0 && s[2] <= 0.0);
}

// Pixel (x, y) of triangle t: 0 not covered, 1 covered, by each rule.
int ByArea(int t, uint32_t x, uint32_t y) { return Area(Clip(t, x, x + 1.0, y, y + 1.0)) > 1e-9 ? 1 : 0; }
int ByTouch(int t, uint32_t x, uint32_t y, double grow)
{
    return Clip(t, x - grow, x + 1.0 + grow, y - grow, y + 1.0 + grow).empty() ? 0 : 1;
}
int ByCorners(int t, uint32_t x, uint32_t y)
{
    return Inside(t, x, y) && Inside(t, x + 1.0, y) && Inside(t, x, y + 1.0) && Inside(t, x + 1.0, y + 1.0) ? 1 : 0;
}
int ByCentre(int t, uint32_t x, uint32_t y) { return Inside(t, x + 0.5, y + 0.5) ? 1 : 0; }
int ByPushed(int t, uint32_t x, uint32_t y, int which)
{
    return Clip(g_pushed[t * 2 + which].data(), x, x + 1.0, y, y + 1.0).empty() ? 0 : 1;
}

// Step 8's model, the answer's code, with T for its double: float or double.
bool g_touchIsGap = false;                                       // section 6 sets it, to count the model with <=
template <typename T>
bool SeparatedT(const T v[6], T x0, T y0, T x1, T y1, T ax, T ay)
{
    T tmin = T(1e30), tmax = T(-1e30);
    for (int k = 0; k < 3; ++k)
    {
        const T p = v[2 * k] * ax + v[2 * k + 1] * ay;
        tmin = std::min(tmin, p);
        tmax = std::max(tmax, p);
    }
    const T corners[4] = {x0 * ax + y0 * ay, x1 * ax + y0 * ay, x0 * ax + y1 * ay, x1 * ax + y1 * ay};
    const T smin = *std::min_element(corners, corners + 4), smax = *std::max_element(corners, corners + 4);
    if (g_touchIsGap) return tmax <= smin || smax <= tmin;       // the mistake section 6 counts: a touch taken for a gap
    return tmax < smin || smax < tmin;
}
template <typename T>
int OverT(const float* tri, uint32_t x, uint32_t y)
{
    const T v[6] = {tri[0], tri[1], tri[2], tri[3], tri[4], tri[5]};
    const T x0 = T(x), y0 = T(y), x1 = T(x) + T(1), y1 = T(y) + T(1);
    if (SeparatedT<T>(v, x0, y0, x1, y1, T(1), T(0)) || SeparatedT<T>(v, x0, y0, x1, y1, T(0), T(1))) return 0;
    for (int e = 0; e < 3; ++e)
    {
        const T ex = v[(2 * e + 2) % 6] - v[2 * e], ey = v[(2 * e + 3) % 6] - v[2 * e + 1];
        if (SeparatedT<T>(v, x0, y0, x1, y1, -ey, ex)) return 0;
    }
    return 1;
}
template <typename T>
int UnderT(const float* tri, uint32_t x, uint32_t y)
{
    const T v[6] = {tri[0], tri[1], tri[2], tri[3], tri[4], tri[5]};
    auto inside = [&](T qx, T qy) {
        T s[3];
        for (int e = 0; e < 3; ++e)
            s[e] = (v[(2 * e + 2) % 6] - v[2 * e]) * (qy - v[2 * e + 1]) - (v[(2 * e + 3) % 6] - v[2 * e + 1]) * (qx - v[2 * e]);
        return (s[0] >= T(0) && s[1] >= T(0) && s[2] >= T(0)) || (s[0] <= T(0) && s[1] <= T(0) && s[2] <= T(0));
    };
    return inside(T(x), T(y)) && inside(T(x) + T(1), T(y)) && inside(T(x), T(y) + T(1)) && inside(T(x) + T(1), T(y) + T(1)) ? 1 : 0;
}

// The same tests, exact: every coordinate times 2^21 is a whole number for these triangles (checked in Whole), and
// every product and sum below then fits in 64 bits (coordinates under 2^26, products under 2^52, sums under 2^54).
const int kShift = 21;
bool Whole(const float* tri)
{
    for (int k = 0; k < 6; ++k)
    {
        const double s = std::ldexp(double(tri[k]), kShift);
        if (s != std::floor(s) || tri[k] < 0.0f || tri[k] >= 32.0f) return false;
    }
    return true;
}
int OverExact(const float* tri, uint32_t x, uint32_t y)
{
    int64_t v[6];
    for (int k = 0; k < 6; ++k) v[k] = int64_t(std::ldexp(double(tri[k]), kShift));
    const int64_t x0 = int64_t(x) << kShift, y0 = int64_t(y) << kShift, x1 = int64_t(x + 1u) << kShift, y1 = int64_t(y + 1u) << kShift;
    auto separated = [&](int64_t ax, int64_t ay) {
        int64_t tmin = INT64_MAX, tmax = INT64_MIN;
        for (int k = 0; k < 3; ++k)
        {
            const int64_t p = v[2 * k] * ax + v[2 * k + 1] * ay;
            tmin = std::min(tmin, p);
            tmax = std::max(tmax, p);
        }
        const int64_t c[4] = {x0 * ax + y0 * ay, x1 * ax + y0 * ay, x0 * ax + y1 * ay, x1 * ax + y1 * ay};
        return tmax < *std::min_element(c, c + 4) || *std::max_element(c, c + 4) < tmin;
    };
    if (separated(1, 0) || separated(0, 1)) return 0;
    for (int e = 0; e < 3; ++e)
        if (separated(-(v[(2 * e + 3) % 6] - v[2 * e + 1]), v[(2 * e + 2) % 6] - v[2 * e])) return 0;
    return 1;
}
// The edge function of edge e at the point (qx, qy), exact, in units of 2^-42 pixel squared.
int64_t EdgeExact(const float* tri, int e, int64_t qx, int64_t qy)
{
    int64_t v[6];
    for (int k = 0; k < 6; ++k) v[k] = int64_t(std::ldexp(double(tri[k]), kShift));
    return (v[(2 * e + 2) % 6] - v[2 * e]) * ((qy << kShift) - v[2 * e + 1]) - (v[(2 * e + 3) % 6] - v[2 * e + 1]) * ((qx << kShift) - v[2 * e]);
}
int UnderExact(const float* tri, uint32_t x, uint32_t y)
{
    auto inside = [&](int64_t qx, int64_t qy) {
        int64_t s[3];
        for (int e = 0; e < 3; ++e) s[e] = EdgeExact(tri, e, qx, qy);
        return (s[0] >= 0 && s[1] >= 0 && s[2] >= 0) || (s[0] <= 0 && s[1] <= 0 && s[2] <= 0);
    };
    return inside(x, y) && inside(x + 1, y) && inside(x, y + 1) && inside(x + 1, y + 1) ? 1 : 0;
}

template <typename Rule>
void Counts(const char* title, Rule rule)
{
    int each[3] = {0, 0, 0};
    for (int t = 0; t < 3; ++t)
        for (uint32_t y = 0; y < kN; ++y)
            for (uint32_t x = 0; x < kN; ++x) each[t] += rule(t, x, y);
    std::printf("  %-46s needle %3d, triangle %3d, spike %3d\n", title, each[0], each[1], each[2]);
}
} // namespace

int main(int argc, char** argv)
{
    if (argc < 2) return 1;
    {
        std::FILE* f = std::fopen(argv[1], "rb");
        if (!f) return 1;
        float v[18];
        if (std::fread(v, sizeof(float), 18u, f) != 18u) return 1;
        std::fclose(f);
        g_tris.assign(v, v + 18);
    }
    Gpu gpu(false);
    std::printf("1. What the course's GPU offers of VK_EXT_conservative_rasterization\n");
    {
        uint32_t n = 0u;
        vkEnumerateDeviceExtensionProperties(gpu.physical, nullptr, &n, nullptr);
        std::vector<VkExtensionProperties> ext(n);
        vkEnumerateDeviceExtensionProperties(gpu.physical, nullptr, &n, ext.data());
        bool has = false;
        for (const VkExtensionProperties& e : ext) has = has || std::strcmp(e.extensionName, VK_EXT_CONSERVATIVE_RASTERIZATION_EXTENSION_NAME) == 0;
        std::printf("    the extension: %s, among %u device extensions\n", has ? "offered" : "not offered", n);
    }
    std::printf("2. A pipeline with VkPipelineRasterizationConservativeStateCreateInfoEXT chained,\n"
                "   on a device made without the extension\n");
    {
        // Which validation layer the loader found, and what this program's messenger takes.
        uint32_t layers = 0u;
        vkEnumerateInstanceLayerProperties(&layers, nullptr);
        std::vector<VkLayerProperties> found(layers);
        vkEnumerateInstanceLayerProperties(&layers, found.data());
        for (const VkLayerProperties& l : found)
            if (std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation") == 0)
                std::printf("    the layer: %s, version %u.%u.%u\n", l.layerName, VK_API_VERSION_MAJOR(l.specVersion),
                            VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
        std::printf("    the messenger: errors and warnings, of the validation, general and performance\n"
                    "    types; it returns VK_FALSE, so each call goes on to the driver\n");
    }
    {
        Rig rig(gpu);
        // The control: the same pipeline, without the structure, with a line width of 2 and no wideLines feature.
        // The layer must report it; if it does, the messenger is live, and its silence below means something.
        std::printf("    the control: no structure, a line width of 2, wideLines not enabled\n");
        size_t mark = g_ids.size();
        Fixed wide;
        wide.lineWidth = 2.0f;
        const VkPipeline control = MakePipeline(gpu, rig.layout, {}, wide);
        Said(mark);
        if (control) vkDestroyPipeline(gpu.device, control, nullptr);
        std::printf("    the structure chained, OVERESTIMATE, a line width of 1\n");
        mark = g_ids.size();
        VkPipelineRasterizationConservativeStateCreateInfoEXT cs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_CONSERVATIVE_STATE_CREATE_INFO_EXT};
        cs.conservativeRasterizationMode = VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT;
        const VkPipeline p = MakePipeline(gpu, rig.layout, {}, Fixed{}, &cs);
        std::printf("    a pipeline made: %s\n", p != VK_NULL_HANDLE ? "yes" : "no");
        Said(mark);
        if (p) vkDestroyPipeline(gpu.device, p, nullptr);
    }
    std::printf("3. On the CPU, in double, Lesson 103's triangles on its 32 x 32 grid: the pixels each\n"
                "   rule covers\n");
    Counts("Lesson 103's clipping: area left > 1e-9", [](int t, uint32_t x, uint32_t y) { return ByArea(t, x, y); });
    Counts("overestimate: any part, edges included", [](int t, uint32_t x, uint32_t y) { return ByTouch(t, x, y, 0.0); });
    Counts("the same, the pixel grown 0.25 a side", [](int t, uint32_t x, uint32_t y) { return ByTouch(t, x, y, 0.25); });
    Counts("the same, the pixel grown 0.5 a side", [](int t, uint32_t x, uint32_t y) { return ByTouch(t, x, y, 0.5); });
    Counts("underestimate: the whole pixel inside", [](int t, uint32_t x, uint32_t y) { return ByCorners(t, x, y); });
    Counts("the pixel's centre inside, edges included", [](int t, uint32_t x, uint32_t y) { return ByCentre(t, x, y); });
    std::string list;
    for (int t = 0; t < 3; ++t)
        for (uint32_t y = 0; y < kN; ++y)
            for (uint32_t x = 0; x < kN; ++x)
                if (ByTouch(t, x, y, 0.0) && !ByArea(t, x, y))
                    list += std::string(list.empty() ? "" : " ") + (t == 0 ? "n" : t == 1 ? "t" : "s") + "(" + std::to_string(x) +
                            "," + std::to_string(y) + ")";
    std::printf("  pixels the triangle only touches, an edge or a corner on the pixel's (n, t, s):\n");
    PrintWrapped(list, "    ");

    std::printf("4. Growing, two ways, on the same grid: the pixel grown at each side (Step 8's model),\n"
                "   and each edge of the triangle pushed out, the corners where the pushed edges meet\n");
    for (int t = 0; t < 3; ++t)
    {
        g_pushed.push_back(Pushed(&g_tris[t * 6], 0.25));
        g_pushed.push_back(Pushed(&g_tris[t * 6], 0.5));
    }
    Counts("the pixel grown 0.01 a side", [](int t, uint32_t x, uint32_t y) { return ByTouch(t, x, y, 0.01); });
    Counts("the pixel grown 0.0625 a side", [](int t, uint32_t x, uint32_t y) { return ByTouch(t, x, y, 0.0625); });
    Counts("the pixel grown 0.25 a side", [](int t, uint32_t x, uint32_t y) { return ByTouch(t, x, y, 0.25); });
    Counts("the edges pushed out 0.25", [](int t, uint32_t x, uint32_t y) { return ByPushed(t, x, y, 0); });
    Counts("the pixel grown 0.5 a side", [](int t, uint32_t x, uint32_t y) { return ByTouch(t, x, y, 0.5); });
    Counts("the edges pushed out 0.5", [](int t, uint32_t x, uint32_t y) { return ByPushed(t, x, y, 1); });
    std::printf("  the needle's corner (2, 3), pushed out 0.25: (%.1f, %.1f); 0.5: (%.1f, %.1f)\n",
                g_pushed[0][0], g_pushed[0][1], g_pushed[1][0], g_pushed[1][1]);
    {
        std::string only;
        for (uint32_t y = 0; y < kN; ++y)
            for (uint32_t x = 0; x < kN; ++x)
            {
                const int grown = ByTouch(0, x, y, 0.25), pushed = ByPushed(0, x, y, 0);
                if (grown != pushed)
                    only += std::string(only.empty() ? "" : " ") + (grown ? "grown" : "pushed") + "(" + std::to_string(x) + "," +
                            std::to_string(y) + ")";
            }
        std::printf("  the needle at 0.25, the pixels only one of the two covers:\n");
        PrintWrapped(only.empty() ? "none" : only, "    ");
    }

    std::printf("5. Step 8's model in float, in double, and exact (in whole numbers of 2^-21 pixel, in\n"
                "   64-bit integers): the pixels each covers on the 32 x 32 grid\n");
    const float near[6] = {19.0f, 7.0f, 13.9f, 7.9f, 25.9f, 27.7f};
    float tri[4][6];
    for (int t = 0; t < 3; ++t)
        for (int k = 0; k < 6; ++k) tri[t][k] = float(g_tris[t * 6 + k]);
    std::memcpy(tri[3], near, sizeof near);
    const char* names[4] = {"needle", "triangle", "spike", "near miss"};
    std::printf("  %-12s overestimate: float double exact   underestimate: float double exact\n", "");
    std::string doubleWrong, floatWrong;
    for (int t = 0; t < 4; ++t)
    {
        if (!Whole(tri[t]))
        {
            std::printf("  %s: a coordinate is not a whole number of 2^-21 pixel; no exact count\n", names[t]);
            continue;
        }
        int n[6] = {0, 0, 0, 0, 0, 0};
        for (uint32_t y = 0; y < kN; ++y)
            for (uint32_t x = 0; x < kN; ++x)
            {
                const int r[6] = {OverT<float>(tri[t], x, y), OverT<double>(tri[t], x, y), OverExact(tri[t], x, y),
                                  UnderT<float>(tri[t], x, y), UnderT<double>(tri[t], x, y), UnderExact(tri[t], x, y)};
                for (int k = 0; k < 6; ++k) n[k] += r[k];
                const std::string at = std::string(names[t]) + " (" + std::to_string(x) + "," + std::to_string(y) + ")";
                if (r[1] != r[2] || r[4] != r[5]) doubleWrong += (doubleWrong.empty() ? "" : ", ") + at;
                if (r[0] != r[2]) floatWrong += std::string(floatWrong.empty() ? "" : " ") + "o(" + std::to_string(x) + "," + std::to_string(y) + ")";
                if (r[3] != r[5]) floatWrong += std::string(floatWrong.empty() ? "" : " ") + "u(" + std::to_string(x) + "," + std::to_string(y) + ")";
            }
        std::printf("  %-12s %19d %6d %5d %21d %6d %5d\n", names[t], n[0], n[1], n[2], n[3], n[4], n[5]);
    }
    std::printf("  pixels where double and exact differ: %s\n", doubleWrong.empty() ? "none" : doubleWrong.c_str());
    std::printf("  pixels where float and exact differ (o: overestimate, u: underestimate):\n");
    PrintWrapped(floatWrong.empty() ? "none" : floatWrong, "    ");
    std::printf("  the near miss is (19, 7), (13.9, 7.9), (25.9, 27.7), as floats. The pixel corners\n"
                "  less than 0.00001 of a pixel from one of its edges, not on it, and how far:\n");
    std::string close;
    for (int e = 0; e < 3; ++e)
    {
        const double ex = double(near[(2 * e + 2) % 6]) - near[2 * e], ey = double(near[(2 * e + 3) % 6]) - near[2 * e + 1];
        const double len = std::hypot(ex, ey);
        for (int64_t cy = 0; cy <= 32; ++cy)
            for (int64_t cx = 0; cx <= 32; ++cx)
            {
                const int64_t f = EdgeExact(near, e, cx, cy);
                const double distance = std::fabs(std::ldexp(double(f), -2 * kShift)) / len;
                const double along = ((cx - double(near[2 * e])) * ex + (cy - double(near[2 * e + 1])) * ey) / (len * len);
                if (f != 0 && distance < 1e-5 && along >= 0.0 && along <= 1.0)   // beside the edge itself, not its line
                {
                    char one[64];
                    std::snprintf(one, sizeof one, "(%d,%d) %.1e", int(cx), int(cy), distance);
                    close += (close.empty() ? "" : ", ") + std::string(one);
                }
            }
    }
    PrintWrapped(close.empty() ? "none" : close, "    ");

    std::printf("6. For Step 8's rules: the model in double with a touch taken for a gap (<=), and the\n"
                "   ordinary triangle on grids smaller than it\n");
    {
        int each[3] = {0, 0, 0};
        g_touchIsGap = true;
        for (int t = 0; t < 3; ++t)
            for (uint32_t y = 0; y < kN; ++y)
                for (uint32_t x = 0; x < kN; ++x) each[t] += OverT<double>(tri[t], x, y);
        g_touchIsGap = false;
        std::printf("  %-46s needle %3d, triangle %3d, spike %3d\n", "the model with <=, overestimate, 32 x 32", each[0], each[1], each[2]);
        // By clipping, which Step 8's model does not use: a pixel is touched when what the clipping leaves is not
        // empty, and inside whole when what it leaves has the pixel's whole area, 1.
        int over = 0, under = 0, modelOver[2] = {0, 0}, modelUnder[2] = {0, 0};
        for (uint32_t y = 0; y < 15u; ++y)
            for (uint32_t x = 0; x < 15u; ++x)
            {
                over += ByTouch(1, x, y, 0.0);
                under += Area(Clip(1, x, x + 1.0, y, y + 1.0)) > 1.0 - 1e-9 ? 1 : 0;
            }
        for (int g = 0; g < 2; ++g)
            for (uint32_t y = 0; y < 15u + g; ++y)
                for (uint32_t x = 0; x < 15u + g; ++x)
                {
                    modelOver[g] += OverT<double>(tri[1], x, y);
                    modelUnder[g] += UnderT<double>(tri[1], x, y);
                }
        std::printf("  the triangle on 15 x 15, by clipping:           overestimate %3d, underestimate %3d\n", over, under);
        std::printf("  the triangle on 15 x 15, by the model:          overestimate %3d, underestimate %3d\n", modelOver[0], modelUnder[0]);
        std::printf("  the model, one row and column too many (16 x 16): overestimate %3d, underestimate %3d\n", modelOver[1], modelUnder[1]);
    }
    return 0;
}
