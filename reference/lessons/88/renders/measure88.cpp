// Lesson 88's measurements, in plain Vulkan with the validation layer: where a shader puts each member of a struct in
// a storage buffer, std430 and std140, found by writing a marker into each member of element 1 and looking for it; and
// records written by C++, with and without the padding that rounds them to the shader's stride, read back by a shader;
// and a vec2 and a vec4 after a float, under both rules.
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


// One member: its GLSL type, and how the probe writes its marker k.
struct Member
{
    const char* type;
    const char* write;   // %s is where the member is named; the marker is 1000 + k as a float, or as a uint
};

// Every member of element 1 of an array of the struct gets a marker; the bytes are searched for each one.
void Probe(const std::vector<std::string>& types, const char* layout = "std430")
{
    std::string decl = "struct S {", writes;
    for (size_t k = 0; k < types.size(); ++k)
    {
        const std::string t = types[k], m = "m" + std::to_string(k);
        decl += " " + t + " " + m + ";";
        const std::string f = std::to_string(1000 + k) + ".0", u = std::to_string(1000 + k) + "u";
        if (t == "float") writes += "    r.s[1]." + m + " = " + f + ";\n";
        else if (t == "uint") writes += "    r.s[1]." + m + " = " + u + ";\n";
        else if (t == "int") writes += "    r.s[1]." + m + " = " + std::to_string(1000 + k) + ";\n";
        else if (t == "vec2" || t == "vec3" || t == "vec4") writes += "    r.s[1]." + m + ".x = " + f + ";\n";
        else if (t == "mat4") writes += "    r.s[1]." + m + "[0][0] = " + f + ";\n";
    }
    decl += " };\n";
    const std::string glsl = "#version 450\nlayout(local_size_x = 1) in;\n" + decl + "layout(" + layout +
                             ", set = 0, binding = 0) buffer Records { S s[]; } r;\nvoid main()\n{\n" + writes + "}\n";
    const size_t mark = g_ids.size();
    {
        Gpu gpu(Want{});
        Buf out(gpu, 1024u);
        std::memset(out.words, 0, 1024u);
        Kernel k(gpu, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER}, glsl.c_str());
        k.Buffer(0u, out.buffer, 0u, VK_WHOLE_SIZE);
        k.Run([](VkCommandBuffer) {});
        std::vector<int> at(types.size(), -1);
        for (uint32_t w = 0; w < 256u; ++w)
            for (size_t m = 0; m < types.size(); ++m)
            {
                float f = 0.0f;
                std::memcpy(&f, &out.words[w], 4u);
                const bool isFloat = types[m] != "uint" && types[m] != "int";
                if (at[m] < 0 && (isFloat ? f == float(1000 + m) : out.words[w] == uint32_t(1000 + m))) at[m] = int(w) * 4;
            }
        std::string line = std::string("    ") + layout + ": element 1 at " + std::to_string(at[0]) + "; members at";
        for (size_t m = 0; m < types.size(); ++m) line += std::string(m ? "," : "") + " " + std::to_string(at[m] - at[0]);
        std::printf("%s\n", line.c_str());
    }
    Said(mark);
}

// The scene record as C++ writes it: with the padding to 96 bytes, and without it, 92.
struct Padded
{
    float transform[16];
    float boundsCentre[3];
    float boundsRadius;
    uint32_t firstVertex, vertexCount, material, pad0;
};
struct Unpadded
{
    float transform[16];
    float boundsCentre[3];
    float boundsRadius;
    uint32_t firstVertex, vertexCount, material;
};

// Four records written by C++, read back by a shader: each one's translation, radius and material, and length().
template <typename Record>
void Records()
{
    const char* glsl = R"(#version 450
layout(local_size_x = 4) in;
struct ObjectRecord { mat4 transform; vec3 boundsCentre; float boundsRadius; uint firstVertex; uint vertexCount; uint material; };
layout(std430, set = 0, binding = 0) readonly buffer Scene { ObjectRecord objects[]; } scene;
layout(std430, set = 0, binding = 1) writeonly buffer Out { uint words[]; } o;
void main()
{
    const uint i = gl_LocalInvocationID.x;
    if (i == 0u) o.words[0] = uint(scene.objects.length());
    if (i >= uint(scene.objects.length())) return;
    const ObjectRecord r = scene.objects[i];
    o.words[1u + 4u * i] = floatBitsToUint(r.transform[3][0]);
    o.words[2u + 4u * i] = floatBitsToUint(r.transform[3][1]);
    o.words[3u + 4u * i] = floatBitsToUint(r.boundsRadius);
    o.words[4u + 4u * i] = r.material;
}
)";
    const size_t mark = g_ids.size();
    {
        Gpu gpu(Want{});
        std::vector<Record> records(4u);
        const float tx[4] = {-0.5f, 0.5f, -0.5f, 0.5f}, ty[4] = {-0.5f, -0.5f, 0.5f, 0.5f};
        for (uint32_t i = 0; i < 4u; ++i)
        {
            Record r{};
            for (int c = 0; c < 4; ++c) r.transform[c * 4 + c] = 1.0f;   // identity, column-major
            r.transform[12] = tx[i];
            r.transform[13] = ty[i];
            r.boundsRadius = 0.2f;
            r.material = i;
            records[i] = r;
        }
        const uint32_t bytes = uint32_t(sizeof(Record) * records.size());
        Buf scene(gpu, bytes), out(gpu, 17u * 4u);
        std::memcpy(scene.words, records.data(), bytes);
        std::memset(out.words, 0xFF, 17u * 4u);
        Kernel k(gpu, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER}, glsl);
        k.Buffer(0u, scene.buffer, 0u, VK_WHOLE_SIZE);
        k.Buffer(1u, out.buffer, 0u, VK_WHOLE_SIZE);
        k.Run([](VkCommandBuffer) {});
        std::printf("    sizeof %zu, 4 records, %u bytes; length() on the GPU: %u\n", sizeof(Record), bytes, out.words[0]);
        for (uint32_t i = 0; i < 4u; ++i)
        {
            const uint32_t* w = &out.words[1u + 4u * i];
            if (w[0] == 0xFFFFFFFFu && w[3] == 0xFFFFFFFFu) { std::printf("    object %u: not read\n", i); continue; }
            float x = 0.0f, y = 0.0f, radius = 0.0f;
            std::memcpy(&x, &w[0], 4u);
            std::memcpy(&y, &w[1], 4u);
            std::memcpy(&radius, &w[2], 4u);
            std::printf("    object %u: translation (%g, %g), radius %g, material %u\n", i, x, y, radius, w[3]);
        }
    }
    Said(mark);
}
} // namespace

int main()
{
    std::printf("where a shader puts each member: a marker in each member of element 1, then found:\n");
    Case("1. scalars, a float, a uint and an int:", [] { Probe({"float", "uint", "int"}); }, 60u);
    Case("2. a float, then a vec3:", [] { Probe({"float", "vec3"}); }, 60u);
    Case("3. a vec3, then a float:", [] { Probe({"vec3", "float"}); }, 60u);
    Case("4. two vec3s:", [] { Probe({"vec3", "vec3"}); }, 60u);
    Case("5. a float, then a mat4:", [] { Probe({"float", "mat4"}); }, 60u);
    Case("6. three uints:", [] { Probe({"uint", "uint", "uint"}); }, 60u);
    Case("7. the scene record: mat4, vec3, float, uint, uint, uint:", [] { Probe({"mat4", "vec3", "float", "uint", "uint", "uint"}); }, 60u);
    std::printf("the same structs in a block declared std140:\n");
    Case("8. 1 to 7 again, in order:", [] {
        const std::vector<std::vector<std::string>> all = {{"float", "uint", "int"}, {"float", "vec3"}, {"vec3", "float"},
            {"vec3", "vec3"}, {"float", "mat4"}, {"uint", "uint", "uint"}, {"mat4", "vec3", "float", "uint", "uint", "uint"}};
        for (const auto& t : all) Probe(t, "std140");
    }, 120u);
    std::printf("four records written by C++, read by a shader:\n");
    Case("9. with the padding, 96 bytes:", [] { Records<Padded>(); }, 60u);
    Case("10. without it, 92 bytes:", [] { Records<Unpadded>(); }, 60u);
    std::printf("two more types, under both rules:\n");
    Case("11. a float, then a vec2:", [] { Probe({"float", "vec2"}); Probe({"float", "vec2"}, "std140"); }, 60u);
    Case("12. a float, then a vec4:", [] { Probe({"float", "vec4"}); Probe({"float", "vec4"}, "std140"); }, 60u);
    return 0;
}
