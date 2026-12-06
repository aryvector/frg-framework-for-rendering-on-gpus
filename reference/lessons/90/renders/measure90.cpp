// Lesson 90's measurements, in plain Vulkan with VK_EXT_mesh_shader and the validation layer: sixteen meshlets on a
// 4 x 4 grid, one task workgroup of 16 that keeps those whose bounds reach the region -0.5 to 0.5, writes their numbers
// into its payload and launches one mesh workgroup for each; then the task and mesh shaders wrong one way at a time.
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
    vkCreateShaderModule(d, &ci, nullptr, &m);
    return m;
}


// The task shader: invocation i tests meshlet i; a survivor takes a slot with atomicAdd and writes its number there.
// WHAT: 0 right; 1 emits 16, not the count; 2 no barrier before the emit; 3 no barrier after the count is set to 0;
// 4 the count set to 0 by every invocation, no barrier after; 5 the count set to 0 by every invocation, the barrier
// after it kept.
std::string TaskGlsl(int what)
{
    std::string s = R"(#version 460
#extension GL_EXT_mesh_shader : require
layout(local_size_x = 16) in;
struct Payload { uint meshlets[16]; };
taskPayloadSharedEXT Payload payload;
shared uint survivors;
vec2 MeshletCentre(uint i) { return vec2(-0.75 + 0.5 * float(i % 4u), -0.75 + 0.5 * float(i / 4u)); }
void main()
{
    const uint i = gl_LocalInvocationIndex;
)";
    s += what == 4 || what == 5 ? "    survivors = 0u;\n" : "    if (i == 0u) survivors = 0u;\n";
    if (what != 3 && what != 4) s += "    barrier();\n";
    s += R"(    const vec2 c = MeshletCentre(i);
    if (distance(c, clamp(c, vec2(-0.5), vec2(0.5))) <= 0.2) payload.meshlets[atomicAdd(survivors, 1u)] = i;
)";
    if (what != 2) s += "    barrier();\n";
    s += what == 1 ? "    EmitMeshTasksEXT(16u, 1u, 1u);\n}\n" : "    EmitMeshTasksEXT(survivors, 1u, 1u);\n}\n";
    return s;
}

// The mesh shader: the meshlet in its payload slot (or, SLOT, the slot itself), a quad inset in its cell, red id + 1.
std::string MeshGlsl(bool slot)
{
    return std::string(R"(#version 460
#extension GL_EXT_mesh_shader : require
layout(local_size_x = 1) in;
layout(triangles, max_vertices = 4, max_primitives = 2) out;
struct Payload { uint meshlets[16]; };
taskPayloadSharedEXT Payload payload;
layout(location = 0) flat out uint vMeshlet[];
void main()
{
    const uint id = )") + (slot ? "gl_WorkGroupID.x" : "payload.meshlets[gl_WorkGroupID.x]") + R"(;
    SetMeshOutputsEXT(4u, 2u);
    const vec2 lo = vec2(-1.0) + vec2(float(id % 4u), float(id / 4u)) * 0.5 + 0.08;
    const vec2 hi = lo + 0.5 - 0.16;
    gl_MeshVerticesEXT[0].gl_Position = vec4(lo.x, lo.y, 0.5, 1.0);
    gl_MeshVerticesEXT[1].gl_Position = vec4(hi.x, lo.y, 0.5, 1.0);
    gl_MeshVerticesEXT[2].gl_Position = vec4(hi.x, hi.y, 0.5, 1.0);
    gl_MeshVerticesEXT[3].gl_Position = vec4(lo.x, hi.y, 0.5, 1.0);
    for (uint v = 0u; v < 4u; ++v) vMeshlet[v] = id;
    gl_PrimitiveTriangleIndicesEXT[0] = uvec3(0u, 1u, 2u);
    gl_PrimitiveTriangleIndicesEXT[1] = uvec3(0u, 2u, 3u);
}
)";
}

const char* kFrag = R"(#version 460
layout(location = 0) flat in uint vMeshlet;
layout(location = 0) out vec4 colour;
void main() { colour = vec4(float(vMeshlet + 1u) / 255.0, 0.0, 0.0, 1.0); }
)";

VkPipeline MakePipeline(const Gpu& gpu, const std::vector<uint32_t>& task, const std::vector<uint32_t>& mesh, VkPipelineLayout& layout)
{
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    vkCreatePipelineLayout(gpu.device, &pli, nullptr, &layout);
    const VkShaderModule ts = Module(gpu.device, task), ms = Module(gpu.device, mesh);
    const VkShaderModule fs = Module(gpu.device, Compile(kFrag, shaderc_fragment_shader));
    const VkPipelineShaderStageCreateInfo stages[3] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_TASK_BIT_EXT, ts, "main", nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_MESH_BIT_EXT, ms, "main", nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr}};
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
    gp.stageCount = 3u;
    gp.pStages = stages;
    gp.pViewportState = &vps;
    gp.pRasterizationState = &rs;
    gp.pMultisampleState = &msi;
    gp.pColorBlendState = &cb;
    gp.layout = layout;
    VkPipeline p{};
    const VkResult r = vkCreateGraphicsPipelines(gpu.device, VK_NULL_HANDLE, 1u, &gp, nullptr, &p);
    if (r != VK_SUCCESS) std::printf("    vkCreateGraphicsPipelines: %s\n", Name(r));
    vkDestroyShaderModule(gpu.device, ts, nullptr);
    vkDestroyShaderModule(gpu.device, ms, nullptr);
    vkDestroyShaderModule(gpu.device, fs, nullptr);
    return r == VK_SUCCESS ? p : VK_NULL_HANDLE;
}

// A 96 x 64 target: the pipeline bound, push constants when the layout has them, one vkCmdDrawMeshTasksEXT(x, y, 1);
// the pixels of each red 1 to 16 returned (index 0 unused).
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
    (void)layout;
    (void)push;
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
    std::vector<uint32_t> px(17u, 0u);
    const auto* t = static_cast<const uint8_t*>(p);
    for (uint32_t i = 0; i < 96u * 64u; ++i)
        if (t[4u * i] >= 1u && t[4u * i] <= 16u) ++px[t[4u * i]];
    vkUnmapMemory(gpu.device, rm);
    vkDestroyCommandPool(gpu.device, pool, nullptr);
    vkDestroyBuffer(gpu.device, readback, nullptr);
    vkFreeMemory(gpu.device, rm, nullptr);
    vkDestroyImageView(gpu.device, view, nullptr);
    vkDestroyImage(gpu.device, image, nullptr);
    vkFreeMemory(gpu.device, im, nullptr);
    return px;
}


// Which meshlets were drawn, and the pixels of each.
std::string Drawn(const std::vector<uint32_t>& px)
{
    std::string s;
    for (uint32_t id = 1; id <= 16u; ++id)
        if (px[id]) s += " " + std::to_string(id - 1u) + ":" + std::to_string(px[id]);
    return "    drawn, meshlet:pixels" + (s.empty() ? std::string(" none") : s);
}

// One task workgroup, runs times.
void Run(int what, bool slot, int runs = 1)
{
    const size_t mark = g_ids.size();
    {
        Gpu gpu;
        VkPipelineLayout layout{};
        const VkPipeline p = MakePipeline(gpu, Compile(TaskGlsl(what), shaderc_task_shader), Compile(MeshGlsl(slot), shaderc_mesh_shader), layout);
        if (p != VK_NULL_HANDLE)
        {
            for (int r = 0; r < runs; ++r) std::printf("%s\n", Drawn(Draw(gpu, p, layout, 1u, 1u, false)).c_str());
            vkDestroyPipeline(gpu.device, p, nullptr);
        }
        vkDestroyPipelineLayout(gpu.device, layout, nullptr);
    }
    Said(mark);
}

void Subgroup()
{
    Gpu gpu;
    VkPhysicalDeviceSubgroupProperties sp{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES};
    VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &sp};
    vkGetPhysicalDeviceProperties2(gpu.physical, &p2);
    std::printf("    subgroupSize %u; supported in the task stage: %s\n", sp.subgroupSize,
                (sp.supportedStages & VK_SHADER_STAGE_TASK_BIT_EXT) ? "yes" : "no");
}
} // namespace

int main()
{
    Case("1. the course's GPU's subgroups:", [] { Subgroup(); });
    std::printf("16 meshlets on a 4 x 4 grid, one task workgroup of 16; region -0.5 to 0.5, radius 0.2:\n");
    Case("2. right:", [] { Run(0, false); }, 60u);
    Case("3. the mesh shader takes its slot as its meshlet:", [] { Run(0, true); }, 60u);
    Case("4. the task shader launches 16 mesh workgroups, not the count:", [] { Run(1, false); }, 60u);
    Case("5. no barrier before the launch, five runs:", [] { Run(2, false, 5); }, 120u);
    Case("6. no barrier after the count is set to 0, five runs:", [] { Run(3, false, 5); }, 120u);
    Case("7. the count set to 0 by every invocation, no barrier after it, five runs:", [] { Run(4, false, 5); }, 120u);
    Case("8. the count set to 0 by every invocation, the barrier after it kept, five runs:", [] { Run(5, false, 5); }, 120u);
    return 0;
}
