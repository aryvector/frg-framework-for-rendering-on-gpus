// Lesson 101's measurements, in plain Vulkan with the validation layer: what the device offers of shader objects and
// pipeline libraries; a triangle drawn by shader objects, with every state set and with none; linked and unlinked
// shader objects; a pipeline linked from four library parts, against one built whole; and the rules of each.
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
bool g_stop = false;                                             // true: the layer stops each call it reports, as in the tests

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
        // A link's error names the library it is about: "pLibraries[2]".
        const size_t library = text.find("pLibraries[");
        const size_t shut = library == std::string::npos ? library : text.find(']', library);
        if (on.empty() && shut != std::string::npos) on = text.substr(library, shut + 1u - library);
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
        if (!seen)                                               // the layer's own words, before the specification's, once
        {
            std::string head = text.substr(0, at == std::string::npos ? text.size() : at);
            while (!head.empty() && head.back() == ' ') head.pop_back();
            std::fprintf(stderr, "%s (the layer's message)\n    %s\n", id.c_str(), head.c_str());
        }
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
    // VK_FALSE lets the call go on; VK_TRUE, as the tests' messenger returns (tests/GpuDevice.hpp), makes the layer
    // stop it. Section 5 measures both.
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
        case VK_ERROR_VALIDATION_FAILED_EXT: return "VK_ERROR_VALIDATION_FAILED";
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

// Features a device may be made with besides the ones every device here has.
struct Extra
{
    bool depthClamp{false};
    bool alphaToOne{false};
    bool tessellationAndGeometry{false};
};

// A device with VK_EXT_shader_object and VK_EXT_graphics_pipeline_library (with VK_KHR_pipeline_library, which it
// needs), their features, dynamic rendering, synchronization2 and fillModeNonSolid, and the `extra` features; under
// the validation layer; the shader object commands loaded.
struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};
    PFN_vkCreateShadersEXT createShaders{};
    PFN_vkDestroyShaderEXT destroyShader{};
    PFN_vkCmdBindShadersEXT bindShaders{};
    PFN_vkCmdSetPolygonModeEXT setPolygonMode{};
    PFN_vkCmdSetRasterizationSamplesEXT setSamples{};
    PFN_vkCmdSetSampleMaskEXT setSampleMask{};
    PFN_vkCmdSetAlphaToCoverageEnableEXT setAlphaToCoverage{};
    PFN_vkCmdSetColorBlendEnableEXT setBlendEnable{};
    PFN_vkCmdSetColorWriteMaskEXT setWriteMask{};
    PFN_vkCmdSetVertexInputEXT setVertexInput{};
    PFN_vkCmdSetColorBlendEquationEXT setBlendEquation{};
    PFN_vkCmdSetDepthClampEnableEXT setDepthClamp{};
    PFN_vkCmdSetAlphaToOneEnableEXT setAlphaToOne{};

    explicit Gpu(const Extra extra = {})
    {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        const char* layer = "VK_LAYER_KHRONOS_validation";
        const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
        // Layer 1.4.357 reports any one message at most 10 times by default (its enable_message_limit); this program
        // counts the layer's errors, so it turns that limit off.
        const VkBool32 off = VK_FALSE;
        const VkLayerSettingEXT noLimit{"VK_LAYER_KHRONOS_validation", "enable_message_limit",
                                        VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &off};
        const VkLayerSettingsCreateInfoEXT settings{VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT, nullptr, 1u, &noLimit};
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pNext = &settings;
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
        VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT gpl{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GRAPHICS_PIPELINE_LIBRARY_FEATURES_EXT};
        gpl.graphicsPipelineLibrary = VK_TRUE;
        VkPhysicalDeviceShaderObjectFeaturesEXT so{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT, &gpl};
        so.shaderObject = VK_TRUE;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, &so};
        v13.synchronization2 = VK_TRUE;
        v13.dynamicRendering = VK_TRUE;
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &v13};
        f2.features.fillModeNonSolid = VK_TRUE;
        f2.features.depthClamp = extra.depthClamp ? VK_TRUE : VK_FALSE;
        f2.features.alphaToOne = extra.alphaToOne ? VK_TRUE : VK_FALSE;
        f2.features.tessellationShader = f2.features.geometryShader = extra.tessellationAndGeometry ? VK_TRUE : VK_FALSE;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f2};
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        const char* exts[3] = {VK_EXT_SHADER_OBJECT_EXTENSION_NAME, VK_EXT_GRAPHICS_PIPELINE_LIBRARY_EXTENSION_NAME,
                               VK_KHR_PIPELINE_LIBRARY_EXTENSION_NAME};
        di.enabledExtensionCount = 3u;
        di.ppEnabledExtensionNames = exts;
        if (vkCreateDevice(physical, &di, nullptr, &device) != VK_SUCCESS) std::exit(1);
        vkGetDeviceQueue(device, 0u, 0u, &queue);
        auto load = [&](const char* name) { return vkGetDeviceProcAddr(device, name); };
        createShaders = reinterpret_cast<PFN_vkCreateShadersEXT>(load("vkCreateShadersEXT"));
        destroyShader = reinterpret_cast<PFN_vkDestroyShaderEXT>(load("vkDestroyShaderEXT"));
        bindShaders = reinterpret_cast<PFN_vkCmdBindShadersEXT>(load("vkCmdBindShadersEXT"));
        setPolygonMode = reinterpret_cast<PFN_vkCmdSetPolygonModeEXT>(load("vkCmdSetPolygonModeEXT"));
        setSamples = reinterpret_cast<PFN_vkCmdSetRasterizationSamplesEXT>(load("vkCmdSetRasterizationSamplesEXT"));
        setSampleMask = reinterpret_cast<PFN_vkCmdSetSampleMaskEXT>(load("vkCmdSetSampleMaskEXT"));
        setAlphaToCoverage = reinterpret_cast<PFN_vkCmdSetAlphaToCoverageEnableEXT>(load("vkCmdSetAlphaToCoverageEnableEXT"));
        setBlendEnable = reinterpret_cast<PFN_vkCmdSetColorBlendEnableEXT>(load("vkCmdSetColorBlendEnableEXT"));
        setWriteMask = reinterpret_cast<PFN_vkCmdSetColorWriteMaskEXT>(load("vkCmdSetColorWriteMaskEXT"));
        setVertexInput = reinterpret_cast<PFN_vkCmdSetVertexInputEXT>(load("vkCmdSetVertexInputEXT"));
        setBlendEquation = reinterpret_cast<PFN_vkCmdSetColorBlendEquationEXT>(load("vkCmdSetColorBlendEquationEXT"));
        setDepthClamp = reinterpret_cast<PFN_vkCmdSetDepthClampEnableEXT>(load("vkCmdSetDepthClampEnableEXT"));
        setAlphaToOne = reinterpret_cast<PFN_vkCmdSetAlphaToOneEnableEXT>(load("vkCmdSetAlphaToOneEnableEXT"));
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
    std::printf("    pixels: A %u\n", px[0]);   // B is never drawn in this program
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

// kVert and kFrag as shader objects, the vertex shader's next stage the fragment; linked or not.
struct Shaders
{
    const Gpu& gpu;
    VkShaderEXT vs{}, fs{};
    VkResult made{};

    Shaders(const Gpu& g, bool linked) : gpu(g)
    {
        const std::vector<uint32_t> v = Compile(kVert, shaderc_vertex_shader), f = Compile(kFrag, shaderc_fragment_shader);
        const VkPushConstantRange range{VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(Push)};
        VkShaderCreateInfoEXT ci[2]{};
        for (int k = 0; k < 2; ++k)
        {
            ci[k].sType = VK_STRUCTURE_TYPE_SHADER_CREATE_INFO_EXT;
            ci[k].flags = linked ? VK_SHADER_CREATE_LINK_STAGE_BIT_EXT : 0u;
            ci[k].stage = k == 0 ? VK_SHADER_STAGE_VERTEX_BIT : VK_SHADER_STAGE_FRAGMENT_BIT;
            ci[k].nextStage = k == 0 ? VK_SHADER_STAGE_FRAGMENT_BIT : 0u;
            ci[k].codeType = VK_SHADER_CODE_TYPE_SPIRV_EXT;
            ci[k].codeSize = (k == 0 ? v.size() : f.size()) * 4u;
            ci[k].pCode = k == 0 ? v.data() : f.data();
            ci[k].pName = "main";
            ci[k].pushConstantRangeCount = 1u;
            ci[k].pPushConstantRanges = &range;
        }
        VkShaderEXT out[2]{};
        made = g.createShaders(g.device, 2u, ci, nullptr, out);
        vs = out[0];
        fs = out[1];
    }
    ~Shaders()
    {
        gpu.destroyShader(gpu.device, vs, nullptr);
        gpu.destroyShader(gpu.device, fs, nullptr);
    }
    // The two bound; with `others`, the stages they do not use bound to nothing.
    void Bind(VkCommandBuffer cb, bool others) const
    {
        const VkShaderStageFlagBits stages[2] = {VK_SHADER_STAGE_VERTEX_BIT, VK_SHADER_STAGE_FRAGMENT_BIT};
        const VkShaderEXT both[2] = {vs, fs};
        gpu.bindShaders(cb, 2u, stages, both);
        if (!others) return;
        const VkShaderStageFlagBits unused[3] = {VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT, VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT,
                                                 VK_SHADER_STAGE_GEOMETRY_BIT};
        const VkShaderEXT none[3] = {VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE};
        gpu.bindShaders(cb, 3u, unused, none);
    }
    Shaders(const Shaders&) = delete;
    Shaders& operator=(const Shaders&) = delete;
};

// The commands that set every state a draw with these shader objects asks for: what a pipeline would have fixed.
const char* const kSetters[] = {"vkCmdSetViewportWithCount", "vkCmdSetScissorWithCount", "vkCmdSetRasterizerDiscardEnable",
                                "vkCmdSetCullMode", "vkCmdSetFrontFace", "vkCmdSetDepthTestEnable", "vkCmdSetDepthWriteEnable",
                                "vkCmdSetDepthCompareOp", "vkCmdSetDepthBoundsTestEnable", "vkCmdSetStencilTestEnable",
                                "vkCmdSetStencilOp", "vkCmdSetDepthBiasEnable",
                                "vkCmdSetPrimitiveRestartEnable", "vkCmdSetPrimitiveTopology", "vkCmdSetPolygonModeEXT",
                                "vkCmdSetRasterizationSamplesEXT", "vkCmdSetSampleMaskEXT", "vkCmdSetAlphaToCoverageEnableEXT",
                                "vkCmdSetColorBlendEnableEXT", "vkCmdSetColorBlendEquationEXT", "vkCmdSetColorWriteMaskEXT",
                                "vkCmdSetVertexInputEXT"};
const int kSetterCount = int(sizeof kSetters / sizeof kSetters[0]);

// Every one of them, but the one numbered `skip`.
void SetEverything(const Gpu& g, VkCommandBuffer cb, int skip = -1)
{
    const VkViewport vp{0.0f, 0.0f, 64.0f, 64.0f, 0.0f, 1.0f};
    const VkRect2D sc{{0, 0}, {64u, 64u}};
    const VkSampleMask mask = 0xFFFFFFFFu;
    const VkBool32 off = VK_FALSE;
    const VkColorBlendEquationEXT replace{VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ZERO, VK_BLEND_OP_ADD, VK_BLEND_FACTOR_ONE,
                                          VK_BLEND_FACTOR_ZERO, VK_BLEND_OP_ADD};
    const VkColorComponentFlags all = 0xFu;
    int k = 0;
    if (skip != k++) vkCmdSetViewportWithCount(cb, 1u, &vp);
    if (skip != k++) vkCmdSetScissorWithCount(cb, 1u, &sc);
    if (skip != k++) vkCmdSetRasterizerDiscardEnable(cb, VK_FALSE);
    if (skip != k++) vkCmdSetCullMode(cb, VK_CULL_MODE_NONE);
    if (skip != k++) vkCmdSetFrontFace(cb, VK_FRONT_FACE_COUNTER_CLOCKWISE);
    if (skip != k++) vkCmdSetDepthTestEnable(cb, VK_FALSE);
    if (skip != k++) vkCmdSetDepthWriteEnable(cb, VK_FALSE);
    if (skip != k++) vkCmdSetDepthCompareOp(cb, VK_COMPARE_OP_LESS);
    if (skip != k++) vkCmdSetDepthBoundsTestEnable(cb, VK_FALSE);
    if (skip != k++) vkCmdSetStencilTestEnable(cb, VK_FALSE);
    if (skip != k++) vkCmdSetStencilOp(cb, VK_STENCIL_FACE_FRONT_AND_BACK, VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP,
                                       VK_COMPARE_OP_ALWAYS);
    if (skip != k++) vkCmdSetDepthBiasEnable(cb, VK_FALSE);
    if (skip != k++) vkCmdSetPrimitiveRestartEnable(cb, VK_FALSE);
    if (skip != k++) vkCmdSetPrimitiveTopology(cb, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
    if (skip != k++) g.setPolygonMode(cb, VK_POLYGON_MODE_FILL);
    if (skip != k++) g.setSamples(cb, VK_SAMPLE_COUNT_1_BIT);
    if (skip != k++) g.setSampleMask(cb, VK_SAMPLE_COUNT_1_BIT, &mask);
    if (skip != k++) g.setAlphaToCoverage(cb, VK_FALSE);
    if (skip != k++) g.setBlendEnable(cb, 0u, 1u, &off);
    if (skip != k++) g.setBlendEquation(cb, 0u, 1u, &replace);
    if (skip != k++) g.setWriteMask(cb, 0u, 1u, &all);
    if (skip != k++) g.setVertexInput(cb, 0u, nullptr, 0u, nullptr);
}

// The four parts of a graphics pipeline as libraries, and a pipeline linked from them. `vertex` and `fragment` are the
// shaders of the two middle parts.
struct Library
{
    const Gpu& gpu;
    VkPipelineLayout layout;
    VkResult made{VK_SUCCESS};

    VkPipeline Part(VkGraphicsPipelineLibraryFlagsEXT part)
    {
        VkGraphicsPipelineLibraryCreateInfoEXT lib{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_LIBRARY_CREATE_INFO_EXT};
        lib.flags = part;
        VkPipelineRenderingCreateInfo ri{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO, &lib};
        ri.colorAttachmentCount = 1u;
        ri.pColorAttachmentFormats = &kColour;
        ri.depthAttachmentFormat = kDepth;
        VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &ri};
        gp.flags = VK_PIPELINE_CREATE_LIBRARY_BIT_KHR;
        VkPipelineVertexInputStateCreateInfo vin{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
        ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPipelineViewportStateCreateInfo vps{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
        vps.viewportCount = vps.scissorCount = 1u;
        VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        rs.polygonMode = VK_POLYGON_MODE_FILL;
        rs.lineWidth = 1.0f;
        VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
        ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        VkPipelineColorBlendAttachmentState cba{};
        cba.colorWriteMask = 0xFu;
        VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        cb.attachmentCount = 1u;
        cb.pAttachments = &cba;
        const VkDynamicState dyn[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        VkPipelineDynamicStateCreateInfo dynamic{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
        dynamic.dynamicStateCount = 2u;
        dynamic.pDynamicStates = dyn;
        VkShaderModule module{};
        VkPipelineShaderStageCreateInfo stage{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
        stage.pName = "main";
        if (part == VK_GRAPHICS_PIPELINE_LIBRARY_VERTEX_INPUT_INTERFACE_BIT_EXT)
        {
            gp.pVertexInputState = &vin;
            gp.pInputAssemblyState = &ia;
        }
        if (part == VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT)
        {
            module = Module(gpu.device, Compile(kVert, shaderc_vertex_shader));
            stage.stage = VK_SHADER_STAGE_VERTEX_BIT;
            stage.module = module;
            gp.stageCount = 1u;
            gp.pStages = &stage;
            gp.pViewportState = &vps;
            gp.pRasterizationState = &rs;
            gp.pDynamicState = &dynamic;
            gp.layout = layout;
        }
        if (part == VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT)
        {
            module = Module(gpu.device, Compile(kFrag, shaderc_fragment_shader));
            stage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
            stage.module = module;
            gp.stageCount = 1u;
            gp.pStages = &stage;
            gp.pDepthStencilState = &ds;
            gp.pMultisampleState = &ms;
            gp.layout = layout;
        }
        if (part == VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT)
        {
            gp.pColorBlendState = &cb;
            gp.pMultisampleState = &ms;
        }
        VkPipeline p{};
        const VkResult r = vkCreateGraphicsPipelines(gpu.device, VK_NULL_HANDLE, 1u, &gp, nullptr, &p);
        if (r != VK_SUCCESS) made = r;
        if (module) vkDestroyShaderModule(gpu.device, module, nullptr);
        return p;
    }
    VkPipeline Link(const std::vector<VkPipeline>& parts, bool optimise = false)
    {
        VkPipelineLibraryCreateInfoKHR li{VK_STRUCTURE_TYPE_PIPELINE_LIBRARY_CREATE_INFO_KHR};
        li.libraryCount = uint32_t(parts.size());
        li.pLibraries = parts.data();
        VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &li};
        gp.flags = optimise ? VK_PIPELINE_CREATE_LINK_TIME_OPTIMIZATION_BIT_EXT : 0u;
        gp.layout = layout;
        VkPipeline p{};
        const VkResult r = vkCreateGraphicsPipelines(gpu.device, VK_NULL_HANDLE, 1u, &gp, nullptr, &p);
        if (r != VK_SUCCESS) made = r;
        return p;
    }
};

const VkGraphicsPipelineLibraryFlagsEXT kParts[4] = {
    VK_GRAPHICS_PIPELINE_LIBRARY_VERTEX_INPUT_INTERFACE_BIT_EXT, VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT,
    VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT, VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT};
} // namespace

int main()
{
    Gpu gpu;
    std::printf("1. What the course's GPU offers of shader objects and pipeline libraries\n");
    {
        VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT gpl{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GRAPHICS_PIPELINE_LIBRARY_FEATURES_EXT};
        VkPhysicalDeviceShaderObjectFeaturesEXT so{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT, &gpl};
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &so};
        vkGetPhysicalDeviceFeatures2(gpu.physical, &f2);
        VkPhysicalDeviceGraphicsPipelineLibraryPropertiesEXT gp{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GRAPHICS_PIPELINE_LIBRARY_PROPERTIES_EXT};
        VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &gp};
        vkGetPhysicalDeviceProperties2(gpu.physical, &p2);
        std::printf("    shaderObject %u; graphicsPipelineLibrary %u, FastLinking %u\n", so.shaderObject,
                    gpl.graphicsPipelineLibrary, gp.graphicsPipelineLibraryFastLinking);
    }
    Rig rig(gpu);

    std::printf("2. Triangle A drawn by a pipeline, for comparison\n");
    {
        const VkPipeline p = MakePipeline(gpu, rig.layout, {}, Fixed{});
        const size_t mark = g_ids.size();
        VkCommandBuffer cb = rig.Allocate();
        rig.BeginRendering(cb);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
        rig.Draw(cb, 0u, -0.5f);
        ShowPixels(rig.Finish(cb), mark);
        vkDestroyPipeline(gpu.device, p, nullptr);
    }

    std::printf("3. The same triangle drawn by shader objects, linked and not\n");
    for (const bool linked : {true, false})
    {
        Title(linked ? "linked, every state set, the unused stages bound to nothing" : "not linked, the same");
        const size_t mark = g_ids.size();
        Shaders s(gpu, linked);
        std::printf("    vkCreateShadersEXT: %s\n", Name(s.made));
        VkCommandBuffer cb = rig.Allocate();
        rig.BeginRendering(cb, false);
        s.Bind(cb, true);
        SetEverything(gpu, cb);
        rig.Draw(cb, 0u, -0.5f);
        ShowPixels(rig.Finish(cb), mark);
    }

    std::printf("4. Shader objects drawn with something missing: recorded, never submitted\n");
    {
        Shaders s(gpu, true);
        Rule(rig, "every state set, the unused stages never bound", [&] {
            VkCommandBuffer cb = rig.Allocate();
            rig.BeginRendering(cb, false);
            s.Bind(cb, false);
            SetEverything(gpu, cb);
            rig.Draw(cb, 0u, -0.5f);
            vkCmdEndRendering(cb);
            vkEndCommandBuffer(cb);
        });
        for (int skip = 0; skip < kSetterCount; ++skip)
            Rule(rig, (std::string("every state set but ") + kSetters[skip]).c_str(), [&] {
                VkCommandBuffer cb = rig.Allocate();
                rig.BeginRendering(cb, false);
                s.Bind(cb, true);
                SetEverything(gpu, cb, skip);
                rig.Draw(cb, 0u, -0.5f);
                vkCmdEndRendering(cb);
                vkEndCommandBuffer(cb);
            });
    }

    std::printf("5. A pipeline linked from four library parts\n");
    {
        Library lib{gpu, rig.layout};
        std::vector<VkPipeline> parts;
        for (const VkGraphicsPipelineLibraryFlagsEXT part : kParts) parts.push_back(lib.Part(part));
        for (const bool optimise : {false, true})
        {
            Title(optimise ? "linked with LINK_TIME_OPTIMIZATION, the parts made without RETAIN_..._INFO" : "linked as they are");
            const size_t mark = g_ids.size();
            const VkPipeline p = lib.Link(parts, optimise);
            VkCommandBuffer cb = rig.Allocate();
            rig.BeginRendering(cb);
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, p);
            rig.Draw(cb, 0u, -0.5f);
            ShowPixels(rig.Finish(cb), mark);
            vkDestroyPipeline(gpu.device, p, nullptr);
        }
        std::printf("    every part and link: %s\n", Name(lib.made));
        Title("three vertex shaders and three fragment shaders");
        const size_t mark = g_ids.size();
        uint32_t built = 0u, links = 0u;
        Library many{gpu, rig.layout};
        const VkPipeline input = many.Part(kParts[0]), output = many.Part(kParts[3]);
        built += 2u;
        std::vector<VkPipeline> vertex, fragment, linked;
        for (int k = 0; k < 3; ++k)
        {
            vertex.push_back(many.Part(kParts[1]));
            fragment.push_back(many.Part(kParts[2]));
            built += 2u;
        }
        for (const VkPipeline v : vertex)
            for (const VkPipeline f : fragment)
            {
                linked.push_back(many.Link({input, v, f, output}));
                ++links;
            }
        std::printf("    library parts built: %u; pipelines linked from them: %u; all %s\n", built, links, Name(many.made));
        std::printf("    built whole instead: %u pipelines, each compiling its two shaders\n", links);
        Said(mark);
        for (const VkPipeline p : linked) vkDestroyPipeline(gpu.device, p, nullptr);
        for (const VkPipeline p : vertex) vkDestroyPipeline(gpu.device, p, nullptr);
        for (const VkPipeline p : fragment) vkDestroyPipeline(gpu.device, p, nullptr);
        vkDestroyPipeline(gpu.device, input, nullptr);
        vkDestroyPipeline(gpu.device, output, nullptr);
        Rule(rig, "linked without the fragment output part", [&] {
            Library l{gpu, rig.layout};
            const VkPipeline p = l.Link({parts[0], parts[1], parts[2]});
            std::printf("    vkCreateGraphicsPipelines: %s\n", Name(l.made));
            vkDestroyPipeline(gpu.device, p, nullptr);
        });
        // The two links the layer reports, again with the messenger the tests have: the layer stops each call.
        Rule(rig, "linked without the fragment output part, the messenger stopping the call as the tests' does", [&] {
            g_stop = true;
            Library l{gpu, rig.layout};
            const VkPipeline p = l.Link({parts[0], parts[1], parts[2]});
            std::printf("    vkCreateGraphicsPipelines: %s; the pipeline %s\n", Name(l.made), p ? "made" : "not made");
            if (p) vkDestroyPipeline(gpu.device, p, nullptr);
        });
        Rule(rig, "linked with LINK_TIME_OPTIMIZATION, the messenger stopping the call as the tests' does", [&] {
            g_stop = true;
            Library l{gpu, rig.layout};
            const VkPipeline p = l.Link(parts, true);
            std::printf("    vkCreateGraphicsPipelines: %s; the pipeline %s\n", Name(l.made), p ? "made" : "not made");
            if (p) vkDestroyPipeline(gpu.device, p, nullptr);
        });
        for (const VkPipeline p : parts) vkDestroyPipeline(gpu.device, p, nullptr);
    }

    std::printf("6. Shader objects on a device made with more features: every state of section 3 set,\n"
                "   recorded and never submitted\n");
    struct More { const char* what; Extra extra; bool setDepthClamp, setAlphaToOne, bindOthers; };
    for (const More m : {More{"with depthClamp", Extra{true, false, false}, false, false, true},
                         More{"with depthClamp, and vkCmdSetDepthClampEnableEXT(VK_FALSE) too", Extra{true, false, false}, true,
                              false, true},
                         More{"with alphaToOne", Extra{false, true, false}, false, false, true},
                         More{"with alphaToOne, and vkCmdSetAlphaToOneEnableEXT(VK_FALSE) too", Extra{false, true, false},
                              false, true, true},
                         More{"with tessellationShader and geometryShader, the unused stages never bound",
                              Extra{false, false, true}, false, false, false},
                         More{"with tessellationShader and geometryShader, the unused stages bound to nothing",
                              Extra{false, false, true}, false, false, true}})
    {
        Gpu g(m.extra);
        Rig r(g);
        Shaders s(g, true);
        Rule(r, m.what, [&] {
            VkCommandBuffer cb = r.Allocate();
            r.BeginRendering(cb, false);
            s.Bind(cb, m.bindOthers);
            SetEverything(g, cb);
            if (m.setDepthClamp) g.setDepthClamp(cb, VK_FALSE);
            if (m.setAlphaToOne) g.setAlphaToOne(cb, VK_FALSE);
            r.Draw(cb, 0u, -0.5f);
            vkCmdEndRendering(cb);
            vkEndCommandBuffer(cb);
        });
    }
    return 0;
}
