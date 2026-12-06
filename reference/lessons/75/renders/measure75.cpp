// Lesson 75's measurements, in plain Vulkan with the validation layer: buffer device addresses. A shader that follows a
// pointer read from one buffer into another; a vec3 array read through std430 and through the scalar layout; the
// address in a push constant at the offset the shader expects and at another; and what the layer says when the
// buffer, the memory or the device was not made for addresses.
#include <vulkan/vulkan.h>
#include <shaderc/shaderc.h>

#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <array>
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
        for (const auto& seen : g_ids) before = before || seen == key;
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

struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};

    explicit Gpu(bool addresses = true)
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
        VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        v12.bufferDeviceAddress = addresses ? VK_TRUE : VK_FALSE;
        v12.scalarBlockLayout = VK_TRUE;
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        f2.features.shaderInt64 = VK_TRUE;
        f2.pNext = &v12;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        di.pNext = &f2;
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




struct Buf
{
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    void* mapped{};
    VkDeviceAddress address{0u};
};

// A host-visible buffer of @p bytes: with SHADER_DEVICE_ADDRESS usage and memory allocated with the device-address flag
// unless told not to; its address asked for unless told not to.
Buf MakeBuf(const Gpu& gpu, VkDeviceSize bytes, bool usageBit = true, bool memoryFlag = true, bool ask = true)
{
    Buf b;
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.size = bytes;
    bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | (usageBit ? VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT : 0u);
    vkCreateBuffer(gpu.device, &bi, nullptr, &b.buffer);
    VkMemoryRequirements r;
    vkGetBufferMemoryRequirements(gpu.device, b.buffer, &r);
    VkMemoryAllocateFlagsInfo fi{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO};
    fi.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.pNext = memoryFlag ? &fi : nullptr;
    ai.allocationSize = r.size;
    ai.memoryTypeIndex = TypeFor(gpu, r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    vkAllocateMemory(gpu.device, &ai, nullptr, &b.memory);
    vkBindBufferMemory(gpu.device, b.buffer, b.memory, 0u);
    vkMapMemory(gpu.device, b.memory, 0u, VK_WHOLE_SIZE, 0u, &b.mapped);
    std::memset(b.mapped, 0, bytes);
    if (ask)
    {
        VkBufferDeviceAddressInfo info{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
        info.buffer = b.buffer;
        b.address = vkGetBufferDeviceAddress(gpu.device, &info);
    }
    return b;
}

void Free(const Gpu& gpu, Buf& b)
{
    vkDestroyBuffer(gpu.device, b.buffer, nullptr);
    vkFreeMemory(gpu.device, b.memory, nullptr);
}

// One dispatch of @p groups groups of @p glsl, its only input @p push, as push constants: no descriptor set at all.
void Dispatch(const Gpu& gpu, const char* glsl, const void* push, uint32_t pushBytes, uint32_t groups)
{
    const std::vector<uint32_t> words = CompileWith(glsl, {});
    VkShaderModuleCreateInfo mci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    mci.codeSize = words.size() * 4u;
    mci.pCode = words.data();
    VkShaderModule module{};
    vkCreateShaderModule(gpu.device, &mci, nullptr, &module);
    VkPushConstantRange range{VK_SHADER_STAGE_COMPUTE_BIT, 0u, pushBytes};
    VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pli.pushConstantRangeCount = 1u;
    pli.pPushConstantRanges = &range;
    VkPipelineLayout layout{};
    vkCreatePipelineLayout(gpu.device, &pli, nullptr, &layout);
    VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
    cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, module, "main", nullptr};
    cpi.layout = layout;
    VkPipeline pipeline{};
    vkCreateComputePipelines(gpu.device, VK_NULL_HANDLE, 1u, &cpi, nullptr, &pipeline);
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
    vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
    vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_COMPUTE_BIT, 0u, pushBytes, push);
    vkCmdDispatch(cb, groups, 1u, 1u);
    VkMemoryBarrier host{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT};
    vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0u, 1u, &host, 0u, nullptr, 0u, nullptr);
    vkEndCommandBuffer(cb);
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1u;
    si.pCommandBuffers = &cb;
    vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
    vkQueueWaitIdle(gpu.queue);
    vkDestroyCommandPool(gpu.device, pool, nullptr);
    vkDestroyPipeline(gpu.device, pipeline, nullptr);
    vkDestroyPipelineLayout(gpu.device, layout, nullptr);
    vkDestroyShaderModule(gpu.device, module, nullptr);
}

// Objects hold a pointer each to their material; the shader follows it and writes the material's colour.
const char* kFollow = R"(#version 450
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require
layout(local_size_x = 1) in;
layout(buffer_reference, std430, buffer_reference_align = 16) readonly buffer Material { vec4 colour; };
struct Object { Material material; uint pad0; uint pad1; };
layout(buffer_reference, std430, buffer_reference_align = 16) readonly buffer Objects { Object o[]; };
layout(buffer_reference, std430, buffer_reference_align = 4) writeonly buffer Out { uint rgba[]; };
layout(push_constant) uniform P { uint64_t objects; uint64_t out_; } p;
void main()
{
    const uint i = gl_GlobalInvocationID.x;
    Objects objects = Objects(p.objects);
    Out(p.out_).rgba[i] = packUnorm4x8(objects.o[i].material.colour);
}
)";

void Follow()
{
    Gpu gpu;
    const size_t mark = g_ids.size();
    Buf materials = MakeBuf(gpu, 4u * 16u), objects = MakeBuf(gpu, 8u * 16u), out = MakeBuf(gpu, 8u * 4u);
    std::printf("    addresses: materials %% 256 = %llu, objects %% 256 = %llu, out %% 256 = %llu, none 0: %s\n",
                (unsigned long long)(materials.address % 256u), (unsigned long long)(objects.address % 256u),
                (unsigned long long)(out.address % 256u), materials.address && objects.address && out.address ? "yes" : "no");
    const float colours[4][4] = {{1, 0, 0, 1}, {0, 1, 0, 1}, {0, 0, 1, 1}, {1, 1, 0, 1}};
    std::memcpy(materials.mapped, colours, sizeof colours);
    for (uint32_t i = 0; i < 8u; ++i)
    {
        const uint64_t at = materials.address + 16u * ((i * 3u) % 4u);   // object i uses material (3i) % 4
        std::memcpy(static_cast<char*>(objects.mapped) + 16u * i, &at, 8u);
    }
    const uint64_t push[2] = {objects.address, out.address};
    Dispatch(gpu, kFollow, push, 16u, 8u);
    const auto* o = static_cast<const uint32_t*>(out.mapped);
    std::string got;
    const char* names[4] = {"red", "green", "blue", "yellow"};
    uint32_t right = 0u;
    for (uint32_t i = 0; i < 8u; ++i)
    {
        const uint32_t want = (i * 3u) % 4u;
        const float* c = colours[want];
        const uint32_t packed = uint32_t(c[0] * 255) | uint32_t(c[1] * 255) << 8 | uint32_t(c[2] * 255) << 16 | uint32_t(c[3] * 255) << 24;
        right += o[i] == packed ? 1u : 0u;
        got += std::string(i ? ", " : "") + names[want];
    }
    std::printf("    objects 0 to 7 point at: %s\n", got.c_str());
    std::printf("    colours the shader wrote that match the material pointed at: %u of 8\n", right);
    Free(gpu, materials);
    Free(gpu, objects);
    Free(gpu, out);
    Said(mark);
}

// A vec3 array, 12 bytes an element on the CPU, read as std430 or as scalar.
const char* kVec3 = R"(#version 450
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout : require
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require
layout(local_size_x = 1) in;
#ifdef SCALAR
layout(buffer_reference, scalar) readonly buffer Points { vec3 p[]; };
#else
layout(buffer_reference, std430) readonly buffer Points { vec3 p[]; };
#endif
layout(buffer_reference, std430) writeonly buffer Out { vec4 v[]; };
layout(push_constant) uniform P { uint64_t points; uint64_t out_; } p;
void main()
{
    const uint i = gl_GlobalInvocationID.x;
    Out(p.out_).v[i] = vec4(Points(p.points).p[i], 0.0);
}
)";

void Vec3(bool scalar)
{
    Gpu gpu;
    const size_t mark = g_ids.size();
    Buf points = MakeBuf(gpu, 4u * 16u), out = MakeBuf(gpu, 4u * 16u);
    const float packed[12] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};   // four points of 12 bytes, as a CPU struct of 3 floats packs them
    std::memcpy(points.mapped, packed, sizeof packed);
    const uint64_t push[2] = {points.address, out.address};
    // SCALAR defined after the #version line, for the scalar layout.
    const std::string text = std::string(kVec3).insert(std::string(kVec3).find('\n') + 1u, scalar ? "#define SCALAR\n" : "");
    Dispatch(gpu, text.c_str(), push, 16u, 4u);
    const auto* v = static_cast<const float*>(out.mapped);
    for (uint32_t i = 0; i < 4u; ++i)
        std::printf("    point %u: (%g, %g, %g), written as (%g, %g, %g)\n", i, v[4 * i], v[4 * i + 1], v[4 * i + 2], packed[3 * i],
                    packed[3 * i + 1], packed[3 * i + 2]);
    Free(gpu, points);
    Free(gpu, out);
    Said(mark);
}

// The push constant block with a uint at 0 and the address after it: the shader's offset of the address, from the GLSL.
const char* kOffset = R"(#version 450
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require
layout(local_size_x = 1) in;
layout(buffer_reference, std430) writeonly buffer Out { uint v[]; };
layout(push_constant) uniform P { uint value; Out out_; } p;
void main() { p.out_.v[0] = p.value; }
)";

void Offset(uint32_t at)
{
    Gpu gpu;
    const size_t mark = g_ids.size();
    Buf out = MakeBuf(gpu, 16u);
    uint8_t push[16] = {};
    const uint32_t value = 77u;
    std::memcpy(push, &value, 4u);
    std::memcpy(push + at, &out.address, 8u);
    Dispatch(gpu, kOffset, push, 16u, 1u);
    std::printf("    the address written at offset %u: the buffer holds %u\n", at, *static_cast<const uint32_t*>(out.mapped));
    Free(gpu, out);
    Said(mark);
}

// Each mistake in making the address, with the layer.
void Mistake(bool usageBit, bool memoryFlag, bool feature)
{
    Gpu gpu(feature);
    const size_t mark = g_ids.size();
    Buf b = MakeBuf(gpu, 64u, usageBit, memoryFlag, true);
    std::printf("    vkGetBufferDeviceAddress returned %s\n", b.address ? "an address" : "0");
    Free(gpu, b);
    Said(mark);
}

// The address of a buffer destroyed, its memory freed, before the dispatch that writes through it.
void Dangling()
{
    Gpu gpu;
    const size_t mark = g_ids.size();
    Buf out = MakeBuf(gpu, 16u);
    const VkDeviceAddress kept = out.address;
    Free(gpu, out);
    uint8_t push[16] = {};
    const uint32_t value = 77u;
    std::memcpy(push, &value, 4u);
    std::memcpy(push + 8, &kept, 8u);
    Dispatch(gpu, kOffset, push, 16u, 1u);
    std::printf("    the dispatch ran and returned\n");
    Said(mark);
}
} // namespace

int main()
{
    Case("1. objects pointing at materials, followed by a shader:", [] { Follow(); }, 60u);
    Case("2. the address in the push constants at offset 8, where the shader reads it:", [] { Offset(8u); }, 60u);
    Case("3. the address at offset 4, after the uint, packed:", [] { Offset(4u); }, 60u);
    Case("4. four vec3 points of 12 bytes, read through std430:", [] { Vec3(false); }, 60u);
    Case("5. the same, read through the scalar layout:", [] { Vec3(true); }, 60u);
    Case("6. a buffer made without SHADER_DEVICE_ADDRESS usage:", [] { Mistake(false, true, true); }, 60u);
    Case("7. memory allocated without the device-address flag:", [] { Mistake(true, false, true); }, 60u);
    Case("8. a device made without bufferDeviceAddress:", [] { Mistake(true, true, false); }, 60u);
    Case("9. the address of a buffer destroyed before the dispatch:", [] { Dangling(); }, 60u);
    return 0;
}
