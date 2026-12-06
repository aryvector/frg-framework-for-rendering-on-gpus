// Lesson 78's measurements, in plain Vulkan with the validation layer: a shader reading and writing past the range of
// its storage buffer descriptor, on devices made with no robustness, with robustBufferAccess, and with
// robustBufferAccess2; and a descriptor written with no buffer at all, with and without the nullDescriptor feature.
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
            // Layer 1.4.357 begins its message with the call it reports in: "vkCmdDispatch(): ...".
            const size_t call = text.find("():");
            const bool named = call != std::string::npos && call > 0u &&
                               text.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789") == call;
            std::printf("    the layer: %s%s%s\n", key.c_str(), named ? ", in " : "", named ? text.substr(0u, call).c_str() : "");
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
    else if (g_ids.size() - mark > 1u)
    {
        std::printf("    the layer's errors in all: %zu\n", g_ids.size() - mark);
        std::vector<std::pair<std::string, size_t>> counts;      // each VUID with how often it came, in the order they came
        bool repeated = false;
        for (size_t k = mark; k < g_ids.size(); ++k)
        {
            size_t at = 0u;
            while (at < counts.size() && counts[at].first != g_ids[k]) ++at;
            if (at == counts.size()) counts.emplace_back(g_ids[k], 0u);
            repeated = ++counts[at].second > 1u || repeated;
        }
        if (repeated)                                            // each is printed once as it comes: say how often each came
            for (const auto& c : counts) std::printf("        %zu of them %s\n", c.second, c.first.c_str());
    }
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

// What a device is made with: Vulkan 1.0's robustBufferAccess, Vulkan 1.3's robustImageAccess, and
// VK_EXT_robustness2's three features, its structure and extension chained when any of them is asked for.
struct Want
{
    bool rba{}, rba2{}, ria{}, ria2{}, nullDescriptor{};
};

struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};

    explicit Gpu(Want want)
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
        VkPhysicalDeviceRobustness2FeaturesEXT r2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT};
        r2.robustBufferAccess2 = want.rba2 ? VK_TRUE : VK_FALSE;
        r2.robustImageAccess2 = want.ria2 ? VK_TRUE : VK_FALSE;
        r2.nullDescriptor = want.nullDescriptor ? VK_TRUE : VK_FALSE;
        const bool ext2 = want.rba2 || want.ria2 || want.nullDescriptor;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        v13.robustImageAccess = want.ria ? VK_TRUE : VK_FALSE;
        v13.pNext = ext2 ? &r2 : nullptr;
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        f2.features.robustBufferAccess = want.rba ? VK_TRUE : VK_FALSE;
        f2.pNext = &v13;
        const char* robustness2 = VK_EXT_ROBUSTNESS_2_EXTENSION_NAME;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        di.pNext = &f2;
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        di.enabledExtensionCount = ext2 ? 1u : 0u;
        di.ppEnabledExtensionNames = &robustness2;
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
    const Gpu* gpu{};
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    uint32_t* words{};
    Buf(const Gpu& g, VkDeviceSize bytes) : gpu(&g)
    {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = bytes;
        bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        vkCreateBuffer(g.device, &bi, nullptr, &buffer);
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(g.device, buffer, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = TypeFor(g, r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        vkAllocateMemory(g.device, &ai, nullptr, &memory);
        vkBindBufferMemory(g.device, buffer, memory, 0u);
        void* p = nullptr;
        vkMapMemory(g.device, memory, 0u, VK_WHOLE_SIZE, 0u, &p);
        words = static_cast<uint32_t*>(p);
    }
    ~Buf()
    {
        vkDestroyBuffer(gpu->device, buffer, nullptr);
        vkFreeMemory(gpu->device, memory, nullptr);
    }
    Buf(const Buf&) = delete;
    Buf& operator=(const Buf&) = delete;
};

// A compute pipeline over one set of descriptors, recorded and run once; pre records commands before the dispatch.
struct Kernel
{
    const Gpu& gpu;
    VkDescriptorSetLayout setLayout{};
    VkPipelineLayout layout{};
    VkDescriptorPool dpool{};
    VkDescriptorSet set{};
    VkShaderModule module{};
    VkPipeline pipeline{};
    VkCommandPool pool{};

    Kernel(const Gpu& g, const std::vector<VkDescriptorType>& types, const char* glsl) : gpu(g)
    {
        std::vector<VkDescriptorSetLayoutBinding> bind;
        std::vector<VkDescriptorPoolSize> sizes;
        for (uint32_t k = 0; k < types.size(); ++k)
        {
            bind.push_back({k, types[k], 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr});
            sizes.push_back({types[k], 1u});
        }
        VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        li.bindingCount = uint32_t(bind.size());
        li.pBindings = bind.data();
        vkCreateDescriptorSetLayout(g.device, &li, nullptr, &setLayout);
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pli.setLayoutCount = 1u;
        pli.pSetLayouts = &setLayout;
        vkCreatePipelineLayout(g.device, &pli, nullptr, &layout);
        VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        dpi.maxSets = 1u;
        dpi.poolSizeCount = uint32_t(sizes.size());
        dpi.pPoolSizes = sizes.data();
        vkCreateDescriptorPool(g.device, &dpi, nullptr, &dpool);
        VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        dai.descriptorPool = dpool;
        dai.descriptorSetCount = 1u;
        dai.pSetLayouts = &setLayout;
        vkAllocateDescriptorSets(g.device, &dai, &set);
        const std::vector<uint32_t> words = CompileWith(glsl, {});
        VkShaderModuleCreateInfo mci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        mci.codeSize = words.size() * 4u;
        mci.pCode = words.data();
        vkCreateShaderModule(g.device, &mci, nullptr, &module);
        VkComputePipelineCreateInfo cpi{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cpi.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, module, "main", nullptr};
        cpi.layout = layout;
        vkCreateComputePipelines(g.device, VK_NULL_HANDLE, 1u, &cpi, nullptr, &pipeline);
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        vkCreateCommandPool(g.device, &pci, nullptr, &pool);
    }
    void Buffer(uint32_t binding, VkBuffer buffer, VkDeviceSize offset, VkDeviceSize range)
    {
        VkDescriptorBufferInfo info{buffer, offset, range};
        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.dstSet = set;
        w.dstBinding = binding;
        w.descriptorCount = 1u;
        w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        w.pBufferInfo = &info;
        vkUpdateDescriptorSets(gpu.device, 1u, &w, 0u, nullptr);
    }
    template <typename Pre>
    void Run(Pre pre)
    {
        VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cai.commandPool = pool;
        cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cai.commandBufferCount = 1u;
        VkCommandBuffer cb{};
        vkAllocateCommandBuffers(gpu.device, &cai, &cb);
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(cb, &begin);
        pre(cb);
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0u, 1u, &set, 0u, nullptr);
        vkCmdDispatch(cb, 1u, 1u, 1u);
        VkMemoryBarrier host{VK_STRUCTURE_TYPE_MEMORY_BARRIER, nullptr, VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT};
        vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0u, 1u, &host, 0u, nullptr, 0u, nullptr);
        vkEndCommandBuffer(cb);
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1u;
        si.pCommandBuffers = &cb;
        vkQueueSubmit(gpu.queue, 1u, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(gpu.queue);
    }
    ~Kernel()
    {
        vkDestroyCommandPool(gpu.device, pool, nullptr);
        vkDestroyPipeline(gpu.device, pipeline, nullptr);
        vkDestroyShaderModule(gpu.device, module, nullptr);
        vkDestroyDescriptorPool(gpu.device, dpool, nullptr);
        vkDestroyPipelineLayout(gpu.device, layout, nullptr);
        vkDestroyDescriptorSetLayout(gpu.device, setLayout, nullptr);
    }
};

// Binding 0: the data, a range of it; binding 1: the reads; binding 2: the same data as uvec4s, a range of 6 words.
// Invocation i reads word i; invocation 0 also writes 99 to word 20, reads word 20 back through the same descriptor, and
// reads one uvec4, words 4 to 7.
const char* kProbe = R"(#version 450
layout(local_size_x = 32) in;
layout(set = 0, binding = 0) volatile buffer Data { uint v[]; } data;   // volatile: the read-back below is a real load
layout(set = 0, binding = 1) buffer Reads { uint v[]; } reads;
layout(set = 0, binding = 2) buffer Wide { uvec4 v[]; } wide;
void main()
{
    const uint i = gl_LocalInvocationID.x;
    reads.v[i] = data.v[i];
    if (i == 0u)
    {
        data.v[20] = 99u;
        reads.v[37] = data.v[20];   // read back, after the write, by the same invocation
        reads.v[32] = data.v.length();
        const uvec4 w = wide.v[1];
        reads.v[33] = w.x; reads.v[34] = w.y; reads.v[35] = w.z; reads.v[36] = w.w;
    }
}
)";

// A 128-byte buffer of 1 to 32, bound with a range of range bytes (or no buffer at all), read at words 0 to 31.
void Probe(Want want, VkDeviceSize range, bool nullBuffer)
{
    const size_t mark = g_ids.size();                            // the device's own errors count too
    Gpu gpu(want);
    {
        Buf data(gpu, 128u), reads(gpu, 38u * 4u);
        for (uint32_t i = 0; i < 32u; ++i) data.words[i] = i + 1u;
        std::memset(reads.words, 0xEE, 38u * 4u);
        const VkDescriptorType sb = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        Kernel k(gpu, {sb, sb, sb}, kProbe);
        k.Buffer(0u, nullBuffer ? VK_NULL_HANDLE : data.buffer, 0u, nullBuffer ? VK_WHOLE_SIZE : range);
        k.Buffer(1u, reads.buffer, 0u, VK_WHOLE_SIZE);
        k.Buffer(2u, nullBuffer ? VK_NULL_HANDLE : data.buffer, 0u, nullBuffer ? VK_WHOLE_SIZE : 24u);
        k.Run([](VkCommandBuffer) {});
        std::string in, out;
        for (uint32_t i = 0; i < 4u; ++i) in += " " + std::to_string(reads.words[i]);
        for (uint32_t i = 4u; i < 8u; ++i) out += " " + std::to_string(reads.words[i]);
        uint32_t zeros = 0u, same = 0u;
        for (uint32_t i = 4u; i < 32u; ++i) zeros += reads.words[i] == 0u ? 1u : 0u;
        for (uint32_t i = 4u; i < 32u; ++i) same += i != 20u && reads.words[i] == i + 1u ? 1u : 0u;   // word 20 is written to
        std::printf("    words 0 to 3:%s; words 4 to 7:%s; 4 to 31 read as 0: %u of 28\n", in.c_str(), out.c_str(), zeros);
        std::printf("    4 to 31 but 20 (the word written to) read as the buffer's own word, 5 to 32: %u of 27\n", same);
        if (nullBuffer)   // no buffer is bound: what the shader read back is all there is to see of the write
            std::printf("    length(): %u; no buffer for the write to reach; word 20 read back after it: %u\n", reads.words[32],
                        reads.words[37]);
        else
            std::printf("    length(): %u; word 20 after the write: %u\n", reads.words[32], data.words[20]);
        std::printf("    the uvec4 of words 4 to 7, its range 6 words: %u %u %u %u\n", reads.words[33], reads.words[34],
                    reads.words[35], reads.words[36]);
    }
    Said(mark);
}

// A 4 by 4 image of the given format, every texel cleared to 1s, loaded at (1, 1) inside and at (4, 0) and (100, 100)
// outside; or no image at all.
void ImageProbe(Want want, VkFormat format, bool nullImage)
{
    const size_t mark = g_ids.size();                            // the device's own errors count too
    Gpu gpu(want);
    {
        VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ii.imageType = VK_IMAGE_TYPE_2D;
        ii.format = format;
        ii.extent = {4u, 4u, 1u};
        ii.mipLevels = 1u;
        ii.arrayLayers = 1u;
        ii.samples = VK_SAMPLE_COUNT_1_BIT;
        ii.usage = VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        VkImage image{};
        vkCreateImage(gpu.device, &ii, nullptr, &image);
        VkMemoryRequirements r;
        vkGetImageMemoryRequirements(gpu.device, image, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = TypeFor(gpu, r.memoryTypeBits, 0u);
        VkDeviceMemory memory{};
        vkAllocateMemory(gpu.device, &ai, nullptr, &memory);
        vkBindImageMemory(gpu.device, image, memory, 0u);
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = image;
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = format;
        vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        VkImageView view{};
        vkCreateImageView(gpu.device, &vi, nullptr, &view);
        Buf reads(gpu, 12u * 4u);
        std::memset(reads.words, 0xEE, 12u * 4u);
        const bool unorm = format == VK_FORMAT_R8G8B8A8_UNORM;
        std::string glsl = std::string("#version 450\nlayout(local_size_x = 1) in;\n") +
                           (unorm ? "layout(set = 0, binding = 0, rgba8) uniform readonly image2D img;\n"
                                  : "layout(set = 0, binding = 0, r32ui) uniform readonly uimage2D img;\n") +
                           "layout(set = 0, binding = 1) buffer Reads { uint v[]; } reads;\n"
                           "void main()\n{\n    const ivec2 at[3] = ivec2[3](ivec2(1, 1), ivec2(4, 0), ivec2(100, 100));\n"
                           "    for (int k = 0; k < 3; ++k)\n    {\n" +
                           (unorm ? "        const uvec4 t = uvec4(imageLoad(img, at[k]) * 255.0 + 0.5);\n"
                                  : "        const uvec4 t = imageLoad(img, at[k]);\n") +
                           "        reads.v[k * 4] = t.x; reads.v[k * 4 + 1] = t.y; reads.v[k * 4 + 2] = t.z; reads.v[k * 4 + 3] = t.w;\n"
                           "    }\n}\n";
        Kernel k(gpu, {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER}, glsl.c_str());
        VkDescriptorImageInfo info{VK_NULL_HANDLE, nullImage ? VK_NULL_HANDLE : view, VK_IMAGE_LAYOUT_GENERAL};
        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.dstSet = k.set;
        w.dstBinding = 0u;
        w.descriptorCount = 1u;
        w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        w.pImageInfo = &info;
        vkUpdateDescriptorSets(gpu.device, 1u, &w, 0u, nullptr);
        k.Buffer(1u, reads.buffer, 0u, VK_WHOLE_SIZE);
        k.Run([&](VkCommandBuffer cb) {
            VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
            b.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            b.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
            b.newLayout = VK_IMAGE_LAYOUT_GENERAL;
            b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            b.image = image;
            b.subresourceRange = vi.subresourceRange;
            vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0u, 0u, nullptr, 0u, nullptr, 1u, &b);
            VkClearColorValue ones{};
            if (unorm) ones.float32[0] = ones.float32[1] = ones.float32[2] = ones.float32[3] = 1.0f;
            else ones.uint32[0] = ones.uint32[1] = ones.uint32[2] = ones.uint32[3] = 1u;
            vkCmdClearColorImage(cb, image, VK_IMAGE_LAYOUT_GENERAL, &ones, 1u, &vi.subresourceRange);
            b.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            b.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
            b.oldLayout = b.newLayout = VK_IMAGE_LAYOUT_GENERAL;
            vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0u, 0u, nullptr, 0u, nullptr, 1u, &b);
        });
        const char* where[3] = {"(1, 1)", "(4, 0)", "(100, 100)"};
        std::string line = "   ";
        for (uint32_t t = 0; t < 3u; ++t)
            line += std::string(t ? ";" : "") + " " + where[t] + ": " + std::to_string(reads.words[t * 4]) + " " +
                    std::to_string(reads.words[t * 4 + 1]) + " " + std::to_string(reads.words[t * 4 + 2]) + " " +
                    std::to_string(reads.words[t * 4 + 3]);
        std::printf("%s\n", line.c_str());
        vkDestroyImageView(gpu.device, view, nullptr);
        vkDestroyImage(gpu.device, image, nullptr);
        vkFreeMemory(gpu.device, memory, nullptr);
    }
    Said(mark);
}

// Descriptor writes with no resource, checked by the layer at vkUpdateDescriptorSets; nothing is run.
void NullWrites(bool feature, bool noArray = false)
{
    Want want;
    want.nullDescriptor = feature;
    Gpu gpu(want);
    const VkDescriptorType types[9] = {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                                       VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER,
                                       VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT,
                                       VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
                                       VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER};
    VkSamplerCreateInfo sci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    VkSampler sampler{};
    vkCreateSampler(gpu.device, &sci, nullptr, &sampler);
    std::vector<VkDescriptorSetLayoutBinding> bind;
    std::vector<VkDescriptorPoolSize> sizes;
    for (uint32_t k = 0; k < 9u; ++k)
    {
        bind.push_back({k, types[k], 1u, k == 5u ? VkShaderStageFlags(VK_SHADER_STAGE_FRAGMENT_BIT) : VkShaderStageFlags(VK_SHADER_STAGE_COMPUTE_BIT), nullptr});
        sizes.push_back({types[k], 1u});
    }
    VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    li.bindingCount = 9u;
    li.pBindings = bind.data();
    VkDescriptorSetLayout setLayout{};
    vkCreateDescriptorSetLayout(gpu.device, &li, nullptr, &setLayout);
    VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    dpi.maxSets = 1u;
    dpi.poolSizeCount = 9u;
    dpi.pPoolSizes = sizes.data();
    VkDescriptorPool dpool{};
    vkCreateDescriptorPool(gpu.device, &dpi, nullptr, &dpool);
    VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
    dai.descriptorPool = dpool;
    dai.descriptorSetCount = 1u;
    dai.pSetLayouts = &setLayout;
    VkDescriptorSet set{};
    vkAllocateDescriptorSets(gpu.device, &dai, &set);
    auto write = [&](const char* what, uint32_t binding, const VkDescriptorBufferInfo* b, const VkDescriptorImageInfo* i,
                     const VkBufferView* v) {
        const size_t mark = g_from = g_ids.size();
        std::printf("  %s\n", what);
        std::fflush(stdout);                                     // a write the driver crashes in still shows its title
        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.dstSet = set;
        w.dstBinding = binding;
        w.descriptorCount = 1u;
        w.descriptorType = types[binding];
        w.pBufferInfo = b;
        w.pImageInfo = i;
        w.pTexelBufferView = v;
        vkUpdateDescriptorSets(gpu.device, 1u, &w, 0u, nullptr);
        Said(mark);
    };
    const VkDescriptorBufferInfo whole{VK_NULL_HANDLE, 0u, VK_WHOLE_SIZE}, offset{VK_NULL_HANDLE, 16u, VK_WHOLE_SIZE},
        ranged{VK_NULL_HANDLE, 0u, 64u};
    const VkDescriptorImageInfo image{VK_NULL_HANDLE, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    const VkDescriptorImageInfo storage{VK_NULL_HANDLE, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL};
    const VkBufferView view = VK_NULL_HANDLE;
    if (noArray)   // no array at all for the write's type: the driver reads through the null pointer if the call goes on
    {
        write("a storage buffer, descriptorCount 1, pBufferInfo null:", 0u, nullptr, nullptr, nullptr);
        std::printf("    vkUpdateDescriptorSets returned\n");
        std::fflush(stdout);
    }
    else
    {
    write("a storage buffer, offset 0, range VK_WHOLE_SIZE:", 0u, &whole, nullptr, nullptr);
    write("a storage buffer, offset 16:", 0u, &offset, nullptr, nullptr);
    write("a storage buffer, range 64:", 0u, &ranged, nullptr, nullptr);
    write("a uniform buffer, offset 0, range VK_WHOLE_SIZE:", 1u, &whole, nullptr, nullptr);
    write("a dynamic uniform buffer, offset 0, range VK_WHOLE_SIZE:", 6u, &whole, nullptr, nullptr);
    write("a sampled image:", 2u, nullptr, &image, nullptr);
    write("a storage image:", 7u, nullptr, &storage, nullptr);
    write("a storage texel buffer:", 3u, nullptr, nullptr, &view);
    write("a uniform texel buffer:", 8u, nullptr, nullptr, &view);
    const VkDescriptorImageInfo combined{sampler, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    write("a combined image sampler, its sampler given:", 4u, nullptr, &combined, nullptr);
    write("an input attachment:", 5u, nullptr, &image, nullptr);
    }
    vkDestroySampler(gpu.device, sampler, nullptr);
    vkDestroyDescriptorPool(gpu.device, dpool, nullptr);
    vkDestroyDescriptorSetLayout(gpu.device, setLayout, nullptr);
}

void Support()
{
    Gpu gpu(Want{});
    uint32_t layers = 0u;
    vkEnumerateInstanceLayerProperties(&layers, nullptr);
    std::vector<VkLayerProperties> found(layers);
    vkEnumerateInstanceLayerProperties(&layers, found.data());
    for (const VkLayerProperties& l : found)
        if (std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation") == 0)
            std::printf("    the validation layer: %s, written for Vulkan %u.%u.%u\n", l.layerName, VK_API_VERSION_MAJOR(l.specVersion),
                        VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
    VkPhysicalDeviceRobustness2PropertiesEXT r2p{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_PROPERTIES_EXT};
    VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    p2.pNext = &r2p;
    vkGetPhysicalDeviceProperties2(gpu.physical, &p2);
    std::printf("    the GPU: %s, Vulkan %u.%u.%u\n", p2.properties.deviceName, VK_API_VERSION_MAJOR(p2.properties.apiVersion),
                VK_API_VERSION_MINOR(p2.properties.apiVersion), VK_API_VERSION_PATCH(p2.properties.apiVersion));
    VkPhysicalDeviceRobustness2FeaturesEXT r2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT};
    VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
    v13.pNext = &r2;
    VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    f2.pNext = &v13;
    vkGetPhysicalDeviceFeatures2(gpu.physical, &f2);
    std::printf("    robustBufferAccess %u, robustImageAccess %u\n", f2.features.robustBufferAccess, v13.robustImageAccess);
    std::printf("    robustBufferAccess2 %u, robustImageAccess2 %u, nullDescriptor %u\n", r2.robustBufferAccess2,
                r2.robustImageAccess2, r2.nullDescriptor);
    std::printf("    robustStorageBufferAccessSizeAlignment %llu\n", (unsigned long long)r2p.robustStorageBufferAccessSizeAlignment);
    std::printf("    robustUniformBufferAccessSizeAlignment %llu\n", (unsigned long long)r2p.robustUniformBufferAccessSizeAlignment);
    std::printf("    minStorageBufferOffsetAlignment %llu\n",
                (unsigned long long)p2.properties.limits.minStorageBufferOffsetAlignment);
}
} // namespace

int main()
{
    Case("1. the device:", [] { Support(); });
    std::printf("32 words, 1 to 32, bound with a range of 16 bytes; 32 read, 99 written to word 20:\n");
    Case("2. no robustness:", [] { Probe(Want{}, 16u, false); }, 60u);
    Case("3. robustBufferAccess:", [] { Want w; w.rba = true; Probe(w, 16u, false); }, 60u);
    Case("4. robustBufferAccess and robustBufferAccess2:", [] { Want w; w.rba = w.rba2 = true; Probe(w, 16u, false); }, 60u);
    Case("5. robustBufferAccess2 alone:", [] { Want w; w.rba2 = true; Probe(w, 16u, false); }, 60u);
    Case("6. no robustness, the range the whole buffer:", [] { Probe(Want{}, VK_WHOLE_SIZE, false); }, 60u);
    std::printf("the same, the descriptors written with no buffer, VK_NULL_HANDLE:\n");
    Case("7. robustBufferAccess and robustBufferAccess2, nullDescriptor on:", [] {
        Want w; w.rba = w.rba2 = w.nullDescriptor = true; Probe(w, 16u, true); }, 60u);
    Case("8. robustBufferAccess and robustBufferAccess2, nullDescriptor off:", [] {
        Want w; w.rba = w.rba2 = true; Probe(w, 16u, true); }, 60u);
    std::printf("a 4 by 4 image cleared to 1s, loaded at (1, 1), (4, 0) and (100, 100), R G B A:\n");
    for (const VkFormat f : {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R32_UINT})
    {
        const char* name = f == VK_FORMAT_R8G8B8A8_UNORM ? "RGBA8_UNORM, times 255" : "R32_UINT";
        std::printf("  %s:\n", name);
        Case("    9. no robustness:", [f] { ImageProbe(Want{}, f, false); }, 60u);
        Case("    10. robustImageAccess:", [f] { Want w; w.ria = true; ImageProbe(w, f, false); }, 60u);
        Case("    11. robustImageAccess and robustImageAccess2:", [f] { Want w; w.ria = w.ria2 = true; ImageProbe(w, f, false); }, 60u);
        Case("    12. no image, robustImageAccess2 and nullDescriptor on:", [f] { Want w; w.ria2 = w.nullDescriptor = true; ImageProbe(w, f, true); }, 60u);
    }
    std::printf("descriptors written with no resource, the layer at vkUpdateDescriptorSets:\n");
    Case("13. nullDescriptor on:", [] { NullWrites(true); }, 60u);
    Case("14. nullDescriptor off:", [] { NullWrites(false); }, 60u);
    std::printf("a write with no array of infos for its type:\n");
    Case("15. nullDescriptor off:", [] { NullWrites(false, true); }, 60u);
    return 0;
}
