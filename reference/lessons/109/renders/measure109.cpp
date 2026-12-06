// Lesson 109's measurements: four mistakes, each made once with the validation layer's core checks only and once with
// the one tool that sees it switched on through VkValidationFeaturesEXT: a write after a write with no barrier
// (synchronization validation), a shader writing past its buffer (GPU-assisted validation), a value the shader prints
// (debug printf), and a tiny allocation of its own (best practices); then two tools asked for together, tools asked
// for in the environment with no structure and no extension (in either order, twice, each tool, and with the
// manifest's name VK_LAYER_ENABLES set as well), three messages printed whole, the layer's status message, the two
// tools asked for together with a shader that prints, and the warnings a later layer gives about its own settings.
// Every message is named by its ID from the callback data's pMessageIdName, which layers 1.3.275 and 1.4.357 both
// give; the texts differ, and each layout the two use is read here (make.out: 1.3.275; make357.out: 1.4.357).
#include <vulkan/vulkan.h>
#include <shaderc/shaderc.h>

#include <sys/wait.h>
#include <unistd.h>

#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace
{
std::vector<std::string> g_seen;   // each id once a case
bool g_full = false;                // case 7: three messages printed whole, and nothing else
bool g_status = false;              // case 8: the layer's status message, its list of tools turned on
bool g_settings = false;            // case 10: layer 1.4.357's two warnings about its own settings, whole

const char* Severity(VkDebugUtilsMessageSeverityFlagBitsEXT s)
{
    return s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT     ? "error"
           : s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT ? "warning"
           : s & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT    ? "info"
                                                                 : "verbose";
}

// `line`, then `words` after it, wrapped at 86 columns; continuation lines indented by six.
void PrintWrapped(std::string line, const std::string& words)
{
    size_t at = 0u;
    while (at < words.size())
    {
        size_t space = words.find(' ', at);
        if (space == std::string::npos) space = words.size();
        const std::string word = words.substr(at, space - at);
        if (!word.empty() && line.size() + 1u + word.size() > 86u)
        {
            std::printf("%s\n", line.c_str());
            line = "      ";
        }
        if (!word.empty()) line += (line.back() == ' ' ? "" : " ") + word;
        at = space + 1u;
    }
    std::printf("%s\n", line.c_str());
}

// `text` exactly, every space kept, broken at a space before 86 columns; each line indented by four.
void PrintExact(const std::string& text)
{
    std::string line = "    ";
    size_t at = 0u;
    while (at <= text.size())
    {
        size_t space = text.find(' ', at);
        if (space == std::string::npos) space = text.size();
        const std::string word = text.substr(at, space - at);
        if (line.size() > 4u && line.size() + 1u + word.size() > 86u)
        {
            std::printf("%s\n", line.c_str());
            line = "    " + word;
        }
        else
            line += (at == 0u ? "" : " ") + word;
        at = space + 1u;
    }
    std::printf("%s\n\n", line.c_str());
}

// The part of `text` from `from` up to (not including) `to`; empty when `from` is not in it.
std::string Between(const std::string& text, const char* from, const char* to)
{
    const size_t a = text.find(from);
    if (a == std::string::npos) return {};
    const size_t b = text.find(to, a);
    return text.substr(a, b == std::string::npos ? std::string::npos : b - a);
}

// `text` with each line break written as \n and each tab as \t, so that a message of several lines shows on one, as
// its bytes are.
std::string Escaped(const std::string& text)
{
    std::string out;
    for (const char c : text) out += c == '\n' ? std::string("\\n") : c == '\t' ? std::string("\\t") : std::string(1u, c);
    return out;
}

// What some of the messages say beyond their id: each of these is printed every time, with its id.
std::string Detail(const std::string& id, const std::string& text)
{
    if (id == "SYNC-HAZARD-WRITE-AFTER-WRITE") return Between(text, "usage: ", ")");
    if (id == "VUID-vkCmdDispatch-storageBuffers-06936")   // layer 1.4.357's GPU-assisted report
        return Between(text, "size is", "\n") + "; " + Between(text, "Global invocation ID", "\n");
    if (id == "VUID-vkCmdDispatch-None-08613")
        return Between(text, "Descriptor size", " Command buffer") + "; " + Between(text, "Global invocation ID", " Unable");
    if (id == "UNASSIGNED-BestPractices-vkAllocateMemory-small-allocation")
        return Between(text, "a VkDeviceMemory of size", ".") + "; " + Between(text, "current threshold is", ")");
    if (id == "UNASSIGNED-BestPractices-vkBindMemory-small-dedicated-allocation")
        return Between(text, "The required size", ",") + "; " + Between(text, "Current threshold is", ")");
    if (id == "UNASSIGNED-BestPractices-vkCreateInstance-specialuse-extension-debugging") return Between(text, "enable extension ", ",");
    if (id == "UNASSIGNED-BestPractices-vkCreateInstance-deprecated-extension")
        return Between(text, "deprecated extension ", ",") + "; " + Between(text, "deprecated by ", ".");
    return {};
}

// Every message the layer sends, but its notice that it is active and with which tools: its severity and id once, but
// for three ids each time, with what the message adds; a printf message's own words, each line.
VKAPI_ATTR VkBool32 VKAPI_CALL OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* d, void*)
{
    const std::string id = d->pMessageIdName ? d->pMessageIdName : "?";
    const std::string text = d->pMessage ? d->pMessage : "";
    if (id == "CURRENT-VALIDATION-ENABLED")   // layer 1.4.357's status message: a list, one tool a line
    {
        if (g_status)
        {
            g_seen.push_back(id);
            std::printf("    %s:\n", id.c_str());
            PrintExact(Escaped(text));
        }
        return VK_FALSE;
    }
    if (id == "WARNING-CreateInstance-status-message")
    {
        const size_t at = text.find("Current Enables: ");
        if (g_status && at != std::string::npos)
        {
            g_seen.push_back(id);
            std::printf("    %s\n", text.substr(at, text.find('\n', at) - at).c_str());
        }
        return VK_FALSE;
    }
    if (g_settings)
    {
        if (id == "VALIDATION-SETTINGS" || id == "WARNING-Setting-Limit-Adjusted")
        {
            g_seen.push_back(id);
            std::printf("    %s:\n", id.c_str());
            PrintExact(Escaped(text));
        }
        return VK_FALSE;
    }
    if (g_full)
    {
        if (id == "SYNC-HAZARD-WRITE-AFTER-WRITE" ||
            (id == "UNASSIGNED-BestPractices-vkAllocateMemory-small-allocation" && text.find("size 256.") != std::string::npos) ||
            ((id == "WARNING-DEBUG-PRINTF" || id == "VVL-DEBUG-PRINTF") && text.find("invocation 2 ") != std::string::npos))
        {
            g_seen.push_back(id);
            PrintExact(Escaped(text));
        }
        return VK_FALSE;
    }
    if (id.find("printf") != std::string::npos || id.find("PRINTF") != std::string::npos)
    {
        const size_t bar = text.rfind("| ");
        g_seen.push_back(id);
        PrintWrapped(std::string("    ") + Severity(severity) + " " + id + ":", Escaped(bar == std::string::npos ? text : text.substr(bar + 2)));
        std::fflush(stdout);
        return VK_FALSE;
    }
    bool first = true;
    for (const std::string& s : g_seen)
        if (s == id) first = false;
    const std::string detail = Detail(id, text);
    if (!first && detail.empty()) return VK_FALSE;
    if (first)
    {
        g_seen.push_back(id);
        const size_t states = text.find("The Vulkan spec states: ");   // the specification's words, to words.out
        if (states != std::string::npos)
        {
            std::string words = text.substr(states + 24u);
            const size_t link = words.find(" (https://");
            if (link != std::string::npos) words.resize(link);
            std::fprintf(stderr, "%s\n    %s\n", id.c_str(), words.c_str());
        }
    }
    if (first || !detail.empty()) std::printf("    %s %s\n", Severity(severity), id.c_str());
    if (!detail.empty()) PrintWrapped("      ", detail);
    std::fflush(stdout);
    return VK_FALSE;
}

std::vector<uint32_t> Compile(const char* glsl)
{
    shaderc_compiler_t c = shaderc_compiler_initialize();
    shaderc_compile_options_t o = shaderc_compile_options_initialize();
    shaderc_compile_options_set_target_env(o, shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_3);
    shaderc_compilation_result_t r = shaderc_compile_into_spv(c, glsl, std::strlen(glsl), shaderc_compute_shader, "c.comp", "main", o);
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

// Four invocations; invocation i writes 1 at index 100 i of a buffer of 16 words: from invocation 1 on, past its end.
const char* kPastTheEnd = R"(#version 450
layout(local_size_x = 4) in;
layout(std430, set = 0, binding = 0) buffer Words { uint v[]; };
void main() { v[gl_GlobalInvocationID.x * 100u] = 1u; }
)";
// Four invocations, each printing its index and a value.
const char* kPrints = R"(#version 450
#extension GL_EXT_debug_printf : enable
layout(local_size_x = 4) in;
layout(std430, set = 0, binding = 0) buffer Words { uint v[]; };
void main()
{
    v[gl_GlobalInvocationID.x] = gl_GlobalInvocationID.x * 7u;
    debugPrintfEXT("invocation %u wrote %u", gl_GlobalInvocationID.x, gl_GlobalInvocationID.x * 7u);
}
)";

// An instance with the layer and the tools in `enables`, a device, a queue, a pool; a buffer of 16 words.
struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};
    VkCommandPool pool{};
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    VkResult made{};

    explicit Gpu(const std::vector<VkValidationFeatureEnableEXT>& enables)
    {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        const char* layer = "VK_LAYER_KHRONOS_validation";
        const char* exts[2] = {VK_EXT_DEBUG_UTILS_EXTENSION_NAME, VK_EXT_VALIDATION_FEATURES_EXTENSION_NAME};
        VkValidationFeaturesEXT vf{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT};
        vf.enabledValidationFeatureCount = uint32_t(enables.size());
        vf.pEnabledValidationFeatures = enables.data();
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT, &vf};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                             VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        mi.pfnUserCallback = OnMessage;
        if (enables.empty()) mi.pNext = nullptr;   // no tools asked for: no structure, and not its extension
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, &mi};
        ici.pApplicationInfo = &app;
        ici.enabledLayerCount = 1u;
        ici.ppEnabledLayerNames = &layer;
        ici.enabledExtensionCount = enables.empty() ? 1u : 2u;
        ici.ppEnabledExtensionNames = exts;
        made = vkCreateInstance(&ici, nullptr, &instance);
        if (made != VK_SUCCESS) return;
        VkDebugUtilsMessengerCreateInfoEXT later = mi;   // the same, but alone: the features belong to the instance
        later.pNext = nullptr;
        reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"))(
            instance, &later, nullptr, &messenger);
        uint32_t n = 1u;
        vkEnumeratePhysicalDevices(instance, &n, &physical);
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueCount = 1u;
        qi.pQueuePriorities = &priority;
        VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        v12.bufferDeviceAddress = VK_TRUE;   // GPU-assisted validation uses it where it can
        v12.timelineSemaphore = VK_TRUE;
        VkPhysicalDeviceFeatures2 f2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &v12};
        f2.features.fragmentStoresAndAtomics = VK_TRUE;
        f2.features.vertexPipelineStoresAndAtomics = VK_TRUE;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f2};
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        made = vkCreateDevice(physical, &di, nullptr, &device);
        if (made != VK_SUCCESS) return;
        vkGetDeviceQueue(device, 0u, 0u, &queue);
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        vkCreateCommandPool(device, &pci, nullptr, &pool);
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = 64u;
        bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        vkCreateBuffer(device, &bi, nullptr, &buffer);
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(device, buffer, &r);
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(physical, &mp);
        uint32_t type = 0u;
        while (!((r.memoryTypeBits >> type) & 1u) ||
               !(mp.memoryTypes[type].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)) ++type;
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = type;
        vkAllocateMemory(device, &ai, nullptr, &memory);
        vkBindBufferMemory(device, buffer, memory, 0u);
    }
    ~Gpu()
    {
        if (device)
        {
            vkDeviceWaitIdle(device);
            vkDestroyBuffer(device, buffer, nullptr);
            vkFreeMemory(device, memory, nullptr);
            vkDestroyCommandPool(device, pool, nullptr);
            vkDestroyDevice(device, nullptr);
        }
        if (instance)
        {
            if (messenger)
                reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"))(
                    instance, messenger, nullptr);
            vkDestroyInstance(instance, nullptr);
        }
    }
    VkCommandBuffer Begin()
    {
        VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        cai.commandPool = pool;
        cai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cai.commandBufferCount = 1u;
        VkCommandBuffer cb{};
        vkAllocateCommandBuffers(device, &cai, &cb);
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        vkBeginCommandBuffer(cb, &bi);
        return cb;
    }
    void Submit(VkCommandBuffer cb)
    {
        vkEndCommandBuffer(cb);
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1u;
        si.pCommandBuffers = &cb;
        vkQueueSubmit(queue, 1u, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(queue);
    }
    // `glsl` dispatched once, four invocations, at binding 0 the buffer of 16 words; or, with `inBig`, the first 16
    // words of a buffer of 512, so that a write past the descriptor's range still lands in the buffer's own memory.
    void Dispatch(const char* glsl, bool inBig = false)
    {
        VkBuffer big{};
        VkDeviceMemory bigMemory{};
        if (inBig)
        {
            VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
            bi.size = 2048u;
            bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
            vkCreateBuffer(device, &bi, nullptr, &big);
            VkMemoryRequirements r;
            vkGetBufferMemoryRequirements(device, big, &r);
            VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
            ai.allocationSize = r.size;
            ai.memoryTypeIndex = 0u;
            while (!((r.memoryTypeBits >> ai.memoryTypeIndex) & 1u)) ++ai.memoryTypeIndex;
            vkAllocateMemory(device, &ai, nullptr, &bigMemory);
            vkBindBufferMemory(device, big, bigMemory, 0u);
        }
        VkDescriptorSetLayoutBinding b{0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
        VkDescriptorSetLayoutCreateInfo dl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        dl.bindingCount = 1u;
        dl.pBindings = &b;
        VkDescriptorSetLayout setLayout{};
        vkCreateDescriptorSetLayout(device, &dl, nullptr, &setLayout);
        VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pli.setLayoutCount = 1u;
        pli.pSetLayouts = &setLayout;
        VkPipelineLayout layout{};
        vkCreatePipelineLayout(device, &pli, nullptr, &layout);
        const std::vector<uint32_t> words = Compile(glsl);
        VkShaderModuleCreateInfo sm{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        sm.codeSize = words.size() * 4u;
        sm.pCode = words.data();
        VkShaderModule module{};
        vkCreateShaderModule(device, &sm, nullptr, &module);
        VkComputePipelineCreateInfo cp{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cp.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0u, VK_SHADER_STAGE_COMPUTE_BIT, module, "main", nullptr};
        cp.layout = layout;
        VkPipeline pipeline{};
        vkCreateComputePipelines(device, VK_NULL_HANDLE, 1u, &cp, nullptr, &pipeline);
        VkDescriptorPoolSize ps{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u};
        VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        dpi.maxSets = 1u;
        dpi.poolSizeCount = 1u;
        dpi.pPoolSizes = &ps;
        VkDescriptorPool dpool{};
        vkCreateDescriptorPool(device, &dpi, nullptr, &dpool);
        VkDescriptorSetAllocateInfo dsa{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        dsa.descriptorPool = dpool;
        dsa.descriptorSetCount = 1u;
        dsa.pSetLayouts = &setLayout;
        VkDescriptorSet set{};
        vkAllocateDescriptorSets(device, &dsa, &set);
        const VkDescriptorBufferInfo info{inBig ? big : buffer, 0u, inBig ? VkDeviceSize(64u) : VK_WHOLE_SIZE};
        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.dstSet = set;
        w.descriptorCount = 1u;
        w.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        w.pBufferInfo = &info;
        vkUpdateDescriptorSets(device, 1u, &w, 0u, nullptr);
        VkCommandBuffer cb = Begin();
        vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0u, 1u, &set, 0u, nullptr);
        vkCmdDispatch(cb, 1u, 1u, 1u);
        Submit(cb);
        vkDestroyDescriptorPool(device, dpool, nullptr);
        vkDestroyPipeline(device, pipeline, nullptr);
        vkDestroyShaderModule(device, module, nullptr);
        vkDestroyPipelineLayout(device, layout, nullptr);
        vkDestroyDescriptorSetLayout(device, setLayout, nullptr);
        if (inBig)
        {
            vkDestroyBuffer(device, big, nullptr);
            vkFreeMemory(device, bigMemory, nullptr);
        }
    }
};

// Runs body in a child process, which has seconds to finish; says how it ended if not normally, and if nothing was said.
template <typename Body>
void Case(const char* title, Body body, unsigned seconds = 60u)
{
    std::printf("  %s\n", title);
    std::fflush(stdout);
    const pid_t child = fork();
    if (child == 0)
    {
        alarm(seconds);
        g_seen.clear();
        body();
        if (g_seen.empty()) std::printf("    the layer: nothing\n");
        std::fflush(stdout);
        _exit(0);
    }
    int status = 0;
    waitpid(child, &status, 0);
    if (WIFSIGNALED(status)) std::printf("    the process was killed by signal %d\n", WTERMSIG(status));
}

// Whether `layer` (null: the loader and the implicit layers) lists the instance extension `name`.
bool Lists(const char* layer, const char* name)
{
    uint32_t n = 0u;
    vkEnumerateInstanceExtensionProperties(layer, &n, nullptr);
    std::vector<VkExtensionProperties> p(n);
    vkEnumerateInstanceExtensionProperties(layer, &n, p.data());
    for (const VkExtensionProperties& e : p)
        if (std::strcmp(e.extensionName, name) == 0) return true;
    return false;
}

void TwoFills(Gpu& g)
{
    VkCommandBuffer cb = g.Begin();
    vkCmdFillBuffer(cb, g.buffer, 0u, 64u, 1u);
    vkCmdFillBuffer(cb, g.buffer, 0u, 64u, 2u);   // no barrier between the two writes
    g.Submit(cb);
}

void SmallAllocation(Gpu& g)
{
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = 256u;
    ai.memoryTypeIndex = 0u;
    VkDeviceMemory m{};
    vkAllocateMemory(g.device, &ai, nullptr, &m);
    vkFreeMemory(g.device, m, nullptr);
}
} // namespace

int main()
{
    using V = std::vector<VkValidationFeatureEnableEXT>;
    const V none, sync{VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT},
        gpuav{VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT}, printf{VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT},
        best{VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT};
    std::printf("1. Two fills of the same buffer, no barrier between them\n");
    Case("core checks only", [&] { Gpu g(none); TwoFills(g); });
    Case("with synchronization validation", [&] { Gpu g(sync); TwoFills(g); });
    std::printf("2. A shader writing at index 100 i of a buffer of 16 words\n");
    Case("core checks only", [&] { Gpu g(none); g.Dispatch(kPastTheEnd); });
    Case("with GPU-assisted validation", [&] { Gpu g(gpuav); g.Dispatch(kPastTheEnd); });
    std::printf("3. A shader calling debugPrintfEXT\n");
    Case("core checks only", [&] { Gpu g(none); g.Dispatch(kPrints); });
    Case("with debug printf", [&] { Gpu g(printf); g.Dispatch(kPrints); });
    std::printf("4. A memory allocation of 256 bytes\n");
    Case("core checks only", [&] { Gpu g(none); SmallAllocation(g); });
    Case("with best practices", [&] { Gpu g(best); SmallAllocation(g); });
    std::printf("5. GPU-assisted validation and debug printf asked for together\n");
    Case("both, the instance and the device made", [&] {
        Gpu g(V{VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT, VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT});
        std::printf("    vkCreateInstance and vkCreateDevice: %s\n", g.made == VK_SUCCESS ? "VK_SUCCESS" : "failed");
    });
    std::printf("6. No VkValidationFeaturesEXT, nor its extension: the tools named in the environment\n"
                "   variable VK_KHRONOS_VALIDATION_ENABLES, set before the instance is made\n");
    std::printf("  VK_EXT_validation_features listed by the loader: %s; by the layer: %s\n",
                Lists(nullptr, VK_EXT_VALIDATION_FEATURES_EXTENSION_NAME) ? "yes" : "no",
                Lists("VK_LAYER_KHRONOS_validation", VK_EXT_VALIDATION_FEATURES_EXTENSION_NAME) ? "yes" : "no");
    Case("synchronization validation and best practices; the two fills, then the allocation", [&] {
        setenv("VK_KHRONOS_VALIDATION_ENABLES",
               "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT,VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT", 1);
        Gpu g(none);
        TwoFills(g);
        SmallAllocation(g);
    });
    Case("debug printf; the shader that prints", [&] {
        setenv("VK_KHRONOS_VALIDATION_ENABLES", "VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT", 1);
        Gpu g(none);
        g.Dispatch(kPrints);
    });
    Case("the same two, named the other way round; the same work", [&] {
        setenv("VK_KHRONOS_VALIDATION_ENABLES",
               "VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT,VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT", 1);
        Gpu g(none);
        TwoFills(g);
        SmallAllocation(g);
    });
    Case("synchronization validation named twice; the two fills", [&] {
        setenv("VK_KHRONOS_VALIDATION_ENABLES",
               "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT,VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT", 1);
        Gpu g(none);
        TwoFills(g);
    });
    Case("GPU-assisted validation; the shader that writes past the end", [&] {
        setenv("VK_KHRONOS_VALIDATION_ENABLES", "VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT", 1);
        Gpu g(none);
        g.Dispatch(kPastTheEnd);
    });
    Case("the same, the descriptor's range 64 bytes of a buffer of 2048: no write leaves it", [&] {
        setenv("VK_KHRONOS_VALIDATION_ENABLES", "VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT", 1);
        Gpu g(none);
        g.Dispatch(kPastTheEnd, true);
    });
    Case("synchronization validation in VK_LAYER_ENABLES, the manifest's name; the two fills", [&] {
        unsetenv("VK_KHRONOS_VALIDATION_ENABLES");
        setenv("VK_LAYER_ENABLES", "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT", 1);
        Gpu g(none);
        TwoFills(g);
    });
    std::printf("  both names set: VK_LAYER_ENABLES synchronization validation,\n"
                "  VK_KHRONOS_VALIDATION_ENABLES debug printf\n");
    Case("the shader that prints, then the two fills", [&] {
        setenv("VK_LAYER_ENABLES", "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT", 1);
        setenv("VK_KHRONOS_VALIDATION_ENABLES", "VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT", 1);
        Gpu g(none);
        g.Dispatch(kPrints);
        TwoFills(g);
    });
    unsetenv("VK_KHRONOS_VALIDATION_ENABLES");
    std::printf("7. Three messages whole, as the callback's pMessage holds them, broken at a space here\n");
    Case("synchronization validation, debug printf and best practices", [&] {
        g_full = true;
        Gpu g(V{VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT, VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT,
                VK_VALIDATION_FEATURE_ENABLE_BEST_PRACTICES_EXT});
        TwoFills(g);
        g.Dispatch(kPrints);
        SmallAllocation(g);
    });
    std::printf("8. The layer's status message at vkCreateInstance: the tools it turned on\n");
    Case("nothing in the environment", [&] {
        g_status = true;
        unsetenv("VK_KHRONOS_VALIDATION_ENABLES");
        Gpu g(none);
    });
    Case("synchronization validation in VK_KHRONOS_VALIDATION_ENABLES", [&] {
        g_status = true;
        setenv("VK_KHRONOS_VALIDATION_ENABLES", "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT", 1);
        Gpu g(none);
    });
    Case("debug printf in VK_KHRONOS_VALIDATION_ENABLES", [&] {
        g_status = true;
        setenv("VK_KHRONOS_VALIDATION_ENABLES", "VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT", 1);
        Gpu g(none);
    });
    std::printf("9. GPU-assisted validation and debug printf asked for together, the shader that prints\n");
    Case("both in the environment variable", [&] {
        setenv("VK_KHRONOS_VALIDATION_ENABLES",
               "VK_VALIDATION_FEATURE_ENABLE_GPU_ASSISTED_EXT,VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT", 1);
        Gpu g(none);
        g.Dispatch(kPrints);
    });
    unsetenv("VK_KHRONOS_VALIDATION_ENABLES");
    std::printf("10. The warnings about the layer's own settings, whole: GPU-assisted validation, debug printf, the variable\n");
    Case("GPU-assisted validation in the structure, the instance and the device made", [&] {
        g_settings = true;
        Gpu g(gpuav);
    });
    Case("debug printf in the structure, the instance and the device made", [&] {
        g_settings = true;
        Gpu g(printf);
    });
    Case("synchronization validation in VK_KHRONOS_VALIDATION_ENABLES, the instance and the device made", [&] {
        g_settings = true;
        setenv("VK_KHRONOS_VALIDATION_ENABLES", "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT", 1);
        Gpu g(none);
    });
    return 0;
}
