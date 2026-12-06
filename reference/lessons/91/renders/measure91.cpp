// Lesson 91's measurements, in plain Vulkan with the validation layer: sixteen patches of eight triangles, each facing
// a chosen way, drawn with the rasterizer culling back faces and then front faces, so the GPU itself says which
// triangles of each patch face the camera; each patch's normal cone, and what the cone test decides; then the same
// mesh cut into meshlets of two sizes, and how many the cone test can cull.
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
#include <cmath>
#include <array>
#include <map>
#include <unordered_map>

namespace
{
bool g_layer = true;                                             // the validation layer on; case 4 runs once without
std::vector<std::string> g_ids;                                  // the layer's errors in this process, in order
std::vector<std::pair<std::string, std::string>> g_words;        // each VUID once, with the specification's words
bool g_failed = false;                                           // a case's process ended with an exit code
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
    else if (WIFEXITED(status) && WEXITSTATUS(status) != 0)   // no instance with the layer, or no device: said, not passed over
    {
        std::printf("    the process exited with code %d before it finished\n", WEXITSTATUS(status));
        g_failed = true;
    }
}

// Which GPU drew, and which validation layer watched: one line, from what the loader and the driver report.
void SayWhere()
{
    Gpu gpu;
    VkPhysicalDeviceProperties pp{};
    vkGetPhysicalDeviceProperties(gpu.physical, &pp);
    uint32_t n = 0u;
    vkEnumerateInstanceLayerProperties(&n, nullptr);
    std::vector<VkLayerProperties> layers(n);
    vkEnumerateInstanceLayerProperties(&n, layers.data());
    uint32_t spec = 0u;
    for (const VkLayerProperties& l : layers)
        if (std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation") == 0) spec = l.specVersion;
    std::printf("    drawn by %s, Vulkan %u.%u.%u; validation layer %u.%u.%u\n", pp.deviceName, VK_API_VERSION_MAJOR(pp.apiVersion),
                VK_API_VERSION_MINOR(pp.apiVersion), VK_API_VERSION_PATCH(pp.apiVersion), VK_API_VERSION_MAJOR(spec),
                VK_API_VERSION_MINOR(spec), VK_API_VERSION_PATCH(spec));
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


// A 96 x 64 target: the pipeline bound, record(cb); the pixels of each red 1 to 16 returned (index 0 unused).
template <typename Record>
std::vector<uint32_t> Draw(const Gpu& gpu, VkPipeline pipeline, Record record)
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
    record(cb);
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


// ---- the fixture: sixteen patches of eight triangles, one a cell of a 4 x 4 grid (as the course's Lesson 91 test) ----
using V3 = std::array<float, 3>;
struct Mesh { std::vector<V3> positions; std::vector<uint32_t> indices; };
const char kTypes[17] = "ABABCDAEBADCACBA";   // A faces the camera, B away, C tilted toward, D tilted away, E both

V3 RotY(float u, float z, float deg)
{
    const float t = deg * 3.14159265358979f / 180.0f;
    return {u * std::cos(t) + z * std::sin(t), 0.0f, -u * std::sin(t) + z * std::cos(t)};
}

Mesh Fixture()
{
    Mesh m;
    const float H = 0.18f;
    for (int cell = 0; cell < 16; ++cell)
    {
        const float cx = -0.75f + 0.5f * float(cell % 4), cy = -0.75f + 0.5f * float(cell / 4);
        const char t = kTypes[cell];
        if (t != 'E')
        {
            const float deg = t == 'A' ? 0.0f : t == 'B' ? 180.0f : t == 'C' ? 50.0f : 130.0f;
            const uint32_t base = uint32_t(m.positions.size());
            for (int vy = 0; vy < 3; ++vy)
                for (int vx = 0; vx < 3; ++vx)
                {
                    const V3 r = RotY(float(vx - 1) * H, 0.0f, deg);
                    m.positions.push_back({cx + r[0], cy + float(vy - 1) * H, r[2]});
                }
            for (uint32_t qy = 0; qy < 2; ++qy)
                for (uint32_t qx = 0; qx < 2; ++qx)
                {
                    const uint32_t a = base + qy * 3 + qx, b = a + 1, c = a + 3, d = c + 1;
                    m.indices.insert(m.indices.end(), {a, c, b, b, c, d});
                }
            continue;
        }
        // E: six triangles facing away, and two tilted 30 degrees each way facing the camera
        const uint32_t base = uint32_t(m.positions.size());
        for (int row = 0; row < 4; ++row)
            for (int col = 0; col < 2; ++col) m.positions.push_back({cx + float(col) * H, cy - H + float(row) * (2.0f * H / 3.0f), 0.0f});
        for (uint32_t q = 0; q < 3; ++q)
        {
            const uint32_t a = base + q * 2, b = a + 1, c = a + 2, d = c + 1;
            m.indices.insert(m.indices.end(), {a, b, c, b, d, c});
        }
        const float s = H * 0.9f;
        const float tri[3][2] = {{-s / 2, -s / 2}, {-s / 2, s / 2}, {s / 2, -s / 2}};
        for (int k = 0; k < 2; ++k)
        {
            const float qcx = cx - H / 2, qcy = cy + (k == 0 ? -H / 2 : H / 2), deg = k == 0 ? 30.0f : -30.0f;
            const uint32_t b2 = uint32_t(m.positions.size());
            for (const auto& p : tri)
            {
                const V3 r = RotY(p[0], 0.0f, deg);
                m.positions.push_back({qcx + r[0], qcy + p[1], r[2]});
            }
            m.indices.insert(m.indices.end(), {b2, b2 + 1, b2 + 2});
        }
    }
    return m;
}

V3 Normal(const Mesh& m, size_t t)
{
    const V3 &p0 = m.positions[m.indices[3 * t]], &p1 = m.positions[m.indices[3 * t + 1]], &p2 = m.positions[m.indices[3 * t + 2]];
    const V3 e1{p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]}, e2{p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2]};
    V3 n{e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
    const float l = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    return {n[0] / l, n[1] / l, n[2] / l};
}

// The cone of a set of unit normals: the axis their normalised sum; the smallest cos(axis, n); the cutoff, sin of the
// half-angle when that is positive, 1 when not (and sinAngle: the sine of the half-angle whatever it is).
struct Cone { V3 axis{0, 0, 1}; float minCos = 1.0f, cutoff = 1.0f, sinAngle = 0.0f; };
Cone ConeOf(const std::vector<V3>& n)
{
    Cone c;
    V3 s{0, 0, 0};
    for (const V3& v : n) for (int k = 0; k < 3; ++k) s[k] += v[k];
    const float l = std::sqrt(s[0] * s[0] + s[1] * s[1] + s[2] * s[2]);
    if (l < 1e-6f) return c;
    c.axis = {s[0] / l, s[1] / l, s[2] / l};
    for (const V3& v : n) c.minCos = std::min(c.minCos, c.axis[0] * v[0] + c.axis[1] * v[1] + c.axis[2] * v[2]);
    c.sinAngle = std::sqrt(std::max(0.0f, 1.0f - c.minCos * c.minCos));
    c.cutoff = c.minCos > 0.0f ? c.sinAngle : 1.0f;
    return c;
}

// ---- the GPU: the expanded triangles drawn, cull mode as given; the pixels of each patch (red patch + 1) ----
const char* kVert = R"(#version 460
layout(location = 0) in vec3 position;
layout(location = 1) in uint patchId;
layout(location = 0) flat out uint vPatch;
void main() { gl_Position = vec4(position.xy, 0.5, 1.0); vPatch = patchId; }
)";
const char* kFrag = R"(#version 460
layout(location = 0) flat in uint vPatch;
layout(location = 0) out vec4 colour;
void main() { colour = vec4(float(vPatch + 1u) / 255.0, 0.0, 0.0, 1.0); }
)";

struct Vert { float x, y, z; uint32_t patch; };

std::vector<uint32_t> DrawPatches(const Mesh& m, VkCullModeFlags cull)
{
    Gpu gpu;
    std::vector<Vert> verts;
    for (size_t t = 0; t < m.indices.size() / 3; ++t)
        for (int k = 0; k < 3; ++k)
        {
            const V3& p = m.positions[m.indices[3 * t + k]];
            verts.push_back({p[0], p[1], p[2], uint32_t(t / 8)});
        }
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.size = verts.size() * sizeof(Vert);
    bi.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    VkBuffer vb{};
    vkCreateBuffer(gpu.device, &bi, nullptr, &vb);
    VkMemoryRequirements r;
    vkGetBufferMemoryRequirements(gpu.device, vb, &r);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = r.size;
    ai.memoryTypeIndex = TypeFor(gpu, r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VkDeviceMemory vm{};
    vkAllocateMemory(gpu.device, &ai, nullptr, &vm);
    vkBindBufferMemory(gpu.device, vb, vm, 0u);
    void* p = nullptr;
    vkMapMemory(gpu.device, vm, 0u, VK_WHOLE_SIZE, 0u, &p);
    std::memcpy(p, verts.data(), verts.size() * sizeof(Vert));
    vkUnmapMemory(gpu.device, vm);

    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    VkPipelineLayout layout{};
    vkCreatePipelineLayout(gpu.device, &pli, nullptr, &layout);
    const VkShaderModule vs = Module(gpu.device, Compile(kVert, shaderc_vertex_shader));
    const VkShaderModule fs = Module(gpu.device, Compile(kFrag, shaderc_fragment_shader));
    const VkPipelineShaderStageCreateInfo stages[2] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_VERTEX_BIT, vs, "main", nullptr},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_FRAGMENT_BIT, fs, "main", nullptr}};
    const VkVertexInputBindingDescription binding{0u, sizeof(Vert), VK_VERTEX_INPUT_RATE_VERTEX};
    const VkVertexInputAttributeDescription attrs[2] = {{0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u}, {1u, 0u, VK_FORMAT_R32_UINT, 12u}};
    VkPipelineVertexInputStateCreateInfo vin{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    vin.vertexBindingDescriptionCount = 1u;
    vin.pVertexBindingDescriptions = &binding;
    vin.vertexAttributeDescriptionCount = 2u;
    vin.pVertexAttributeDescriptions = attrs;
    VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkViewport vp{0.0f, 0.0f, 96.0f, 64.0f, 0.0f, 1.0f};
    VkRect2D sc{{0, 0}, {96u, 64u}};
    VkPipelineViewportStateCreateInfo vps{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    vps.viewportCount = 1u;
    vps.pViewports = &vp;
    vps.scissorCount = 1u;
    vps.pScissors = &sc;
    VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    rs.polygonMode = VK_POLYGON_MODE_FILL;
    rs.cullMode = cull;
    rs.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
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
    gp.stageCount = 2u;
    gp.pStages = stages;
    gp.pVertexInputState = &vin;
    gp.pInputAssemblyState = &ia;
    gp.pViewportState = &vps;
    gp.pRasterizationState = &rs;
    gp.pMultisampleState = &msi;
    gp.pColorBlendState = &cb;
    gp.layout = layout;
    VkPipeline pipeline{};
    vkCreateGraphicsPipelines(gpu.device, VK_NULL_HANDLE, 1u, &gp, nullptr, &pipeline);
    vkDestroyShaderModule(gpu.device, vs, nullptr);
    vkDestroyShaderModule(gpu.device, fs, nullptr);
    const uint32_t count = uint32_t(verts.size());
    const std::vector<uint32_t> px = Draw(gpu, pipeline, [&](VkCommandBuffer c) {
        const VkDeviceSize zero = 0u;
        vkCmdBindVertexBuffers(c, 0u, 1u, &vb, &zero);
        vkCmdDraw(c, count, 1u, 0u, 0u);
    });
    vkDestroyPipeline(gpu.device, pipeline, nullptr);
    vkDestroyPipelineLayout(gpu.device, layout, nullptr);
    vkDestroyBuffer(gpu.device, vb, nullptr);
    vkFreeMemory(gpu.device, vm, nullptr);
    return px;
}
// ---- BuildMeshlets, as the course's Lesson 91 describes it, to count meshlets of two sizes ----
std::vector<std::vector<uint32_t>> Cut(const std::vector<uint32_t>& idx, uint32_t maxV, uint32_t maxT)
{
    std::vector<std::vector<uint32_t>> out;   // each meshlet: its triangles' numbers
    std::unordered_map<uint32_t, uint32_t> local;
    std::vector<uint32_t> cur;
    for (uint32_t t = 0; 3 * t + 2 < idx.size(); ++t)
    {
        uint32_t fresh = 0u;
        for (int k = 0; k < 3; ++k)
        {
            bool dup = local.count(idx[3 * t + k]) > 0;
            for (int j = 0; j < k; ++j) dup = dup || idx[3 * t + j] == idx[3 * t + k];
            fresh += dup ? 0u : 1u;
        }
        if (uint32_t(local.size()) + fresh > maxV || uint32_t(cur.size()) + 1u > maxT)
        {
            out.push_back(cur);
            cur.clear();
            local.clear();
        }
        for (int k = 0; k < 3; ++k) local.emplace(idx[3 * t + k], uint32_t(local.size()));
        cur.push_back(t);
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}
} // namespace

int main()
{
    const Mesh m = Fixture();
    std::printf("the fixture: %zu vertices, %zu triangles, 16 patches of 8 (types %s)\n", m.positions.size(), m.indices.size() / 3, kTypes);
    std::printf("the view (0, 0, 1), into the scene; a triangle faces the camera when dot(n, view) < 0\n");
    Case("1. each patch drawn culling back faces, then front faces, front counter-clockwise:", [&] {
        const size_t mark = g_ids.size();
        const std::vector<uint32_t> back = DrawPatches(m, VK_CULL_MODE_BACK_BIT), front = DrawPatches(m, VK_CULL_MODE_FRONT_BIT);
        std::printf("    patch: type, pixels facing the camera, pixels facing away\n");
        for (int row = 0; row < 4; ++row)
        {
            std::string line = "   ";
            for (int col = 0; col < 4; ++col)
            {
                const int i = row * 4 + col;
                char cell[40];
                std::snprintf(cell, sizeof cell, " %2d: %c %3u %3u ", i, kTypes[i], back[uint32_t(i) + 1u], front[uint32_t(i) + 1u]);
                line += cell;
            }
            std::printf("%s\n", line.c_str());
        }
        Said(mark);
        SayWhere();
    }, 60u);
    Case("2. each patch: normals toward the camera; its cone; the test, then with sin(angle):", [&] {
        for (int i = 0; i < 16; ++i)
        {
            std::vector<V3> n;
            uint32_t toward = 0u;
            for (int t = 0; t < 8; ++t) { n.push_back(Normal(m, size_t(i * 8 + t))); toward += n.back()[2] < 0.0f ? 1u : 0u; }
            const Cone c = ConeOf(n);
            const bool culled = c.axis[2] > c.cutoff, culledSin = c.axis[2] > c.sinAngle;
            std::printf("    %2d %c: %u/8 toward; axis z %+.2f, min cos %+.2f; cutoff %.2f %s; sin %.2f %s\n", i, kTypes[i], toward,
                        c.axis[2], c.minCos, c.cutoff, culled ? "culled" : "kept  ", c.sinAngle, culledSin ? "culled" : "kept");
        }
    });
    Case("3. cut into meshlets of at most 16 vertices and 8 triangles, then 64 and 124:", [&] {
        for (const auto lim : {std::pair<uint32_t, uint32_t>{16u, 8u}, std::pair<uint32_t, uint32_t>{64u, 124u}})
        {
            const auto cut = Cut(m.indices, lim.first, lim.second);
            uint32_t culled = 0u, trianglesCulled = 0u;
            for (const auto& ml : cut)
            {
                std::vector<V3> n;
                for (const uint32_t t : ml) n.push_back(Normal(m, t));
                const Cone c = ConeOf(n);
                if (c.axis[2] > c.cutoff) { ++culled; trianglesCulled += uint32_t(ml.size()); }
            }
            std::printf("    %u and %u: %zu meshlets; the cone test culls %u of them, %u triangles of 128\n", lim.first, lim.second,
                        cut.size(), culled, trianglesCulled);
            bool onePatchEach = cut.size() == 16u;
            for (size_t i = 0; onePatchEach && i < cut.size(); ++i)
                onePatchEach = cut[i].size() == 8u && cut[i].front() == 8u * i && cut[i].back() == 8u * i + 7u;
            if (onePatchEach) std::printf("        each meshlet is one patch: meshlet i holds triangles 8i to 8i + 7\n");
            else
                for (size_t i = 0; i < cut.size(); ++i)   // few and large: each one's triangles, the patches they are of, its cone
                {
                    std::vector<V3> n;
                    for (const uint32_t t : cut[i]) n.push_back(Normal(m, t));
                    const Cone c = ConeOf(n);
                    const uint32_t first = cut[i].front() / 8u, last = cut[i].back() / 8u;
                    std::printf("        meshlet %zu: triangles %u to %u, of patches %u to %u (%s); min cos %+.2f, cutoff %.2f, %s\n", i,
                                cut[i].front(), cut[i].back(), first, last, std::string(kTypes + first, last - first + 1u).c_str(),
                                c.minCos, c.cutoff, c.axis[2] > c.cutoff ? "culled" : "kept");
                }
        }
    });
    return g_failed ? 1 : 0;
}
