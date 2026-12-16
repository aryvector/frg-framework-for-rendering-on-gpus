// Lesson 93's measurements, in plain Vulkan with the validation layer: 64 objects of three meshes, culled, counted per
// mesh, turned into one instanced draw per mesh and an instance list by one compute workgroup, and drawn with
// vkCmdDrawIndirectCount; the prefix sum exclusive, inclusive and left at 0; the barrier after counting left out; the
// barrier after the dispatch reaching one reader of two; the order of the instances over five runs; and an instance list
// with room for the visible objects only, in five processes, with what the reads past its end gave.
// `m93 noheur` runs cases 8 to 10 only, with the layer setting syncval_shader_accesses_heuristic never passed.
#include <vulkan/vulkan.h>
#include "childprobe.hpp"
#include <shaderc/shaderc.h>


#include <algorithm>
#include <array>
#include <cctype>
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
bool g_noheur = false;                                           // `noheur`: the heuristic never passed

// Handles are addresses that change from run to run: each is printed as 0x... so the words are the same every run.
std::string Masked(const std::string& text)
{
    std::string same;
    for (size_t k = 0; k < text.size();)
    {
        if (text.compare(k, 2u, "0x") == 0)
        {
            size_t e = k + 2u;
            while (e < text.size() && std::isxdigit(static_cast<unsigned char>(text[e]))) ++e;
            same += "0x...";
            k = e;
        }
        else same += text[k++];
    }
    return same;
}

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
        // Layer 1.4.357's hazard says at which command, and which read came after which write, in its first sentences:
        // "vkCmdX(): READ_AFTER_WRITE hazard detected. <reader> reads <what>, which was previously written by vkCmdY."
        const std::string same = Masked(text);
        const size_t paren = same.find("(): ");
        const size_t detected = same.find(" hazard detected. ");
        const size_t which = same.find(", which was previously ");
        const size_t stop = which == std::string::npos ? which : same.find('.', which);
        if (paren != std::string::npos && detected != std::string::npos && stop != std::string::npos && detected < which)
            key += ", at " + same.substr(0u, paren) + ":\n      " + same.substr(detected + 18u, which - detected - 18u) +
                   ",\n      " + same.substr(which + 2u, stop + 1u - which - 2u);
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
            g_words.emplace_back(id, same);
            std::fprintf(stderr, "%s\n    %s\n", id.c_str(), same.c_str());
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
        // Layer 1.4.357: every report counted (it stops repeating one message ID after 10 by default), and, with
        // synchronization validation, a shader's reads and writes through its descriptors seen, as FRG sets it.
        static const VkBool32 off = VK_FALSE, on = VK_TRUE;
        static const VkLayerSettingEXT set[2] = {
            {"VK_LAYER_KHRONOS_validation", "enable_message_limit", VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &off},
            {"VK_LAYER_KHRONOS_validation", "syncval_shader_accesses_heuristic", VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1u, &on}};
        VkLayerSettingsCreateInfoEXT settings{VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT, nullptr, sync && !g_noheur ? 2u : 1u, set};
        vf.pNext = &settings;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pNext = sync ? static_cast<const void*>(&vf) : &settings;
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
        f2.features.vertexPipelineStoresAndAtomics = VK_TRUE;   // case 5's vertex shader writes what it read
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

VkShaderModule Module(VkDevice d, const std::vector<uint32_t>& w)
{
    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = w.size() * 4u;
    ci.pCode = w.data();
    VkShaderModule m{};
    vkCreateShaderModule(d, &ci, nullptr, &m);
    return m;
}

// ---- the scene: object i at its place on an 8 x 8 grid, of mesh i % 3: a triangle, a quad, a diamond ----
const uint32_t kFirstVertex[3] = {0u, 3u, 9u}, kVertexCount[3] = {3u, 6u, 6u};
bool Visible(uint32_t i)   // Lesson 85's test: the bounds, a circle of radius 0.15, touch the region -0.5 to 0.5
{
    const float x = -0.875f + 0.25f * float(i % 8u), y = -0.875f + 0.25f * float(i / 8u);
    const float nx = std::clamp(x, -0.5f, 0.5f), ny = std::clamp(y, -0.5f, 0.5f);
    return std::sqrt((x - nx) * (x - nx) + (y - ny) * (y - ny)) <= 0.15f;
}

// The vertex shader takes the shape from the command (the vertex's place in the pool) and the object from the instance
// list; red is the object + 1, green the shape's mesh + 1.
const char* kVert = R"(#version 450
layout(set = 0, binding = 0) readonly buffer Instances { uint instances[]; };
const vec2 kPool[15] = vec2[15](
    vec2(-1, -1), vec2( 1, -1), vec2( 0,  1),
    vec2(-1, -1), vec2( 1, -1), vec2( 1,  1),   vec2(-1, -1), vec2( 1,  1), vec2(-1,  1),
    vec2( 0, -1), vec2( 1,  0), vec2( 0,  1),   vec2( 0, -1), vec2( 0,  1), vec2(-1,  0));
layout(location = 0) flat out uvec2 vId;
vec2 ObjectCentre(uint i) { return vec2(-0.875 + 0.25 * float(i % 8u), -0.875 + 0.25 * float(i / 8u)); }
void main()
{
    const uint object = instances[gl_InstanceIndex];
    gl_Position = vec4(ObjectCentre(object) + 0.08 * kPool[gl_VertexIndex], 0.0, 1.0);
    vId = uvec2(object, gl_VertexIndex < 3 ? 0u : (gl_VertexIndex < 9 ? 1u : 2u));
}
)";
// Case 5's: the same, and each instance writes the object it read into a buffer of its own, at its instance index.
const char* kVertSeen = R"(#version 450
layout(set = 0, binding = 0) readonly buffer Instances { uint instances[]; };
layout(set = 0, binding = 1) writeonly buffer Seen { uint seen[]; };
const vec2 kPool[15] = vec2[15](
    vec2(-1, -1), vec2( 1, -1), vec2( 0,  1),
    vec2(-1, -1), vec2( 1, -1), vec2( 1,  1),   vec2(-1, -1), vec2( 1,  1), vec2(-1,  1),
    vec2( 0, -1), vec2( 1,  0), vec2( 0,  1),   vec2( 0, -1), vec2( 0,  1), vec2(-1,  0));
layout(location = 0) flat out uvec2 vId;
vec2 ObjectCentre(uint i) { return vec2(-0.875 + 0.25 * float(i % 8u), -0.875 + 0.25 * float(i / 8u)); }
void main()
{
    const uint object = instances[gl_InstanceIndex];
    seen[gl_InstanceIndex] = object;
    gl_Position = vec4(ObjectCentre(object) + 0.08 * kPool[gl_VertexIndex], 0.0, 1.0);
    vId = uvec2(object, gl_VertexIndex < 3 ? 0u : (gl_VertexIndex < 9 ? 1u : 2u));
}
)";
const char* kFrag = R"(#version 450
layout(location = 0) flat in uvec2 vId;
layout(location = 0) out vec4 colour;
void main() { colour = vec4(float(vId.x + 1u) / 255.0, float(vId.y + 1u) / 255.0, 0.0, 1.0); }
)";

struct Way
{
    int scan = 0;               // firstInstance: 0 the counts before (exclusive), 1 the counts up to and with (inclusive), 2 always 0
    bool counted = true;        // the barrier between counting and the scan
    VkPipelineStageFlags2 dst = VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT;
    uint32_t listSlots = 64u;   // the instance list's room
    bool seen = false;          // the vertex shader writes each instance's object into Frame::seen
};

std::string Generator(const Way& w)
{
    const char* scan[3] = {"            cmds[m].firstInstance = run;\n            cursor[m] = run;\n            run += counts[m];\n",
                           "            run += counts[m];\n            cmds[m].firstInstance = run;\n            cursor[m] = run;\n",
                           "            cmds[m].firstInstance = 0u;\n            cursor[m] = run;\n            run += counts[m];\n"};
    return std::string(R"(#version 450
layout(local_size_x = 64) in;
struct DrawCommand { uint vertexCount; uint instanceCount; uint firstVertex; uint firstInstance; };
layout(set = 0, binding = 0) writeonly buffer Commands  { DrawCommand cmds[]; };
layout(set = 0, binding = 1) writeonly buffer Count     { uint drawCount; };
layout(set = 0, binding = 2) writeonly buffer Instances { uint instances[]; };
const uint kFirstVertex[3] = uint[3](0u, 3u, 9u);
const uint kVertexCount[3] = uint[3](3u, 6u, 6u);
shared uint counts[3];
shared uint cursor[3];
vec2 ObjectCentre(uint i) { return vec2(-0.875 + 0.25 * float(i % 8u), -0.875 + 0.25 * float(i / 8u)); }
void main()
{
    const uint i = gl_LocalInvocationIndex, mesh = i % 3u;
    if (i < 3u) counts[i] = 0u;
    barrier();
    const vec2 c = ObjectCentre(i);
    const bool visible = distance(c, clamp(c, vec2(-0.5), vec2(0.5))) <= 0.15;
    if (visible) atomicAdd(counts[mesh], 1u);
)") + (w.counted ? "    barrier();\n" : "") + R"(    if (i == 0u)
    {
        uint run = 0u;
        for (uint m = 0u; m < 3u; ++m)
        {
            cmds[m].vertexCount = kVertexCount[m];
            cmds[m].instanceCount = counts[m];
            cmds[m].firstVertex = kFirstVertex[m];
)" + scan[w.scan] + R"(        }
        drawCount = 3u;
    }
    barrier();
    if (visible) instances[atomicAdd(cursor[mesh], 1u)] = i;
}
)";
}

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
    Buf(const Buf&) = delete;
    Buf& operator=(const Buf&) = delete;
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

// A set layout of storage buffers, one for each stage given, and its pool and set, written with the buffers.
struct Set
{
    const Gpu& gpu;
    VkDescriptorSetLayout layout{};
    VkDescriptorPool pool{};
    VkDescriptorSet set{};
    Set(const Gpu& g, VkShaderStageFlags stage, const std::vector<VkBuffer>& buffers) : gpu(g)
    {
        std::vector<VkDescriptorSetLayoutBinding> b;
        for (uint32_t k = 0; k < buffers.size(); ++k) b.push_back({k, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, stage, nullptr});
        VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        li.bindingCount = uint32_t(b.size());
        li.pBindings = b.data();
        vkCreateDescriptorSetLayout(g.device, &li, nullptr, &layout);
        VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, uint32_t(b.size())};
        VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        dpi.maxSets = 1u;
        dpi.poolSizeCount = 1u;
        dpi.pPoolSizes = &size;
        vkCreateDescriptorPool(g.device, &dpi, nullptr, &pool);
        VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        dai.descriptorPool = pool;
        dai.descriptorSetCount = 1u;
        dai.pSetLayouts = &layout;
        vkAllocateDescriptorSets(g.device, &dai, &set);
        std::vector<VkDescriptorBufferInfo> bi(buffers.size());
        std::vector<VkWriteDescriptorSet> wr(buffers.size());
        for (uint32_t k = 0; k < buffers.size(); ++k)
        {
            bi[k] = {buffers[k], 0u, VK_WHOLE_SIZE};
            wr[k] = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
            wr[k].dstSet = set;
            wr[k].dstBinding = k;
            wr[k].descriptorCount = 1u;
            wr[k].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            wr[k].pBufferInfo = &bi[k];
        }
        vkUpdateDescriptorSets(g.device, uint32_t(wr.size()), wr.data(), 0u, nullptr);
    }
    ~Set()
    {
        vkDestroyDescriptorPool(gpu.device, pool, nullptr);
        vkDestroyDescriptorSetLayout(gpu.device, layout, nullptr);
    }
    Set(const Set&) = delete;
    Set& operator=(const Set&) = delete;
};

// What one frame left: per object, the pixels drawn for it and the mesh whose shape they had; the commands, the list.
struct Frame
{
    uint32_t pixels[64]{};
    uint32_t shapes[64]{};   // a bit for each mesh whose shape has pixels of the object's colour
    uint32_t commands[12]{};
    std::vector<uint32_t> list;
    std::vector<uint32_t> seen;   // with Way::seen: the object each instance read, by instance index; 0xEEEEEEEE none
};

// One frame: the count filled with 0, the generating dispatch, a barrier to w.dst, then vkCmdDrawIndirectCount of at
// most 3 into a 64 x 64 picture.
Frame Run(const Gpu& gpu, const Way& w)
{
    Frame out;
    const VkBufferUsageFlags usage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    Buf commands(gpu, 3u * 16u, usage), count(gpu, 4u, usage), list(gpu, w.listSlots * 4u, usage);
    std::memset(commands.data, 0xFF, 3u * 16u);
    std::memset(list.data, 0xFF, w.listSlots * 4u);
    Set gen(gpu, VK_SHADER_STAGE_COMPUTE_BIT, {commands.buffer, count.buffer, list.buffer});
    Buf seenBuf(gpu, 64u * 4u, usage);
    std::memset(seenBuf.data, 0xEE, 64u * 4u);
    Set draw(gpu, VK_SHADER_STAGE_VERTEX_BIT, w.seen ? std::vector<VkBuffer>{list.buffer, seenBuf.buffer} : std::vector<VkBuffer>{list.buffer});
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.setLayoutCount = 1u;
    pli.pSetLayouts = &gen.layout;
    VkPipelineLayout genLayout{}, drawLayout{};
    vkCreatePipelineLayout(gpu.device, &pli, nullptr, &genLayout);
    pli.pSetLayouts = &draw.layout;
    vkCreatePipelineLayout(gpu.device, &pli, nullptr, &drawLayout);
    const VkShaderModule cs = Module(gpu.device, Compile(Generator(w).c_str(), shaderc_compute_shader));
    VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, cs, "main", nullptr};
    cpi.layout = genLayout;
    VkPipeline genPipeline{};
    vkCreateComputePipelines(gpu.device, VK_NULL_HANDLE, 1u, &cpi, nullptr, &genPipeline);
    // the graphics pipeline: no vertex input, triangles, no culling, one RGBA8 colour attachment
    const VkShaderModule vs = Module(gpu.device, Compile(w.seen ? kVertSeen : kVert, shaderc_vertex_shader));
    const VkShaderModule fs = Module(gpu.device, Compile(kFrag, shaderc_fragment_shader));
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
    VkPipelineMultisampleStateCreateInfo msi{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    msi.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState cba{};
    cba.colorWriteMask = 0xFu;
    VkPipelineColorBlendStateCreateInfo cbs{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    cbs.attachmentCount = 1u;
    cbs.pAttachments = &cba;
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
    gp.pColorBlendState = &cbs;
    gp.layout = drawLayout;
    VkPipeline drawPipeline{};
    vkCreateGraphicsPipelines(gpu.device, VK_NULL_HANDLE, 1u, &gp, nullptr, &drawPipeline);
    // the picture and its readback
    VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ii.imageType = VK_IMAGE_TYPE_2D;
    ii.format = format;
    ii.extent = {64u, 64u, 1u};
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
    vi.format = format;
    vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    VkImageView view{};
    vkCreateImageView(gpu.device, &vi, nullptr, &view);
    Buf readback(gpu, 64u * 64u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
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
    vkCmdFillBuffer(cb, count.buffer, 0u, 4u, 0u);
    Barrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
            VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, genPipeline);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, genLayout, 0u, 1u, &gen.set, 0u, nullptr);
    vkCmdDispatch(cb, 1u, 1u, 1u);
    VkAccessFlags2 dstAccess = 0u;
    if (w.dst & VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT) dstAccess |= VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT;
    if (w.dst & VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT) dstAccess |= VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
    Barrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, w.dst, dstAccess);
    VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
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
    rinfo.renderArea = {{0, 0}, {64u, 64u}};
    rinfo.layerCount = 1u;
    rinfo.colorAttachmentCount = 1u;
    rinfo.pColorAttachments = &ca;
    vkCmdBeginRendering(cb, &rinfo);
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, drawPipeline);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, drawLayout, 0u, 1u, &draw.set, 0u, nullptr);
    vkCmdDrawIndirectCount(cb, commands.buffer, 0u, count.buffer, 0u, 3u, 16u);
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
    region.imageExtent = {64u, 64u, 1u};
    vkCmdCopyImageToBuffer(cb, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.buffer, 1u, &region);
    Barrier(cb, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT, VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
    vkEndCommandBuffer(cb);
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1u;
    si.pCommandBuffers = &cb;
    vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
    vkQueueWaitIdle(gpu.queue);
    const auto* texels = static_cast<const uint8_t*>(readback.data);
    for (uint32_t t = 0; t < 64u * 64u; ++t)
    {
        const uint8_t red = texels[4u * t], green = texels[4u * t + 1u];
        if (red >= 1u && red <= 64u)
        {
            ++out.pixels[red - 1u];
            if (green >= 1u && green <= 3u) out.shapes[red - 1u] |= 1u << (green - 1u);
        }
    }
    std::memcpy(out.commands, commands.data, sizeof out.commands);
    out.list.assign(static_cast<const uint32_t*>(list.data), static_cast<const uint32_t*>(list.data) + w.listSlots);
    out.seen.assign(static_cast<const uint32_t*>(seenBuf.data), static_cast<const uint32_t*>(seenBuf.data) + 64u);
    vkDestroyCommandPool(gpu.device, pool, nullptr);
    vkDestroyImageView(gpu.device, view, nullptr);
    vkDestroyImage(gpu.device, image, nullptr);
    vkFreeMemory(gpu.device, im, nullptr);
    vkDestroyPipeline(gpu.device, drawPipeline, nullptr);
    vkDestroyPipeline(gpu.device, genPipeline, nullptr);
    vkDestroyShaderModule(gpu.device, vs, nullptr);
    vkDestroyShaderModule(gpu.device, fs, nullptr);
    vkDestroyShaderModule(gpu.device, cs, nullptr);
    vkDestroyPipelineLayout(gpu.device, genLayout, nullptr);
    vkDestroyPipelineLayout(gpu.device, drawLayout, nullptr);
    return out;
}

// The picture as a grid, row 0 (Vulkan's y -1) at the top: t, q, d where the object was drawn with the triangle's, the
// quad's or the diamond's shape; * where with more than one; . where it was not drawn.
void PrintGrid(const Frame& f)
{
    for (int row = 0; row < 8; ++row)
    {
        std::string line = "      ";
        for (int col = 0; col < 8; ++col)
        {
            const uint32_t s = f.shapes[row * 8 + col];
            line += std::string(" ") + (f.pixels[row * 8 + col] == 0u ? '.' : s == 1u ? 't' : s == 2u ? 'q' : s == 4u ? 'd' : '*');
        }
        std::printf("%s\n", line.c_str());
    }
}

void PrintFrame(const Frame& f, bool grid = true)
{
    uint32_t drawn = 0u, wrong = 0u;
    for (uint32_t i = 0; i < 64u; ++i)
    {
        drawn += f.pixels[i] > 0u ? 1u : 0u;
        wrong += (f.shapes[i] & ~(1u << (i % 3u))) != 0u ? 1u : 0u;
    }
    for (uint32_t m = 0; m < 3u; ++m)
        std::printf("    command %u: vertexCount %u, instanceCount %u, firstVertex %u, firstInstance %u\n", m, f.commands[4u * m],
                    f.commands[4u * m + 1u], f.commands[4u * m + 2u], f.commands[4u * m + 3u]);
    uint32_t written = 0u;
    for (uint32_t s : f.list) written += s != 0xFFFFFFFFu ? 1u : 0u;
    std::printf("    the list: %u of %zu slots written; %u objects drawn, %u in another mesh's shape\n", written, f.list.size(),
                drawn, wrong);
    if (grid) PrintGrid(f);
}

bool SameFrame(const Frame& a, const Frame& b)
{
    return std::memcmp(a.pixels, b.pixels, sizeof a.pixels) == 0 && std::memcmp(a.shapes, b.shapes, sizeof a.shapes) == 0 &&
           std::memcmp(a.commands, b.commands, sizeof a.commands) == 0 && a.list == b.list;
}

void One(const Way& w, bool sync = false)
{
    const size_t mark = g_ids.size();
    {
        Gpu gpu(true, true, sync);
        PrintFrame(Run(gpu, w), !sync);
    }
    Said(mark);
}
// Case 5: what the diamonds' 11 reads past the end of a list of 32 gave (instances 32 to 42), and what was drawn.
void PastTheList(const Frame& f)
{
    uint32_t zero = 0u, grid = 0u, beyond = 0u;
    for (uint32_t i = 32u; i < 43u; ++i)
        (f.seen[i] == 0u ? zero : f.seen[i] < 64u ? grid : beyond) += 1u;
    std::printf("    the diamonds' 11 reads past the list gave: 0 in %u, 1 to 63 in %u, 64 or more in %u; "
                "object 0 drawn as a diamond: %s\n", zero, grid, beyond, (f.shapes[0] & 4u) != 0u ? "yes" : "no");
}
} // namespace

int main(int argc, char** argv)
{
    g_noheur = argc > 1 && std::strcmp(argv[1], "noheur") == 0;
    uint32_t visible[3] = {};
    for (uint32_t i = 0; i < 64u; ++i) visible[i % 3u] += Visible(i) ? 1u : 0u;
    std::printf("64 objects on an 8 x 8 grid, object i of mesh i %% 3: a triangle, a quad, a diamond\n");
    std::printf("visible on the CPU: %u triangles, %u quads, %u diamonds, %u in all\n", visible[0], visible[1], visible[2],
                visible[0] + visible[1] + visible[2]);
    if (!g_noheur) {
    Case("1. firstInstance the counts before the mesh's (exclusive):", [] { One(Way{}); }, 60u);
    Case("2. the same, five runs: each run's commands, list and picture against the first's:", [] {
        const size_t mark = g_ids.size();
        {
            Gpu gpu;
            const Frame first = Run(gpu, Way{});
            std::string same;
            for (int k = 1; k < 5; ++k) same += std::string(k > 1 ? ", " : "") + (SameFrame(first, Run(gpu, Way{})) ? "same" : "different");
            std::printf("    runs 2 to 5: %s\n", same.c_str());
            for (uint32_t m = 0; m < 3u; ++m)
            {
                std::string objects;
                for (uint32_t k = 0; k < first.commands[4u * m + 1u]; ++k) objects += " " + std::to_string(first.list[first.commands[4u * m + 3u] + k]);
                std::printf("    command %u's objects in the list:%s\n", m, objects.c_str());
            }
        }
        Said(mark);
    }, 120u);
    Case("3. firstInstance the counts up to and with the mesh's (inclusive):", [] { Way w; w.scan = 1; One(w); }, 60u);
    Case("4. as 3, the picture against 1's:", [] {
        Gpu gpu;
        Way w;
        w.scan = 1;
        const Frame a = Run(gpu, Way{}), b = Run(gpu, w);
        uint32_t differ = 0u;
        for (int i = 0; i < 64; ++i) differ += a.pixels[i] != b.pixels[i] || a.shapes[i] != b.shapes[i] ? 1u : 0u;
        std::printf("    objects drawn differently: %u\n", differ);
    }, 60u);
    Case("5. as 3, the list with room for 32, the visible objects:", [] {
        const size_t mark = g_ids.size();
        {
            Gpu gpu;
            Way w;
            w.scan = 1;
            w.listSlots = 32u;
            w.seen = true;
            const Frame f = Run(gpu, w);
            for (uint32_t m = 0; m < 3u; ++m)
                std::printf("    command %u: vertexCount %u, instanceCount %u, firstVertex %u, firstInstance %u\n", m,
                            f.commands[4u * m], f.commands[4u * m + 1u], f.commands[4u * m + 2u], f.commands[4u * m + 3u]);
            uint32_t written = 0u;
            for (uint32_t s : f.list) written += s != 0xFFFFFFFFu ? 1u : 0u;
            uint32_t own = 0u, ownOf = 0u, diamonds = 0u, diamondsOf = 0u;   // visible objects drawn in their own shape only
            for (uint32_t i = 0; i < 64u; ++i)
                if (Visible(i))
                {
                    const uint32_t right = f.pixels[i] > 0u && f.shapes[i] == 1u << (i % 3u) ? 1u : 0u;
                    if (i % 3u == 2u) { diamonds += right; ++diamondsOf; }
                    else { own += right; ++ownOf; }
                }
            std::printf("    the list: %u of %zu slots written\n", written, f.list.size());
            std::printf("    visible triangles and quads drawn in their own shape: %u of %u; visible diamonds: %u of %u\n", own,
                        ownOf, diamonds, diamondsOf);
            PastTheList(f);
        }
        Said(mark);
    }, 60u);
    for (const char* again : {"5, run 2, in a new process:", "5, run 3, in a new process:", "5, run 4, in a new process:",
                              "5, run 5, in a new process:"})
        Case(again, [] {
            Gpu gpu;
            Way w;
            w.scan = 1;
            w.listSlots = 32u;
            w.seen = true;
            PastTheList(Run(gpu, w));
        }, 60u);
    Case("6. firstInstance always 0:", [] { Way w; w.scan = 2; One(w); }, 60u);
    Case("7. no barrier between counting and the scan, five runs:", [] {
        const size_t mark = g_ids.size();
        {
            Way w;
            w.counted = false;
            Gpu gpu;
            for (int k = 0; k < 5; ++k)
            {
                const Frame f = Run(gpu, w);
                uint32_t drawn = 0u;
                for (uint32_t i = 0; i < 64u; ++i) drawn += f.pixels[i] > 0u ? 1u : 0u;
                std::printf("    run %d: instanceCounts %u, %u, %u; objects drawn %u\n", k + 1, f.commands[1], f.commands[5],
                            f.commands[9], drawn);
            }
        }
        Said(mark);
    }, 120u);
    }
    Case("8. synchronization validation on, the barrier after the dispatch to both readers:", [] { One(Way{}, true); }, 120u);
    Case("9. as 8, the barrier to DRAW_INDIRECT only:", [] { Way w; w.dst = VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT; One(w, true); }, 120u);
    Case("10. as 8, the barrier to VERTEX_SHADER only:", [] { Way w; w.dst = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT; One(w, true); }, 120u);
    return 0;
}
