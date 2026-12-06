// Lesson 85's measurements, in plain Vulkan with the validation layer: 64 objects on an 8 x 8 grid culled on the GPU
// against a region smaller than the screen, kept by their bounds, by their centres, and by their centres against a
// grown region; the commands written with the slot or the object as firstInstance; the count left without its reset
// from frame to frame; each barrier left out, with the layer's synchronization validation on; the fill recorded after
// the dispatch; a device made without multiDrawIndirect enabled, drawing through vkCmdDrawIndirectCount; and every
// object given a command, the culled ones an instance count of 0.
#include <vulkan/vulkan.h>
#include <shaderc/shaderc.h>

#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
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
        std::string key = on.empty() ? id : id + ", on " + on;
        // A hazard says at which command, and which access came after which: "vkCmdX():  Hazard ... (usage: A,
        // prior_usage: B, ...".
        const size_t cmd = text.find("| vkCmd");
        const size_t usage = text.find("(usage: ");
        const size_t prior = text.find(", prior_usage: ");
        if (cmd != std::string::npos && usage != std::string::npos && prior != std::string::npos)
        {
            const size_t paren = text.find("()", cmd);
            const size_t comma = text.find(',', prior + 15u);
            key += ", at " + text.substr(cmd + 2u, paren - cmd - 2u) + ":\n      " + text.substr(usage + 8u, prior - usage - 8u) +
                   ",\n      after " + text.substr(prior + 15u, comma - prior - 15u);
        }
        // Layer 1.4.357 words a hazard otherwise: "vkCmdX(): READ_AFTER_WRITE hazard detected. Who reads which buffer,
        // which was previously written by what. [The buffer is referenced by descriptor binding N ...] ... a prior
        // write (ACCESS) at STAGE." The handle is left out, so that two runs print the same.
        const size_t hazard = text.find(" hazard detected. ");
        if (hazard != std::string::npos && usage == std::string::npos)
        {
            const size_t start = hazard + 18u;
            const size_t stop = text.find(". ", start);
            std::string what = text.substr(start, stop == std::string::npos ? stop : stop - start);
            for (size_t hex = what.find(" 0x"); hex != std::string::npos; hex = what.find(" 0x"))
            {
                size_t after = hex + 3u;
                while (after < what.size() && std::isxdigit(static_cast<unsigned char>(what[after]))) ++after;
                what.erase(hex, after - hex);
            }
            const size_t paren = text.find("():");
            const size_t name = paren == std::string::npos ? paren : text.rfind("vkCmd", paren);
            key = id;
            if (name != std::string::npos) key += ", at " + text.substr(name, paren - name) + ":";
            key += "\n      " + what;
            const size_t binding = text.find("descriptor binding ");
            if (binding != std::string::npos) key += "\n      through " + text.substr(binding, text.find(' ', binding + 19u) - binding);
            const size_t prior = text.find("a prior ");
            if (prior != std::string::npos)
            {
                std::string after = text.substr(prior, text.find('\n', prior) - prior);
                while (!after.empty() && (after.back() == '.' || after.back() == ' ')) after.pop_back();
                key += "\n      " + after;
            }
        }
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

// A device with dynamic rendering, synchronization2 and drawIndirectCount; multiDrawIndirect and drawIndirectFirstInstance
// when asked, and the layer's synchronization validation when sync is set.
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
#ifdef SHADER_ACCESSES
        // Built so by make14.sh only: the setting the course's framework adds (Lesson 37, Step 14), with which layer
        // 1.4.357 counts what a shader reads and writes through its descriptors.
        static const VkBool32 on = VK_TRUE;
        static const VkLayerSettingEXT shaderAccesses{"VK_LAYER_KHRONOS_validation", "syncval_shader_accesses_heuristic",
                                                      VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &on};
        static VkLayerSettingsCreateInfoEXT settings{VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT, nullptr, 1u,
                                                     &shaderAccesses};
        vf.pNext = &settings;
#endif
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

// Object i of 64 is a small triangle at its centre on an 8 x 8 grid, the same centre the culling shader tests; its red is
// i + 1, so the picture says which objects were drawn and where.
const char* kVert = R"(#version 450
vec2 ObjectCentre(uint i) { return vec2(-0.875 + 0.25 * float(i % 8u), -0.875 + 0.25 * float(i / 8u)); }
layout(location = 0) flat out uint id;
void main()
{
    const vec2 corners[3] = vec2[3](vec2(-1.0, -1.0), vec2(1.0, -1.0), vec2(0.0, 1.0));
    id = uint(gl_InstanceIndex);
    gl_Position = vec4(ObjectCentre(id) + 0.08 * corners[gl_VertexIndex], 0.5, 1.0);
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
    // copied to the host; submits and waits. Returns, for each red 1 to 64, the pixels of that colour.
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
        std::vector<uint32_t> pixels(65u, 0u);
        const auto* texels = static_cast<const uint8_t*>(p);
        for (uint32_t t = 0; t < 64u * 64u; ++t)
        {
            const uint8_t red = texels[4u * t];
            if (red >= 1u && red <= 64u) ++pixels[red];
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

// How the culling shader decides and what it writes; how the frame is recorded.
struct Way
{
    int keep = 0;              // 0 the bounds touch the region; 1 the centre in it; 2 the centre in it grown by the radius
    bool slot = false;         // firstInstance the slot instead of the object
    bool fill = true;          // the count filled with 0 before the dispatch
    bool before = true;        // the barrier from the fill to the shader
    bool clear = false;        // that barrier's source stage CLEAR instead of ALL_TRANSFER
    bool writeonly = true;     // the commands' binding declared writeonly
    bool after = true;         // the barrier from the shader to the indirect read
    bool fillAfter = false;    // the fill recorded after the dispatch instead of before it
    bool multi = true;         // the device made with multiDrawIndirect enabled
    bool zero = false;         // every object a slot, the culled ones written with instanceCount 0 (Lesson 82's way)
};

// The objects case 1 keeps: those whose circle reaches the region, as the culling shader tests them.
bool KeptByCircle(uint32_t i)
{
    const float cx = -0.875f + 0.25f * float(i % 8u), cy = -0.875f + 0.25f * float(i / 8u);
    const float dx = cx - std::clamp(cx, -0.5f, 0.5f), dy = cy - std::clamp(cy, -0.5f, 0.5f);
    return std::sqrt(dx * dx + dy * dy) <= 0.15f;
}

// Where the grid is not printed, one line on which objects the picture has: case 1's, none, or others.
void SayPicture(const std::vector<uint32_t>& px)
{
    bool same = true, none = true;
    for (uint32_t id = 0; id < 64u; ++id)
    {
        same = same && ((px[1u + id] > 0u) == KeptByCircle(id));
        none = none && px[1u + id] == 0u;
    }
    std::printf("    the picture: %s\n", same ? "the same objects as case 1" : none ? "no object at all" : "not case 1's objects");
}

std::string Cull(const Way& w)
{
    const char* keep[3] = {
        "    const vec2 nearest = clamp(c, vec2(-0.5), vec2(0.5));\n    if (distance(c, nearest) > 0.15) return;\n",
        "    if (any(lessThan(c, vec2(-0.5))) || any(greaterThan(c, vec2(0.5)))) return;\n",
        "    if (any(lessThan(c, vec2(-0.65))) || any(greaterThan(c, vec2(0.65)))) return;\n"};
    const char* zero = "    const vec2 nearest = clamp(c, vec2(-0.5), vec2(0.5));\n"
                       "    const uint n = distance(c, nearest) > 0.15 ? 0u : 1u;\n";
    return std::string("#version 450\nlayout(local_size_x = 64) in;\n"
                       "struct Draw { uint vertexCount; uint instanceCount; uint firstVertex; uint firstInstance; };\n"
                       "layout(set = 0, binding = 0) " + std::string(w.writeonly ? "writeonly " : "") + "buffer Commands { Draw cmds[]; };\n"
                       "layout(set = 0, binding = 1) buffer Count { uint drawCount; };\n"
                       "vec2 ObjectCentre(uint i) { return vec2(-0.875 + 0.25 * float(i % 8u), -0.875 + 0.25 * float(i / 8u)); }\n"
                       "void main()\n{\n    const uint i = gl_GlobalInvocationID.x;\n    const vec2 c = ObjectCentre(i);\n") +
           (w.zero ? zero : keep[w.keep]) + "    const uint slot = atomicAdd(drawCount, 1u);\n    cmds[slot] = Draw(3u, " +
           (w.zero ? "n" : "1u") + ", 0u, " +
           (w.slot ? "slot" : "i") + ");\n}\n";
}

// The culling pipeline: binding 0 the commands, binding 1 the count.
struct Culler
{
    const Gpu& gpu;
    VkDescriptorSetLayout setLayout{};
    VkDescriptorPool pool{};
    VkDescriptorSet set{};
    VkPipelineLayout layout{};
    VkPipeline pipeline{};
    Culler(const Gpu& g, const std::string& glsl, VkBuffer commands, VkBuffer count) : gpu(g)
    {
        VkDescriptorSetLayoutBinding b[2] = {{0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                                             {1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
        VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        li.bindingCount = 2u;
        li.pBindings = b;
        vkCreateDescriptorSetLayout(g.device, &li, nullptr, &setLayout);
        VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u};
        VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        dpi.maxSets = 1u;
        dpi.poolSizeCount = 1u;
        dpi.pPoolSizes = &size;
        vkCreateDescriptorPool(g.device, &dpi, nullptr, &pool);
        VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        dai.descriptorPool = pool;
        dai.descriptorSetCount = 1u;
        dai.pSetLayouts = &setLayout;
        vkAllocateDescriptorSets(g.device, &dai, &set);
        VkDescriptorBufferInfo bi[2] = {{commands, 0u, VK_WHOLE_SIZE}, {count, 0u, VK_WHOLE_SIZE}};
        VkWriteDescriptorSet wr[2]{};
        for (uint32_t k = 0; k < 2u; ++k)
        {
            wr[k].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            wr[k].dstSet = set;
            wr[k].dstBinding = k;
            wr[k].descriptorCount = 1u;
            wr[k].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            wr[k].pBufferInfo = &bi[k];
        }
        vkUpdateDescriptorSets(g.device, 2u, wr, 0u, nullptr);
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pli.setLayoutCount = 1u;
        pli.pSetLayouts = &setLayout;
        vkCreatePipelineLayout(g.device, &pli, nullptr, &layout);
        const VkShaderModule m = Module(g.device, Compile(glsl.c_str(), shaderc_compute_shader));
        VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, m, "main", nullptr};
        cpi.layout = layout;
        vkCreateComputePipelines(g.device, VK_NULL_HANDLE, 1u, &cpi, nullptr, &pipeline);
        vkDestroyShaderModule(g.device, m, nullptr);
    }
    ~Culler()
    {
        vkDeviceWaitIdle(gpu.device);
        vkDestroyPipeline(gpu.device, pipeline, nullptr);
        vkDestroyPipelineLayout(gpu.device, layout, nullptr);
        vkDestroyDescriptorPool(gpu.device, pool, nullptr);
        vkDestroyDescriptorSetLayout(gpu.device, setLayout, nullptr);
    }
    Culler(const Culler&) = delete;
    Culler& operator=(const Culler&) = delete;
};

void Barrier(VkCommandBuffer cb, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage,
             VkAccessFlags2 dstAccess)
{
    VkMemoryBarrier2 b{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    b.srcStageMask = srcStage;
    b.srcAccessMask = srcAccess;
    b.dstStageMask = dstStage;
    b.dstAccessMask = dstAccess;
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.memoryBarrierCount = 1u;
    d.pMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cb, &d);
}

// The 8 x 8 grid as drawn, as the picture shows it: row 0 first, at the top, where Vulkan's y is -1. # where the
// object's colour has pixels, . where it has none.
void PrintGrid(const std::vector<uint32_t>& pixels)
{
    for (int row = 0; row < 8; ++row)
    {
        std::string line = "      ";
        for (int col = 0; col < 8; ++col) line += pixels[1u + uint32_t(row * 8 + col)] > 0u ? " #" : " .";
        std::printf("%s\n", line.c_str());
    }
}

const VkBufferUsageFlags kUsage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

// frames frames of: the count filled with 0, a barrier, the culling dispatch, a barrier, then in the rendering one
// vkCmdDrawIndirectCount of at most 64; each as Way says. The count printed after each frame, the picture after the
// last unless sync is set, with the slots' objects when asked.
void Frames(const Way& w, int frames = 1, bool sync = false, bool slots = false)
{
    const size_t mark = g_ids.size();
    {
        Gpu gpu(w.multi, true, sync);
        Target t(gpu, VK_SAMPLE_COUNT_1_BIT);
        Buf commands(gpu, 64u * 16u, kUsage), count(gpu, 4u, kUsage);
        std::memset(commands.data, 0, 64u * 16u);
        std::memset(count.data, 0, 4u);
        Culler culler(gpu, Cull(w), commands.buffer, count.buffer);
        std::vector<uint32_t> px;
        std::string counts;
        for (int f = 0; f < frames; ++f)
        {
            px = t.Run(
                [&](VkCommandBuffer cb) {
                    if (w.fill && !w.fillAfter) vkCmdFillBuffer(cb, count.buffer, 0u, 4u, 0u);
                    if (w.before)
                        Barrier(cb, w.clear ? VK_PIPELINE_STAGE_2_CLEAR_BIT : VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
                    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, culler.pipeline);
                    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, culler.layout, 0u, 1u, &culler.set, 0u, nullptr);
                    vkCmdDispatch(cb, 1u, 1u, 1u);
                    if (w.fill && w.fillAfter) vkCmdFillBuffer(cb, count.buffer, 0u, 4u, 0u);
                    if (w.after)
                        Barrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT, VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT);
                },
                [&](VkCommandBuffer cb) { vkCmdDrawIndirectCount(cb, commands.buffer, 0u, count.buffer, 0u, 64u, 16u); });
            counts += std::string(f ? ", " : "") + std::to_string(static_cast<const uint32_t*>(count.data)[0]);
        }
        uint32_t drawn = 0u;
        for (uint32_t id = 1; id <= 64u; ++id) drawn += px[id] > 0u ? 1u : 0u;
        std::printf("    the count after each frame: %s; objects drawn: %u\n", counts.c_str(), drawn);
        if (slots)
        {
            const uint32_t* c = static_cast<const uint32_t*>(commands.data);
            std::string s;
            for (uint32_t k = 0; k < 8u; ++k) s += " " + std::to_string(c[4u * k + 3u]);
            std::printf("    firstInstance in slots 0 to 7:%s\n", s.c_str());
        }
        if (!sync && w.multi) PrintGrid(px);
        else SayPicture(px);   // where the grid is not printed: whether the picture has case 1's objects
    }
    Said(mark);
}
} // namespace

int main()
{
    std::printf("64 objects of radius 0.15 on an 8 x 8 grid, the region -0.5 to 0.5; # drawn, . not:\n");
    Case("1. kept when the bounds touch the region:", [] { Frames(Way{}, 1, false, true); }, 60u);
    Case("2. kept when the centre is in the region:", [] { Way w; w.keep = 1; Frames(w); }, 60u);
    Case("3. kept when the centre is in the region grown by the radius:", [] { Way w; w.keep = 2; Frames(w); }, 60u);
    Case("4. as 1, firstInstance the slot instead of the object:", [] { Way w; w.slot = true; Frames(w, 1, false, true); }, 60u);
    Case("5. as 1, three frames, the count never filled with 0:", [] { Way w; w.fill = false; w.before = false; Frames(w, 3); }, 60u);
    Case("6. as 1, synchronization validation on:", [] { Frames(Way{}, 1, true); }, 120u);
    Case("7. as 6, no barrier from the shader to the indirect read:", [] { Way w; w.after = false; Frames(w, 1, true); }, 120u);
    Case("8. as 6, no barrier from the fill to the shader:", [] { Way w; w.before = false; Frames(w, 1, true); }, 120u);
    Case("9. as 6, that barrier's source stage CLEAR instead of ALL_TRANSFER:", [] { Way w; w.clear = true; Frames(w, 1, true); }, 120u);
    Case("10. as 7, the commands' binding without writeonly:", [] { Way w; w.after = false; w.writeonly = false; Frames(w, 1, true); }, 120u);
    Case("11. as 6, the fill recorded after the dispatch, the barriers where they were:", [] { Way w; w.fillAfter = true; Frames(w, 1, true); }, 120u);
    Case("12. as 1, the device made without multiDrawIndirect enabled:", [] { Way w; w.multi = false; Frames(w); }, 60u);
    Case("13. as 1, every object a slot, the culled ones written with instanceCount 0:", [] { Way w; w.zero = true; Frames(w); }, 60u);
    return 0;
}
