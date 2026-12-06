// Lesson 77's measurements, in plain Vulkan: how fast the course's GPU moves bytes and does arithmetic. Kernels over
// 16 Mi elements, 256 x 256 groups of 256, timed with GPU timestamps, the median of 5 runs: vec4 floats in and out with
// an add, the same four values an element packed into 4 bytes with a multiply and an add, and a kernel doing k fused
// multiply-adds an element, k = 4, 16, 64, 256 and 1024, at the same bytes, the count in the code or pushed.
// With "ir MODE K" (MODE 0, the count in the code; 1, pushed): that one kernel compiled and run once on one group, nothing
// printed; run with GALLIVM_DEBUG=ir, lavapipe prints what it compiled (compiled.sh).
#include <vulkan/vulkan.h>
#include <shaderc/shaderc.h>

#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <array>
#include <csignal>
#include <cstdint>
#include <cstdlib>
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

// @p runs dispatches of @p groups groups of @p glsl, its only input @p push, as push constants: no descriptor set at
// all. Each run timed between two GPU timestamps; the median, in nanoseconds (timestampPeriod is 1 here).
double Dispatch(const Gpu& gpu, const char* glsl, const void* push, uint32_t pushBytes, uint32_t groups, uint32_t runs = 5u,
                uint32_t groupsY = 1u)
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
    VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
    qi.queryType = VK_QUERY_TYPE_TIMESTAMP;
    qi.queryCount = 2u;
    VkQueryPool queries{};
    vkCreateQueryPool(gpu.device, &qi, nullptr, &queries);
    std::vector<double> times;
    for (uint32_t run = 0; run < runs; ++run)
    {
        vkResetCommandPool(gpu.device, pool, 0u);
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(cb, &begin);
        vkCmdResetQueryPool(cb, queries, 0u, 2u);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        vkCmdPushConstants(cb, layout, VK_SHADER_STAGE_COMPUTE_BIT, 0u, pushBytes, push);
        vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, queries, 0u);
        vkCmdDispatch(cb, groups, groupsY, 1u);
        vkCmdWriteTimestamp(cb, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, queries, 1u);
        VkMemoryBarrier host{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT};
        vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0u, 1u, &host, 0u, nullptr, 0u, nullptr);
        vkEndCommandBuffer(cb);
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1u;
        si.pCommandBuffers = &cb;
        vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(gpu.queue);
        uint64_t stamps[2]{};
        vkGetQueryPoolResults(gpu.device, queries, 0u, 2u, sizeof stamps, stamps, 8u, VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
        times.push_back(double(stamps[1] - stamps[0]));
    }
    vkDestroyQueryPool(gpu.device, queries, nullptr);
    std::sort(times.begin(), times.end());
    vkDestroyCommandPool(gpu.device, pool, nullptr);
    vkDestroyPipeline(gpu.device, pipeline, nullptr);
    vkDestroyPipelineLayout(gpu.device, layout, nullptr);
    vkDestroyShaderModule(gpu.device, module, nullptr);
    return times[times.size() / 2u];
}


constexpr uint32_t kCount = 16u << 20;   // elements

// vec4 in, vec4 out: 32 bytes an element moved, one add.
const char* kCopy = R"(#version 450
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require
layout(local_size_x = 256) in;
layout(buffer_reference, std430) readonly buffer In { vec4 v[]; };
layout(buffer_reference, std430) writeonly buffer Out { vec4 v[]; };
layout(push_constant) uniform P { uint64_t in_; uint64_t out_; } p;
void main() { const uint i = (gl_WorkGroupID.y * gl_NumWorkGroups.x + gl_WorkGroupID.x) * 256u + gl_LocalInvocationID.x; Out(p.out_).v[i] = In(p.in_).v[i] + vec4(1.0); }
)";

// The same four values packed into 4 bytes: 8 bytes an element moved, and not the same arithmetic: a multiply and an
// add on each value, between an unpack and a pack.
const char* kPacked = R"(#version 450
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require
layout(local_size_x = 256) in;
layout(buffer_reference, std430) readonly buffer In { uint v[]; };
layout(buffer_reference, std430) writeonly buffer Out { uint v[]; };
layout(push_constant) uniform P { uint64_t in_; uint64_t out_; } p;
void main()
{
    const uint i = (gl_WorkGroupID.y * gl_NumWorkGroups.x + gl_WorkGroupID.x) * 256u + gl_LocalInvocationID.x;
    Out(p.out_).v[i] = packUnorm4x8(unpackUnorm4x8(In(p.in_).v[i]) * 0.5 + 0.25);
}
)";

// One float in, one out, 8 bytes an element, and K dependent fused multiply-adds on 4 independent chains.
const char* kIntensity = R"(#version 450
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require
layout(local_size_x = 256) in;
layout(buffer_reference, std430) readonly buffer In { float v[]; };
layout(buffer_reference, std430) writeonly buffer Out { float v[]; };
layout(push_constant) uniform P { uint64_t in_; uint64_t out_; } p;
void main()
{
    const uint i = (gl_WorkGroupID.y * gl_NumWorkGroups.x + gl_WorkGroupID.x) * 256u + gl_LocalInvocationID.x;
    vec4 a = vec4(In(p.in_).v[i]);
    for (int k = 0; k < K / 4; ++k) a = fma(a, vec4(0.999, 0.998, 0.997, 0.996), vec4(0.001));
    Out(p.out_).v[i] = a.x + a.y + a.z + a.w;
}
)";

// The same, the count from a push constant: a loop the compiler cannot unroll ahead of time.
const char* kIntensityPushed = R"(#version 450
#extension GL_EXT_buffer_reference : require
#extension GL_EXT_shader_explicit_arithmetic_types_int64 : require
layout(local_size_x = 256) in;
layout(buffer_reference, std430) readonly buffer In { float v[]; };
layout(buffer_reference, std430) writeonly buffer Out { float v[]; };
layout(push_constant) uniform P { uint64_t in_; uint64_t out_; uint fmas; } p;
void main()
{
    const uint i = (gl_WorkGroupID.y * gl_NumWorkGroups.x + gl_WorkGroupID.x) * 256u + gl_LocalInvocationID.x;
    vec4 a = vec4(In(p.in_).v[i]);
    for (uint k = 0u; k < p.fmas / 4u; ++k) a = fma(a, vec4(0.999, 0.998, 0.997, 0.996), vec4(0.001));
    Out(p.out_).v[i] = a.x + a.y + a.z + a.w;
}
)";

void Bandwidth()
{
    Gpu gpu;
    const size_t mark = g_ids.size();
    Buf in = MakeBuf(gpu, VkDeviceSize(kCount) * 16u), out = MakeBuf(gpu, VkDeviceSize(kCount) * 16u);
    const uint64_t push[2] = {in.address, out.address};
    const double copy = Dispatch(gpu, kCopy, push, 16u, 256u, 5u, kCount / 65536u);
    const double packed = Dispatch(gpu, kPacked, push, 16u, 256u, 5u, kCount / 65536u);
    const double mib = double(kCount) / (1024.0 * 1024.0);
    std::printf("    vec4 floats, 32 bytes an element:  %7.2f ms, %6.2f GB/s\n", copy / 1e6, kCount * 32.0 / copy);
    std::printf("    packed, 8 bytes an element:        %7.2f ms, %6.2f GB/s\n", packed / 1e6, kCount * 8.0 / packed);
    std::printf("    %.0f Mi elements; the packed kernel took %.2f of the vec4 kernel's time\n", mib, packed / copy);
    Free(gpu, in);
    Free(gpu, out);
    Said(mark);
}

void Intensity(bool pushed)
{
    Gpu gpu;
    const size_t mark = g_ids.size();
    Buf in = MakeBuf(gpu, VkDeviceSize(kCount) * 4u), out = MakeBuf(gpu, VkDeviceSize(kCount) * 4u);
    const uint64_t push[2] = {in.address, out.address};
    std::printf("    FMAs an element  FLOPs a byte     time     GFLOP/s   GB/s\n");
    for (int k : {4, 16, 64, 256, 1024})
    {
        const std::string glsl = std::string(kIntensity).insert(std::string(kIntensity).find('\n') + 1u,
                                                                "#define K " + std::to_string(k) + "\n");
        const uint64_t pushK[3] = {in.address, out.address, uint64_t(k)};   // fmas, as a uint, in the low half
        const double ns = pushed ? Dispatch(gpu, kIntensityPushed, pushK, 24u, 256u, 5u, kCount / 65536u)
                                 : Dispatch(gpu, glsl.c_str(), push, 16u, 256u, 5u, kCount / 65536u);
        const double flops = double(kCount) * k * 2.0;   // an FMA is two
        std::printf("    %14d  %12.2f  %7.2f ms  %8.2f  %6.2f\n", k, k * 2.0 / 8.0, ns / 1e6, flops / ns, kCount * 8.0 / ns);
    }
    Free(gpu, in);
    Free(gpu, out);
    Said(mark);
}

// For compiled.sh: one intensity kernel compiled and run once, on one group. mode 0: the count in the code; 1: pushed.
void Compiled(int mode, int k)
{
    Gpu gpu;
    Buf in = MakeBuf(gpu, 256u * 4u), out = MakeBuf(gpu, 256u * 4u);
    const uint64_t push[2] = {in.address, out.address};
    const uint64_t pushK[3] = {in.address, out.address, uint64_t(k)};
    const std::string glsl = std::string(kIntensity).insert(std::string(kIntensity).find('\n') + 1u,
                                                            "#define K " + std::to_string(k) + "\n");
    if (mode == 1) Dispatch(gpu, kIntensityPushed, pushK, 24u, 1u, 1u, 1u);
    else Dispatch(gpu, glsl.c_str(), push, 16u, 1u, 1u, 1u);
    Free(gpu, in);
    Free(gpu, out);
}
} // namespace

int main(int argc, char** argv)
{
    if (argc == 4 && std::string(argv[1]) == "ir")
    {
        Compiled(std::atoi(argv[2]), std::atoi(argv[3]));
        return 0;
    }
    Case("1. moving bytes: the same values as vec4 floats and packed:", [] { Bandwidth(); }, 300u);
    Case("2. arithmetic: 8 bytes an element, more and more FMAs:", [] { Intensity(false); }, 600u);
    Case("3. the same, the count of FMAs from a push constant:", [] { Intensity(true); }, 900u);
    return 0;
}
