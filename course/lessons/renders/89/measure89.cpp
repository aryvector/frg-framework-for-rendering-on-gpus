// Lesson 89's measurements, in plain Vulkan with VK_EXT_mesh_shader and the validation layer: the device's mesh
// limits; five meshlets drawn by a 3 x 2 launch, with and without the early exit; and the rules of a mesh pipeline and
// its launch, broken one at a time: a vertex stage beside it, vertex input state, push constants for the wrong stage,
// LocalSizeId without maintenance4, outputs past the limits, a launch past the group limit.
// The callback returns VK_FALSE, so a call the layer reports goes on to the driver; STOP=1 makes it return VK_TRUE, as
// the tests' callback does, and the layer then stops the call it reported.
#include <vulkan/vulkan.h>
#include <shaderc/shaderc.h>

#include <dlfcn.h>
#include <sys/wait.h>
#include <ucontext.h>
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
const bool g_stop = std::getenv("STOP") != nullptr;              // STOP=1: the callback returns VK_TRUE, as the tests' does
bool g_layer = true;                                             // the validation layer on; case 4 runs once without
std::vector<std::string> g_ids;                                  // the layer's errors in this process, in order
std::vector<std::pair<std::string, std::string>> g_words;        // each VUID once, with the specification's words
size_t g_from = 0u;                                              // where the errors of the write being checked begin
const char* g_call = nullptr;                                    // the Vulkan call being made, for a crash inside it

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
            if (key.size() > 70u) std::printf("    the layer:\n      %s\n", key.c_str());
            else std::printf("    the layer: %s\n", key.c_str());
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
        case VK_ERROR_VALIDATION_FAILED_EXT: return "VK_ERROR_VALIDATION_FAILED_EXT";
        default: return "another VkResult";
    }
}


// A device with mesh shaders (task shaders too), dynamic rendering and synchronization2; maintenance4 when asked.
struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};
    PFN_vkCmdDrawMeshTasksEXT draw{};
    explicit Gpu(bool maintenance4 = true)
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
        VkPhysicalDeviceMeshShaderFeaturesEXT mesh{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT};
        mesh.meshShader = VK_TRUE;
        mesh.taskShader = VK_TRUE;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, &mesh};
        v13.synchronization2 = VK_TRUE;
        v13.dynamicRendering = VK_TRUE;
        v13.maintenance4 = maintenance4 ? VK_TRUE : VK_FALSE;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &v13};
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        const char* meshExt = VK_EXT_MESH_SHADER_EXTENSION_NAME;
        di.enabledExtensionCount = 1u;
        di.ppEnabledExtensionNames = &meshExt;
        if (vkCreateDevice(physical, &di, nullptr, &device) != VK_SUCCESS) std::exit(1);
        vkGetDeviceQueue(device, 0u, 0u, &queue);
        draw = reinterpret_cast<PFN_vkCmdDrawMeshTasksEXT>(vkGetDeviceProcAddr(device, "vkCmdDrawMeshTasksEXT"));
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

// A crash in a child: which call of ours it was inside, and in which library the faulting instruction is.
void OnFault(int sig, siginfo_t*, void* context)
{
    const auto* uc = static_cast<const ucontext_t*>(context);
    void* ip = reinterpret_cast<void*>(uc->uc_mcontext.gregs[REG_RIP]);
    Dl_info info{};
    const char* lib = "an unknown place";
    if (dladdr(ip, &info) != 0 && info.dli_fname != nullptr)
        lib = std::strrchr(info.dli_fname, '/') ? std::strrchr(info.dli_fname, '/') + 1 : info.dli_fname;
    std::fflush(stdout);
    char line[200];
    const int n = std::snprintf(line, sizeof line, "    signal %d inside %s; the fault in %s\n", sig,
                                g_call ? g_call : "none of our calls", lib);
    if (n > 0) (void)!write(1, line, size_t(n));
    signal(sig, SIG_DFL);
    raise(sig);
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
        struct sigaction fault{};
        fault.sa_sigaction = OnFault;
        fault.sa_flags = SA_SIGINFO;
        sigaction(SIGSEGV, &fault, nullptr);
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


// GLSL to SPIR-V for a Vulkan version: 13 or 12.
std::vector<uint32_t> Compile(const std::string& glsl, shaderc_shader_kind kind, int vulkan = 13, bool* ok = nullptr)
{
    shaderc_compiler_t c = shaderc_compiler_initialize();
    shaderc_compile_options_t o = shaderc_compile_options_initialize();
    shaderc_compile_options_set_target_env(o, shaderc_target_env_vulkan, vulkan == 13 ? shaderc_env_version_vulkan_1_3 : shaderc_env_version_vulkan_1_2);
    shaderc_compilation_result_t r = shaderc_compile_into_spv(c, glsl.c_str(), glsl.size(), kind, "s.glsl", "main", o);
    std::vector<uint32_t> words;
    const bool good = shaderc_result_get_compilation_status(r) == shaderc_compilation_status_success;
    if (!good)
    {
        std::string e = shaderc_result_get_error_message(r);
        while (!e.empty() && e.back() == '\n') e.pop_back();
        const size_t nl = e.find('\n');
        std::string first = nl == std::string::npos ? e : e.substr(0, nl);
        const size_t error = first.find("error: ");
        if (error != std::string::npos) first = first.substr(error + 7u);
        std::printf("    the compiler:\n");
        std::string line;
        size_t pos = 0u;
        while (pos < first.size())   // wrapped at 80 columns
        {
            size_t space = first.find(' ', pos);
            if (space == std::string::npos) space = first.size();
            const std::string word = first.substr(pos, space - pos);
            if (!line.empty() && 6u + line.size() + 1u + word.size() > 80u) { std::printf("      %s\n", line.c_str()); line.clear(); }
            line += (line.empty() ? "" : " ") + word;
            pos = space + 1u;
        }
        if (!line.empty()) std::printf("      %s\n", line.c_str());
    }
    else
    {
        const auto* w = reinterpret_cast<const uint32_t*>(shaderc_result_get_bytes(r));
        words.assign(w, w + shaderc_result_get_length(r) / 4u);
    }
    if (ok) *ok = good;
    shaderc_result_release(r);
    shaderc_compile_options_release(o);
    shaderc_compiler_release(c);
    return words;
}

VkShaderModule Module(VkDevice d, const std::vector<uint32_t>& w)
{
    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = w.size() * 4u;
    ci.pCode = w.data();
    VkShaderModule m{};
    const VkResult r = vkCreateShaderModule(d, &ci, nullptr, &m);
    if (r != VK_SUCCESS) std::printf("    vkCreateShaderModule: %s\n", Name(r));
    return m;
}

// Meshlet id, from the group's place in the launch; a quad in cell id of a 3 x 2 grid of a 96 x 64 target, its red
// id + 1. EXIT: the early exit for a group past kMeshlets. OUTPUTS: extra per-vertex vec4 outputs.
std::string MeshGlsl(bool exit, uint32_t maxVertices = 4u, uint32_t extraOutputs = 0u, bool push = false)
{
    std::string s = "#version 460\n#extension GL_EXT_mesh_shader : require\nlayout(local_size_x = 1) in;\n"
                    "layout(triangles, max_vertices = " + std::to_string(maxVertices) + ", max_primitives = 2) out;\n"
                    "layout(location = 0) flat out uint vMeshlet[];\n";
    if (extraOutputs) s += "layout(location = 1) out vec4 extra[][" + std::to_string(extraOutputs) + "];\n";
    if (push) s += "layout(push_constant) uniform PC { float scale; } pc;\n";
    s += "const uint kMeshlets = 5u;\nvoid main()\n{\n"
         "    const uint id = gl_WorkGroupID.x + gl_WorkGroupID.y * gl_NumWorkGroups.x;\n";
    if (exit) s += "    if (id >= kMeshlets) { SetMeshOutputsEXT(0u, 0u); return; }\n";
    s += "    SetMeshOutputsEXT(4u, 2u);\n"
         "    const vec2 lo = vec2(-1.0) + vec2(float(id % 3u) * (2.0 / 3.0), float(id / 3u)) + vec2(0.1);\n"
         "    const vec2 hi = lo + vec2(2.0 / 3.0, 1.0) - vec2(0.2);\n";
    if (push) s += "    const float k = pc.scale;\n"; else s += "    const float k = 1.0;\n";
    s += "    gl_MeshVerticesEXT[0].gl_Position = vec4(lo.x, lo.y, 0.5, k);\n"
         "    gl_MeshVerticesEXT[1].gl_Position = vec4(hi.x, lo.y, 0.5, k);\n"
         "    gl_MeshVerticesEXT[2].gl_Position = vec4(hi.x, hi.y, 0.5, k);\n"
         "    gl_MeshVerticesEXT[3].gl_Position = vec4(lo.x, hi.y, 0.5, k);\n"
         "    for (uint v = 0u; v < 4u; ++v) vMeshlet[v] = id;\n";
    if (extraOutputs) s += "    for (uint v = 0u; v < 4u; ++v) for (uint e = 0u; e < " + std::to_string(extraOutputs) + "u; ++e) extra[v][e] = vec4(0.0);\n";
    s += "    gl_PrimitiveTriangleIndicesEXT[0] = uvec3(0u, 1u, 2u);\n"
         "    gl_PrimitiveTriangleIndicesEXT[1] = uvec3(0u, 2u, 3u);\n}\n";
    return s;
}

const char* kFrag = R"(#version 460
layout(location = 0) flat in uint vMeshlet;
layout(location = 0) out vec4 colour;
void main() { colour = vec4(float(vMeshlet + 1u) / 255.0, 0.0, 0.0, 1.0); }
)";
const char* kVert = R"(#version 460
void main() { gl_Position = vec4(0.0, 0.0, 0.5, 1.0); }
)";

// What a pipeline is made with.
struct Make
{
    std::vector<uint32_t> mesh;
    bool vertexStage = false, vertexInput = false, pushVertexOnly = false, pushMesh = false, taskNoMesh = false;
    bool markCalls = false;   // say where the layer spoke: at the shader modules or at the pipeline
};

// The pipeline, or VK_NULL_HANDLE; its vkCreateGraphicsPipelines result printed when not VK_SUCCESS.
VkPipeline MakePipeline(const Gpu& gpu, const Make& m, VkPipelineLayout& layout)
{
    VkPushConstantRange range{m.pushVertexOnly ? VkShaderStageFlags(VK_SHADER_STAGE_VERTEX_BIT) : VkShaderStageFlags(VK_SHADER_STAGE_MESH_BIT_EXT), 0u, 4u};
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    if (m.pushVertexOnly || m.pushMesh) { pli.pushConstantRangeCount = 1u; pli.pPushConstantRanges = &range; }
    vkCreatePipelineLayout(gpu.device, &pli, nullptr, &layout);
    const VkShaderModule ms = Module(gpu.device, m.mesh);
    const VkShaderModule fs = Module(gpu.device, Compile(kFrag, shaderc_fragment_shader));
    const VkShaderModule vs = Module(gpu.device, Compile(kVert, shaderc_vertex_shader));
    VkShaderModule ts = VK_NULL_HANDLE;
    if (m.markCalls)
        std::printf("    vkCreateShaderModule, three times: the layer said %s\n", g_ids.size() == g_from ? "nothing" : "something");
    std::vector<VkPipelineShaderStageCreateInfo> stages = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_MESH_BIT_EXT, ms, "main", nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr}};
    if (m.taskNoMesh)
    {
        const char* task = "#version 460\n#extension GL_EXT_mesh_shader : require\nlayout(local_size_x = 1) in;\n"
                           "void main() { EmitMeshTasksEXT(0u, 0u, 0u); }\n";
        stages[0].stage = VK_SHADER_STAGE_TASK_BIT_EXT;
        stages[0].module = ts = Module(gpu.device, Compile(task, shaderc_task_shader));
    }
    if (m.vertexStage) stages.push_back({VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr});
    VkPipelineVertexInputStateCreateInfo vin{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = VK_PRIMITIVE_TOPOLOGY_POINT_LIST;   // nothing a mesh pipeline could use
    VkViewport vp{0.0f, 0.0f, 96.0f, 64.0f, 0.0f, 1.0f};
    VkRect2D sc{{0, 0}, {96u, 64u}};
    VkPipelineViewportStateCreateInfo vps{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vps.viewportCount = 1u;
    vps.pViewports = &vp;
    vps.scissorCount = 1u;
    vps.pScissors = &sc;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = VK_CULL_MODE_NONE;
    rs.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo msi{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    msi.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState cba{};
    cba.colorWriteMask = 0xFu;
    VkPipelineColorBlendStateCreateInfo cb{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cb.attachmentCount = 1u;
    cb.pAttachments = &cba;
    const VkFormat format = VK_FORMAT_R8G8B8A8_UNORM;
    VkPipelineRenderingCreateInfo ri{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    ri.colorAttachmentCount = 1u;
    ri.pColorAttachmentFormats = &format;
    VkGraphicsPipelineCreateInfo gp{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &ri};
    gp.stageCount = uint32_t(stages.size());
    gp.pStages = stages.data();
    gp.pVertexInputState = m.vertexInput ? &vin : nullptr;
    gp.pInputAssemblyState = m.vertexInput ? &ia : nullptr;
    gp.pViewportState = &vps;
    gp.pRasterizationState = &rs;
    gp.pMultisampleState = &msi;
    gp.pColorBlendState = &cb;
    gp.layout = layout;
    VkPipeline p{};
    if (m.markCalls) std::printf("    vkCreateGraphicsPipelines:\n");
    std::fflush(stdout);
    g_call = "vkCreateGraphicsPipelines";
    const VkResult r = vkCreateGraphicsPipelines(gpu.device, VK_NULL_HANDLE, 1u, &gp, nullptr, &p);
    g_call = nullptr;
    if (r != VK_SUCCESS) std::printf("    vkCreateGraphicsPipelines: %s\n", Name(r));
    vkDestroyShaderModule(gpu.device, ms, nullptr);
    vkDestroyShaderModule(gpu.device, fs, nullptr);
    vkDestroyShaderModule(gpu.device, vs, nullptr);
    if (ts != VK_NULL_HANDLE) vkDestroyShaderModule(gpu.device, ts, nullptr);
    return r == VK_SUCCESS ? p : VK_NULL_HANDLE;
}

// A 96 x 64 target: the pipeline bound, push constants when the layout has them, one vkCmdDrawMeshTasksEXT(x, y, 1);
// the pixels of each red 1 to 8 returned (index 0 unused).
std::vector<uint32_t> Draw(const Gpu& gpu, VkPipeline pipeline, VkPipelineLayout layout, uint32_t x, uint32_t y, bool push)
{
    VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ii.imageType = VK_IMAGE_TYPE_2D;
    ii.format = VK_FORMAT_R8G8B8A8_UNORM;
    ii.extent = {96u, 64u, 1u};
    ii.mipLevels = ii.arrayLayers = 1u;
    ii.samples = VK_SAMPLE_COUNT_1_BIT;
    ii.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    VkImage image{};
    vkCreateImage(gpu.device, &ii, nullptr, &image);
    VkMemoryRequirements r;
    vkGetImageMemoryRequirements(gpu.device, image, &r);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = r.size;
    ai.memoryTypeIndex = TypeFor(gpu, r.memoryTypeBits, 0u);
    VkDeviceMemory im{};
    vkAllocateMemory(gpu.device, &ai, nullptr, &im);
    vkBindImageMemory(gpu.device, image, im, 0u);
    VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    vi.image = image;
    vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vi.format = ii.format;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    VkImageView view{};
    vkCreateImageView(gpu.device, &vi, nullptr, &view);
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.size = 96u * 64u * 4u;
    bi.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    VkBuffer readback{};
    vkCreateBuffer(gpu.device, &bi, nullptr, &readback);
    vkGetBufferMemoryRequirements(gpu.device, readback, &r);
    ai.allocationSize = r.size;
    ai.memoryTypeIndex = TypeFor(gpu, r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VkDeviceMemory rm{};
    vkAllocateMemory(gpu.device, &ai, nullptr, &rm);
    vkBindBufferMemory(gpu.device, readback, rm, 0u);
    VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    VkCommandPool pool{};
    vkCreateCommandPool(gpu.device, &pci, nullptr, &pool);
    VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cai.commandPool = pool;
    cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cai.commandBufferCount = 1u;
    VkCommandBuffer cb{};
    vkAllocateCommandBuffers(gpu.device, &cai, &cb);
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    vkBeginCommandBuffer(cb, &begin);
    VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    b.srcStageMask = VK_PIPELINE_STAGE_2_NONE;
    b.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    b.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    b.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = image;
    b.subresourceRange = vi.subresourceRange;
    VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dep.imageMemoryBarrierCount = 1u;
    dep.pImageMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cb, &dep);
    VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    ca.imageView = view;
    ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo rinfo{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rinfo.renderArea = {{0, 0}, {96u, 64u}};
    rinfo.layerCount = 1u;
    rinfo.colorAttachmentCount = 1u;
    rinfo.pColorAttachments = &ca;
    vkCmdBeginRendering(cb, &rinfo);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    const float one = 1.0f;
    if (push) vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_MESH_BIT_EXT, 0u, 4u, &one);
    gpu.draw(cb, x, y, 1u);
    vkCmdEndRendering(cb);
    b.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
    b.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
    b.dstStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
    b.dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
    b.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    vkCmdPipelineBarrier2(cb, &dep);
    VkBufferImageCopy region{};
    region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    region.imageExtent = {96u, 64u, 1u};
    vkCmdCopyImageToBuffer(cb, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback, 1u, &region);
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
    std::vector<uint32_t> px(9u, 0u);
    const auto* t = static_cast<const uint8_t*>(p);
    for (uint32_t i = 0; i < 96u * 64u; ++i)
        if (t[4u * i] >= 1u && t[4u * i] <= 8u) ++px[t[4u * i]];
    vkUnmapMemory(gpu.device, rm);
    vkDestroyCommandPool(gpu.device, pool, nullptr);
    vkDestroyBuffer(gpu.device, readback, nullptr);
    vkFreeMemory(gpu.device, rm, nullptr);
    vkDestroyImageView(gpu.device, view, nullptr);
    vkDestroyImage(gpu.device, image, nullptr);
    vkFreeMemory(gpu.device, im, nullptr);
    return px;
}

std::string Drawn(const std::vector<uint32_t>& px)
{
    std::string s;
    uint32_t n = 0u;
    for (uint32_t id = 1; id <= 8u; ++id)
        if (px[id]) { s += " " + std::to_string(id - 1u) + ":" + std::to_string(px[id]); ++n; }
    return "    " + std::to_string(n) + " meshlets drawn, meshlet:pixels" + s;
}

// A pipeline made as m says, then drawn with a launch of x by y, when it was made.
void Try(const Make& m, uint32_t x = 3u, uint32_t y = 2u, bool maintenance4 = true)
{
    const size_t mark = g_ids.size();
    g_from = mark;
    {
        Gpu gpu(maintenance4);
        VkPipelineLayout layout{};
        const VkPipeline p = MakePipeline(gpu, m, layout);
        if (p != VK_NULL_HANDLE)
        {
            std::printf("%s\n", Drawn(Draw(gpu, p, layout, x, y, m.pushMesh || m.pushVertexOnly)).c_str());
            vkDestroyPipeline(gpu.device, p, nullptr);
        }
        vkDestroyPipelineLayout(gpu.device, layout, nullptr);
    }
    Said(mark);
}

// How the SPIR-V declares its workgroup size: OpExecutionModeId LocalSizeId (opcode 331, mode 38), or
// OpExecutionMode LocalSize (opcode 16, mode 17).
const char* SizeMode(const std::vector<uint32_t>& w)
{
    for (size_t i = 5u; i < w.size();)
    {
        const uint32_t count = w[i] >> 16u, op = w[i] & 0xFFFFu;
        if (count == 0u || i + count > w.size()) return "a malformed stream";
        if (op == 331u && count >= 3u && w[i + 2u] == 38u) return "LocalSizeId";
        if (op == 16u && count >= 3u && w[i + 2u] == 17u) return "LocalSize";
        i += count;
    }
    return "neither";
}

void Limits()
{
    Gpu gpu;
    VkPhysicalDeviceMeshShaderPropertiesEXT p{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_PROPERTIES_EXT};
    VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &p};
    vkGetPhysicalDeviceProperties2(gpu.physical, &p2);
    std::printf("    maxMeshOutputVertices %u, maxMeshOutputPrimitives %u\n", p.maxMeshOutputVertices, p.maxMeshOutputPrimitives);
    std::printf("    maxMeshOutputMemorySize %u, maxMeshOutputComponents %u\n", p.maxMeshOutputMemorySize,
                p.maxMeshOutputComponents);
    std::printf("    meshOutputPerVertexGranularity %u, meshOutputPerPrimitiveGranularity %u\n", p.meshOutputPerVertexGranularity,
                p.meshOutputPerPrimitiveGranularity);
    std::printf("    maxMeshWorkGroupCount %u %u %u, maxMeshWorkGroupTotalCount %u\n", p.maxMeshWorkGroupCount[0],
                p.maxMeshWorkGroupCount[1], p.maxMeshWorkGroupCount[2], p.maxMeshWorkGroupTotalCount);
    std::printf("    maxTaskWorkGroupCount %u %u %u, maxTaskWorkGroupTotalCount %u\n", p.maxTaskWorkGroupCount[0],
                p.maxTaskWorkGroupCount[1], p.maxTaskWorkGroupCount[2], p.maxTaskWorkGroupTotalCount);
    VkPhysicalDeviceMeshShaderFeaturesEXT f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT};
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &f};
    vkGetPhysicalDeviceFeatures2(gpu.physical, &f2);
    std::printf("    features: meshShader %s, taskShader %s\n", f.meshShader ? "yes" : "no", f.taskShader ? "yes" : "no");
}
} // namespace

int main()
{
    Case("1. the course's GPU's mesh and task limits, and its features:", [] { Limits(); });
    std::printf("five meshlets, a group each, a quad each on a 3 x 2 grid; id x + y * the launch's x:\n");
    Case("2. a launch of 3 x 2, the early exit for a group past meshlet 4:", [] { Make m; m.mesh = Compile(MeshGlsl(true), shaderc_mesh_shader); Try(m); }, 60u);
    Case("3. the same, no early exit:", [] { Make m; m.mesh = Compile(MeshGlsl(false), shaderc_mesh_shader); Try(m); }, 60u);
    Case("4. a launch of 5 x 1:", [] { Make m; m.mesh = Compile(MeshGlsl(true), shaderc_mesh_shader); Try(m, 5u, 1u); }, 60u);
    std::printf("the rules, broken one at a time:\n");
    Case("5. a vertex stage beside the mesh shader:", [] { Make m; m.mesh = Compile(MeshGlsl(true), shaderc_mesh_shader); m.vertexStage = true; Try(m); }, 60u);
    Case("6. a task shader and a fragment shader, no mesh shader:", [] {
        Make m; m.mesh = Compile(MeshGlsl(true), shaderc_mesh_shader); m.taskNoMesh = true; Try(m); }, 60u);
    Case("7. vertex input and input assembly state given:", [] { Make m; m.mesh = Compile(MeshGlsl(true), shaderc_mesh_shader); m.vertexInput = true; Try(m); }, 60u);
    Case("8. push constants read by the mesh shader, the range for VERTEX:", [] {
        Make m; m.mesh = Compile(MeshGlsl(true, 4u, 0u, true), shaderc_mesh_shader); m.pushVertexOnly = true; Try(m); }, 60u);
    Case("9. the same, the range for MESH:", [] {
        Make m; m.mesh = Compile(MeshGlsl(true, 4u, 0u, true), shaderc_mesh_shader); m.pushMesh = true; Try(m); }, 60u);
    Case("10. a mesh, a task and a compute shader, each compiled for Vulkan 1.3 and 1.2:", [] {
        const std::string task = "#version 460\n#extension GL_EXT_mesh_shader : require\nlayout(local_size_x = 1) in;\n"
                                 "void main() { EmitMeshTasksEXT(1u, 1u, 1u); }\n";
        const std::string compute = "#version 460\nlayout(local_size_x = 1) in;\nvoid main() {}\n";
        const std::pair<const char*, std::pair<std::string, shaderc_shader_kind>> kinds[3] = {
            {"mesh", {MeshGlsl(true), shaderc_mesh_shader}}, {"task", {task, shaderc_task_shader}},
            {"compute", {compute, shaderc_compute_shader}}};
        for (const auto& [name, src] : kinds)
            std::printf("    %s: 1.3 %s; 1.2 %s\n", name, SizeMode(Compile(src.first, src.second, 13)),
                        SizeMode(Compile(src.first, src.second, 12))); });
    Case("11. compiled for 1.3, on a device made without maintenance4:", [] {
        Make m; m.mesh = Compile(MeshGlsl(true), shaderc_mesh_shader, 13); m.markCalls = true; Try(m, 3u, 2u, false); }, 60u);
    Case("12. compiled for 1.2, on a device made without maintenance4:", [] {
        Make m; m.mesh = Compile(MeshGlsl(true), shaderc_mesh_shader, 12); Try(m, 3u, 2u, false); }, 60u);
    Case("13. max_vertices 257, past maxMeshOutputVertices:", [] {
        bool ok = false; Make m; m.mesh = Compile(MeshGlsl(true, 257u), shaderc_mesh_shader, 13, &ok); if (ok) Try(m); }, 60u);
    Case("14. max_vertices 256 (4 written), each vertex with 31 vec4s more: over 128 KB, past maxMeshOutputMemorySize:", [] {
        // Mesh Shader Output's formula counts 4 scalars for each location, 4 bytes each, for every vertex of max_vertices.
        const uint32_t vertices = 256u, locations = 1u + 31u;   // vMeshlet, and the 31 vec4s
        std::printf("    by the specification's formula, its own outputs alone, before gl_Position:\n"
                    "      max_vertices %u x %u locations x 4 scalars x 4 bytes = %u bytes\n", vertices, locations,
                    vertices * locations * 4u * 4u);
        bool ok = false; Make m; m.mesh = Compile(MeshGlsl(true, 256u, 31u), shaderc_mesh_shader, 13, &ok); if (ok) Try(m); }, 120u);
    Case("15. a launch of 65537 x 1, past maxMeshWorkGroupCount:", [] { Make m; m.mesh = Compile(MeshGlsl(true), shaderc_mesh_shader); Try(m, 65537u, 1u); }, 120u);
    return 0;
}
