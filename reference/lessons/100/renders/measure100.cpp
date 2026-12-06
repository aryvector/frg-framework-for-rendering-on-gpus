// Lesson 100's measurements, in plain Vulkan with the validation layer: what the device offers of dynamic state; one
// pipeline culling and facing as each draw says, against four static pipelines; what the layer says when dynamic state
// is not set, set before the pipeline, or made invalid by a static one; a static pipeline given dynamic values; the
// topology, the polygon mode and the depth test set at draw time.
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

std::vector<std::string> g_ids;                                  // the layer's errors in this process, in order
std::vector<std::pair<std::string, std::string>> g_words;        // each VUID once, with the specification's words
size_t g_from = 0u;                                              // where the errors of the write being checked begin
bool g_stop = false;   // true: the messenger returns VK_TRUE, as the tests' does, and the layer skips the call it reported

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
        // Every error, the layer's own sentence before the specification's words (handles differ from run to run).
        std::string own = text.substr(0u, at);
        while (!own.empty() && own.back() == ' ') own.pop_back();
        std::fprintf(stderr, "  %s, the layer's own words: %s\n", id.c_str(), own.c_str());
        std::fflush(stderr);
    }
    return g_stop ? VK_TRUE : VK_FALSE;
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
};

// A pipeline of kVert and kFrag into a 64 x 64 colour and depth target; `dynamic` lists its dynamic states besides
// the viewport and scissor; what is not dynamic comes from `fixed`.
VkPipeline MakePipeline(const Gpu& g, VkPipelineLayout layout, const std::vector<VkDynamicState>& dynamic, const Fixed& fixed)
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
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = fixed.polygon;
    rs.cullMode = fixed.cull;
    rs.frontFace = fixed.front;
    rs.lineWidth = 1.0f;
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
        std::memset(const_cast<uint8_t*>(texels), 0, 64u * 64u * 4u);   // a skipped copy shows 0 pixels, not the last case's
        vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(gpu.queue);
        vkResetCommandPool(gpu.device, pool, 0u);
        std::vector<uint32_t> px(4u, 0u);
        for (uint32_t t = 0; t < 64u * 64u; ++t)
            if (texels[4u * t] >= 1u && texels[4u * t] <= 4u) ++px[texels[4u * t] - 1u];
        return px;
    }
};

void Title(const char* what)
{
    std::printf("  %s\n", what);
    std::fflush(stdout);
}

void ShowPixels(const std::vector<uint32_t>& px, size_t mark)
{
    std::printf("    pixels: A %u, B %u\n", px[0], px[1]);
    Said(mark);
}

const char* CullName(VkCullModeFlags c) { return c == VK_CULL_MODE_NONE ? "NONE" : c == VK_CULL_MODE_BACK_BIT ? "BACK" : "FRONT"; }
const char* FrontName(VkFrontFace f) { return f == VK_FRONT_FACE_COUNTER_CLOCKWISE ? "CCW" : "CW"; }

// Records with `body`, never submitted; what the layer says.
template <typename Body>
void Rule(Rig& rig, const char* what, Body body)
{
    Case((std::string("  ") + what).c_str(), [&] {
        const size_t mark = g_ids.size();
        g_from = mark;
        body();
        Said(mark);
    });
}
} // namespace

int main()
{
    std::printf("1. What the course's GPU offers of dynamic state\n");
    {
        Gpu probe(false);
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(probe.physical, &props);
        VkPhysicalDeviceExtendedDynamicStateFeaturesEXT e1{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT};
        VkPhysicalDeviceExtendedDynamicState2FeaturesEXT e2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_2_FEATURES_EXT, &e1};
        VkPhysicalDeviceExtendedDynamicState3FeaturesEXT e3{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT, &e2};
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &e3};
        vkGetPhysicalDeviceFeatures2(probe.physical, &f2);
        VkPhysicalDeviceExtendedDynamicState3PropertiesEXT p3{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_PROPERTIES_EXT};
        VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &p3};
        vkGetPhysicalDeviceProperties2(probe.physical, &p2);
        std::printf("    Vulkan %u.%u: extended dynamic state 1 and 2 are core\n", VK_API_VERSION_MAJOR(props.apiVersion),
                    VK_API_VERSION_MINOR(props.apiVersion));
        std::printf("    extendedDynamicState %u; extendedDynamicState2 %u, LogicOp %u, PatchControlPoints %u\n",
                    e1.extendedDynamicState, e2.extendedDynamicState2, e2.extendedDynamicState2LogicOp,
                    e2.extendedDynamicState2PatchControlPoints);
        std::printf("    extendedDynamicState3: PolygonMode %u, DepthClampEnable %u, ColorBlendEnable %u,\n",
                    e3.extendedDynamicState3PolygonMode, e3.extendedDynamicState3DepthClampEnable,
                    e3.extendedDynamicState3ColorBlendEnable);
        std::printf("      ColorWriteMask %u, RasterizationSamples %u, SampleLocationsEnable %u\n",
                    e3.extendedDynamicState3ColorWriteMask, e3.extendedDynamicState3RasterizationSamples,
                    e3.extendedDynamicState3SampleLocationsEnable);
        std::printf("    dynamicPrimitiveTopologyUnrestricted %u\n", p3.dynamicPrimitiveTopologyUnrestricted);
    }

    Gpu gpu(true);
    Rig rig(gpu);
    const std::vector<VkDynamicState> cullAndFront{VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE};

    std::printf("2. Triangle A, its corners one way, and B, the other way: one pipeline with cull mode\n"
                "   and front face dynamic, each set before the draws\n");
    {
        const VkPipeline p = MakePipeline(gpu, rig.layout, cullAndFront, Fixed{});
        struct Way { VkCullModeFlags cull; VkFrontFace front; float mirror; };
        for (const Way w : {Way{VK_CULL_MODE_NONE, VK_FRONT_FACE_COUNTER_CLOCKWISE, 1.0f},
                            Way{VK_CULL_MODE_NONE, VK_FRONT_FACE_CLOCKWISE, 1.0f},
                            Way{VK_CULL_MODE_BACK_BIT, VK_FRONT_FACE_COUNTER_CLOCKWISE, 1.0f},
                            Way{VK_CULL_MODE_BACK_BIT, VK_FRONT_FACE_CLOCKWISE, 1.0f},
                            Way{VK_CULL_MODE_BACK_BIT, VK_FRONT_FACE_COUNTER_CLOCKWISE, -1.0f},
                            Way{VK_CULL_MODE_BACK_BIT, VK_FRONT_FACE_CLOCKWISE, -1.0f}})
        {
            char what[96];
            std::snprintf(what, sizeof what, "cull %s, front %s%s", CullName(w.cull), FrontName(w.front), w.mirror < 0.0f ? ", x mirrored" : "");
            Title(what);
            const size_t mark = g_ids.size();
            VkCommandBuffer cb = rig.Allocate();
            rig.BeginRendering(cb);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
            vkCmdSetCullMode(cb, w.cull);
            vkCmdSetFrontFace(cb, w.front);
            rig.Draw(cb, 0u, -0.5f, w.mirror);
            rig.Draw(cb, 1u, 0.5f, w.mirror);
            ShowPixels(rig.Finish(cb), mark);
        }
        vkDestroyPipeline(gpu.device, p, nullptr);
    }

    std::printf("3. The same four unmirrored ways with four static pipelines, one for each\n");
    {
        int made = 0;
        for (const VkCullModeFlags cull : {VkCullModeFlags(VK_CULL_MODE_NONE), VkCullModeFlags(VK_CULL_MODE_BACK_BIT)})
            for (const VkFrontFace front : {VK_FRONT_FACE_COUNTER_CLOCKWISE, VK_FRONT_FACE_CLOCKWISE})
            {
                Fixed f;
                f.cull = cull;
                f.front = front;
                char what[96];
                std::snprintf(what, sizeof what, "static cull %s, front %s", CullName(cull), FrontName(front));
                Title(what);
                const size_t mark = g_ids.size();
                const VkPipeline p = MakePipeline(gpu, rig.layout, {}, f);
                ++made;
                VkCommandBuffer cb = rig.Allocate();
                rig.BeginRendering(cb);
                vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
                rig.Draw(cb, 0u, -0.5f);
                rig.Draw(cb, 1u, 0.5f);
                ShowPixels(rig.Finish(cb), mark);
                vkDestroyPipeline(gpu.device, p, nullptr);
            }
        std::printf("    pipelines made: %d static, against 1 with the two states dynamic\n", made);
    }

    std::printf("4. A static pipeline (BACK, front CCW) given vkCmdSetCullMode(NONE) before its draws\n");
    for (const bool stop : {false, true})
    {
        Title(stop ? "the same, the messenger returning VK_TRUE as the tests' does" : "static cull BACK, then NONE set");
        g_stop = stop;
        g_from = g_ids.size();                                   // each case names its own errors
        Fixed f;
        f.cull = VK_CULL_MODE_BACK_BIT;
        const VkPipeline p = MakePipeline(gpu, rig.layout, {}, f);
        const size_t mark = g_ids.size();
        VkCommandBuffer cb = rig.Allocate();
        rig.BeginRendering(cb);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
        vkCmdSetCullMode(cb, VK_CULL_MODE_NONE);
        rig.Draw(cb, 0u, -0.5f);
        rig.Draw(cb, 1u, 0.5f);
        ShowPixels(rig.Finish(cb), mark);
        vkDestroyPipeline(gpu.device, p, nullptr);
        g_stop = false;
    }

    std::printf("5. When dynamic state is missing: recorded, never submitted\n");
    {
        Fixed staticBack;
        staticBack.cull = VK_CULL_MODE_BACK_BIT;
        const VkPipeline dyn = MakePipeline(gpu, rig.layout, cullAndFront, Fixed{});
        const VkPipeline stat = MakePipeline(gpu, rig.layout, {}, staticBack);
        Rule(rig, "the dynamic pipeline drawn with neither state set", [&] {
            VkCommandBuffer cb = rig.Allocate();
            rig.BeginRendering(cb);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, dyn);
            rig.Draw(cb, 0u, -0.5f);
            vkCmdEndRendering(cb);
            vkEndCommandBuffer(cb);
        });
        const VkPipeline six = MakePipeline(gpu, rig.layout,
                                            {VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE, VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY,
                                             VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE, VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE,
                                             VK_DYNAMIC_STATE_DEPTH_COMPARE_OP}, Fixed{});
        Rule(rig, "six states dynamic, none set", [&] {
            VkCommandBuffer cb = rig.Allocate();
            rig.BeginRendering(cb);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, six);
            rig.Draw(cb, 0u, -0.5f);
            vkCmdEndRendering(cb);
            vkEndCommandBuffer(cb);
        });
        // Layer 1.4.357 left out the front face, the depth write and the compare op above: these show when it checks them.
        Rule(rig, "the cull mode set to BACK, the front face not", [&] {
            VkCommandBuffer cb = rig.Allocate();
            rig.BeginRendering(cb);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, dyn);
            vkCmdSetCullMode(cb, VK_CULL_MODE_BACK_BIT);
            rig.Draw(cb, 0u, -0.5f);
            vkCmdEndRendering(cb);
            vkEndCommandBuffer(cb);
        });
        Rule(rig, "the cull mode set to NONE, the front face not", [&] {
            VkCommandBuffer cb = rig.Allocate();
            rig.BeginRendering(cb);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, dyn);
            vkCmdSetCullMode(cb, VK_CULL_MODE_NONE);
            rig.Draw(cb, 0u, -0.5f);
            vkCmdEndRendering(cb);
            vkEndCommandBuffer(cb);
        });
        Rule(rig, "six dynamic: cull mode NONE, topology and depth test on set; depth write, compare op not", [&] {
            VkCommandBuffer cb = rig.Allocate();
            rig.BeginRendering(cb);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, six);
            vkCmdSetCullMode(cb, VK_CULL_MODE_NONE);
            vkCmdSetPrimitiveTopology(cb, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
            vkCmdSetDepthTestEnable(cb, VK_TRUE);
            rig.Draw(cb, 0u, -0.5f);
            vkCmdEndRendering(cb);
            vkEndCommandBuffer(cb);
        });
        Rule(rig, "the viewport and the scissor, dynamic in every pipeline here, not set", [&] {
            VkCommandBuffer cb = rig.Allocate();
            rig.BeginRendering(cb, false);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, stat);
            rig.Draw(cb, 0u, -0.5f);
            vkCmdEndRendering(cb);
            vkEndCommandBuffer(cb);
        });
        vkDestroyPipeline(gpu.device, six, nullptr);
        Rule(rig, "both set before the dynamic pipeline is bound", [&] {
            VkCommandBuffer cb = rig.Allocate();
            rig.BeginRendering(cb);
            vkCmdSetCullMode(cb, VK_CULL_MODE_BACK_BIT);
            vkCmdSetFrontFace(cb, VK_FRONT_FACE_COUNTER_CLOCKWISE);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, dyn);
            rig.Draw(cb, 0u, -0.5f);
            vkCmdEndRendering(cb);
            vkEndCommandBuffer(cb);
        });
        Rule(rig, "both set, a static pipeline bound and drawn, the dynamic one bound again", [&] {
            VkCommandBuffer cb = rig.Allocate();
            rig.BeginRendering(cb);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, dyn);
            vkCmdSetCullMode(cb, VK_CULL_MODE_BACK_BIT);
            vkCmdSetFrontFace(cb, VK_FRONT_FACE_COUNTER_CLOCKWISE);
            rig.Draw(cb, 0u, -0.5f);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, stat);
            rig.Draw(cb, 1u, 0.5f);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, dyn);
            rig.Draw(cb, 0u, -0.5f);
            vkCmdEndRendering(cb);
            vkEndCommandBuffer(cb);
        });
        Rule(rig, "the same, with only the cull mode set again", [&] {
            VkCommandBuffer cb = rig.Allocate();
            rig.BeginRendering(cb);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, dyn);
            vkCmdSetCullMode(cb, VK_CULL_MODE_BACK_BIT);
            vkCmdSetFrontFace(cb, VK_FRONT_FACE_COUNTER_CLOCKWISE);
            rig.Draw(cb, 0u, -0.5f);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, stat);
            rig.Draw(cb, 1u, 0.5f);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, dyn);
            vkCmdSetCullMode(cb, VK_CULL_MODE_BACK_BIT);
            rig.Draw(cb, 0u, -0.5f);
            vkCmdEndRendering(cb);
            vkEndCommandBuffer(cb);
        });
        Rule(rig, "both set in one command buffer, drawn in the next", [&] {
            VkCommandBuffer first = rig.Allocate();
            vkCmdSetCullMode(first, VK_CULL_MODE_BACK_BIT);
            vkCmdSetFrontFace(first, VK_FRONT_FACE_COUNTER_CLOCKWISE);
            vkEndCommandBuffer(first);
            VkCommandBuffer cb = rig.Allocate();
            rig.BeginRendering(cb);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, dyn);
            rig.Draw(cb, 0u, -0.5f);
            vkCmdEndRendering(cb);
            vkEndCommandBuffer(cb);
        });
        vkDestroyPipeline(gpu.device, stat, nullptr);
        vkDestroyPipeline(gpu.device, dyn, nullptr);
    }

    std::printf("6. A triangle-list pipeline with its topology dynamic, drawn as LINE_LIST, 3 vertices\n");
    for (const bool eds3 : {true, false})
    {
        Gpu g(eds3);
        Rig r(g);
        const VkPipeline p = MakePipeline(g, r.layout, {VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY}, Fixed{});
        for (int k = 0; k < (eds3 ? 2 : 3); ++k)   // the third: LINE_LIST again, the messenger returning VK_TRUE
        {
            const VkPrimitiveTopology t = k == 0 ? VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST : VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
            g_stop = k == 2;
            g_from = g_ids.size();
            std::printf("  %s, set to %s%s\n", eds3 ? "with VK_EXT_extended_dynamic_state3" : "without it",
                        t == VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST ? "TRIANGLE_LIST" : "LINE_LIST",
                        g_stop ? ", the messenger returning VK_TRUE as the tests' does" : "");
            std::fflush(stdout);
            const size_t drawn = g_ids.size();
            VkCommandBuffer cb = r.Allocate();
            r.BeginRendering(cb);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
            vkCmdSetPrimitiveTopology(cb, t);
            r.Draw(cb, 0u, -0.5f);
            const std::vector<uint32_t> px = r.Finish(cb);
            std::printf("    pixels: A %u\n", px[0]);
            Said(drawn);
            g_stop = false;
        }
        vkDestroyPipeline(g.device, p, nullptr);
    }

    std::printf("7. The polygon mode dynamic (VK_EXT_extended_dynamic_state3): FILL, then LINE\n");
    {
        const VkPipeline p = MakePipeline(gpu, rig.layout, {VK_DYNAMIC_STATE_POLYGON_MODE_EXT}, Fixed{});
        for (const VkPolygonMode m : {VK_POLYGON_MODE_FILL, VK_POLYGON_MODE_LINE})
        {
            Title(m == VK_POLYGON_MODE_FILL ? "FILL" : "LINE");
            const size_t mark = g_ids.size();
            VkCommandBuffer cb = rig.Allocate();
            rig.BeginRendering(cb);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
            gpu.setPolygonMode(cb, m);
            rig.Draw(cb, 0u, -0.5f);
            ShowPixels(rig.Finish(cb), mark);
        }
        vkDestroyPipeline(gpu.device, p, nullptr);
    }

    std::printf("8. The depth test dynamic: A near (0.2), then B far (0.8) over it, both at the centre\n");
    {
        const VkPipeline p = MakePipeline(gpu, rig.layout, {VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE}, Fixed{});
        for (const bool test : {true, false})
        {
            Title(test ? "depth test on" : "depth test off");
            const size_t mark = g_ids.size();
            VkCommandBuffer cb = rig.Allocate();
            rig.BeginRendering(cb);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
            vkCmdSetDepthTestEnable(cb, test ? VK_TRUE : VK_FALSE);
            rig.Draw(cb, 0u, 0.0f, 1.0f, 0.2f);
            rig.Draw(cb, 2u, 0.0f, 1.0f, 0.8f);
            const std::vector<uint32_t> px = rig.Finish(cb);
            std::printf("    pixels: A %u, B %u\n", px[0], px[2]);
            Said(mark);
        }
        vkDestroyPipeline(gpu.device, p, nullptr);
    }

    std::printf("9. The depth write and the compare op dynamic, the depth test on: A (0.5), then B\n"
                "   farther (0.8) at the same place\n");
    {
        const VkPipeline p = MakePipeline(gpu, rig.layout, {VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE, VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE,
                                                            VK_DYNAMIC_STATE_DEPTH_COMPARE_OP}, Fixed{});
        struct Way { const char* what; VkBool32 write; VkCompareOp forA, forB; };
        for (const Way w : {Way{"write on, LESS for both", VK_TRUE, VK_COMPARE_OP_LESS, VK_COMPARE_OP_LESS},
                            Way{"write off, LESS for both", VK_FALSE, VK_COMPARE_OP_LESS, VK_COMPARE_OP_LESS},
                            Way{"write on, ALWAYS for A, then GREATER for B", VK_TRUE, VK_COMPARE_OP_ALWAYS,
                                VK_COMPARE_OP_GREATER}})
        {
            Title(w.what);
            const size_t mark = g_ids.size();
            VkCommandBuffer cb = rig.Allocate();
            rig.BeginRendering(cb);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
            vkCmdSetDepthTestEnable(cb, VK_TRUE);
            vkCmdSetDepthWriteEnable(cb, w.write);
            vkCmdSetDepthCompareOp(cb, w.forA);
            rig.Draw(cb, 0u, 0.0f, 1.0f, 0.5f);
            vkCmdSetDepthCompareOp(cb, w.forB);
            rig.Draw(cb, 2u, 0.0f, 1.0f, 0.8f);
            const std::vector<uint32_t> px = rig.Finish(cb);
            std::printf("    pixels: A %u, B %u\n", px[0], px[2]);
            Said(mark);
        }
        vkDestroyPipeline(gpu.device, p, nullptr);
    }
    return 0;
}
