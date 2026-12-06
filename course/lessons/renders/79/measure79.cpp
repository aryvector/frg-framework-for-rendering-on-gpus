// Lesson 79's measurements, in plain Vulkan with the validation layer: what the device says it can share, memory
// exported as a file descriptor and imported by a second device, in this process and in another, the import's rules as
// the layer checks them, imports of descriptors that are not memory, and what the device says of semaphores and fences.
#include <vulkan/vulkan.h>
#include <shaderc/shaderc.h>

#include <fcntl.h>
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

// An instance and a device with the external memory extensions when asked, the validation layer on.
struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};
    PFN_vkGetMemoryFdKHR getFd{};
    PFN_vkGetMemoryFdPropertiesKHR fdProperties{};

    explicit Gpu(bool external = true)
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
        const char* exts[1] = {VK_KHR_EXTERNAL_MEMORY_FD_EXTENSION_NAME};
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        di.enabledExtensionCount = external ? 1u : 0u;
        di.ppEnabledExtensionNames = exts;
        if (vkCreateDevice(physical, &di, nullptr, &device) != VK_SUCCESS) std::exit(1);
        vkGetDeviceQueue(device, 0u, 0u, &queue);
        getFd = reinterpret_cast<PFN_vkGetMemoryFdKHR>(vkGetDeviceProcAddr(device, "vkGetMemoryFdKHR"));
        fdProperties = reinterpret_cast<PFN_vkGetMemoryFdPropertiesKHR>(vkGetDeviceProcAddr(device, "vkGetMemoryFdPropertiesKHR"));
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





const VkExternalMemoryHandleTypeFlagBits kFd = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;

std::string MemoryFeatures(VkExternalMemoryFeatureFlags f)
{
    std::string s;
    if (f & VK_EXTERNAL_MEMORY_FEATURE_DEDICATED_ONLY_BIT) s += " dedicated-only";
    if (f & VK_EXTERNAL_MEMORY_FEATURE_EXPORTABLE_BIT) s += " exportable";
    if (f & VK_EXTERNAL_MEMORY_FEATURE_IMPORTABLE_BIT) s += " importable";
    return s.empty() ? " none" : s;
}

std::string Hex(const uint8_t* bytes, size_t n)
{
    std::string s;
    char b[3];
    for (size_t k = 0; k < n; ++k) { std::snprintf(b, sizeof(b), "%02x", bytes[k]); s += b; }
    return s;
}

void Support()
{
    Gpu gpu(false);
    VkPhysicalDeviceIDProperties ids{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES};
    VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &ids};
    vkGetPhysicalDeviceProperties2(gpu.physical, &p2);
    std::printf("    deviceUUID %s\n    driverUUID %s\n", Hex(ids.deviceUUID, VK_UUID_SIZE).c_str(),
                Hex(ids.driverUUID, VK_UUID_SIZE).c_str());
    const struct { VkExternalMemoryHandleTypeFlagBits type; const char* name; } mem[3] = {
        {VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT, "OPAQUE_FD"},
        {VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT, "DMA_BUF"},
        {VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT, "OPAQUE_WIN32"}};
    for (const auto& m : mem)
    {
        VkPhysicalDeviceExternalBufferInfo bi{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_BUFFER_INFO};
        bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        bi.handleType = m.type;
        VkExternalBufferProperties bp{VK_STRUCTURE_TYPE_EXTERNAL_BUFFER_PROPERTIES};
        vkGetPhysicalDeviceExternalBufferProperties(gpu.physical, &bi, &bp);
        std::printf("    a storage buffer, %s:%s\n", m.name,
                    MemoryFeatures(bp.externalMemoryProperties.externalMemoryFeatures).c_str());
    }
    VkPhysicalDeviceExternalImageFormatInfo ei{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_IMAGE_FORMAT_INFO};
    ei.handleType = kFd;
    VkPhysicalDeviceImageFormatInfo2 ii{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_FORMAT_INFO_2, &ei};
    ii.format = VK_FORMAT_R8G8B8A8_UNORM;
    ii.type = VK_IMAGE_TYPE_2D;
    ii.tiling = VK_IMAGE_TILING_OPTIMAL;
    ii.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    VkExternalImageFormatProperties ep{VK_STRUCTURE_TYPE_EXTERNAL_IMAGE_FORMAT_PROPERTIES};
    VkImageFormatProperties2 ip{VK_STRUCTURE_TYPE_IMAGE_FORMAT_PROPERTIES_2, &ep};
    const VkResult r = vkGetPhysicalDeviceImageFormatProperties2(gpu.physical, &ii, &ip);
    std::printf("    an RGBA8 image, OPAQUE_FD:%s (%s)\n", MemoryFeatures(ep.externalMemoryProperties.externalMemoryFeatures).c_str(),
                Name(r));
    const struct { VkExternalSemaphoreHandleTypeFlagBits type; const char* name; } sem[3] = {
        {VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_FD_BIT, "OPAQUE_FD"},
        {VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_SYNC_FD_BIT, "SYNC_FD"},
        {VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_WIN32_BIT, "OPAQUE_WIN32"}};
    for (const VkSemaphoreType kind : {VK_SEMAPHORE_TYPE_BINARY, VK_SEMAPHORE_TYPE_TIMELINE})
        for (const auto& t : sem)
        {
            VkSemaphoreTypeCreateInfo ti{VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO};
            ti.semaphoreType = kind;
            VkPhysicalDeviceExternalSemaphoreInfo si{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_SEMAPHORE_INFO, &ti};
            si.handleType = t.type;
            VkExternalSemaphoreProperties sp{VK_STRUCTURE_TYPE_EXTERNAL_SEMAPHORE_PROPERTIES};
            vkGetPhysicalDeviceExternalSemaphoreProperties(gpu.physical, &si, &sp);
            std::printf("    a %s semaphore, %s: features %u%s%s\n", kind == VK_SEMAPHORE_TYPE_BINARY ? "binary" : "timeline",
                        t.name, sp.externalSemaphoreFeatures,
                        (sp.externalSemaphoreFeatures & VK_EXTERNAL_SEMAPHORE_FEATURE_EXPORTABLE_BIT) ? " exportable" : "",
                        (sp.externalSemaphoreFeatures & VK_EXTERNAL_SEMAPHORE_FEATURE_IMPORTABLE_BIT) ? " importable" : "");
        }
    const struct { VkExternalFenceHandleTypeFlagBits type; const char* name; } fence[3] = {
        {VK_EXTERNAL_FENCE_HANDLE_TYPE_OPAQUE_FD_BIT, "OPAQUE_FD"},
        {VK_EXTERNAL_FENCE_HANDLE_TYPE_SYNC_FD_BIT, "SYNC_FD"},
        {VK_EXTERNAL_FENCE_HANDLE_TYPE_OPAQUE_WIN32_BIT, "OPAQUE_WIN32"}};
    for (const auto& t : fence)
    {
        VkPhysicalDeviceExternalFenceInfo fi{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_FENCE_INFO};
        fi.handleType = t.type;
        VkExternalFenceProperties fp{VK_STRUCTURE_TYPE_EXTERNAL_FENCE_PROPERTIES};
        vkGetPhysicalDeviceExternalFenceProperties(gpu.physical, &fi, &fp);
        std::printf("    a fence, %s: features %u\n", t.name, fp.externalFenceFeatures);
    }
    uint32_t n = 0u;
    vkEnumerateDeviceExtensionProperties(gpu.physical, nullptr, &n, nullptr);
    std::vector<VkExtensionProperties> ext(n);
    vkEnumerateDeviceExtensionProperties(gpu.physical, nullptr, &n, ext.data());
    auto listed = [&](const char* name) {
        for (const VkExtensionProperties& e : ext)
            if (std::strcmp(e.extensionName, name) == 0) return "listed";
        return "not listed";
    };
    std::printf("    VK_KHR_external_semaphore: %s; VK_KHR_external_semaphore_fd: %s\n",
                listed(VK_KHR_EXTERNAL_SEMAPHORE_EXTENSION_NAME), listed(VK_KHR_EXTERNAL_SEMAPHORE_FD_EXTENSION_NAME));
    std::printf("    VK_KHR_external_fence: %s; VK_KHR_external_fence_fd: %s\n",
                listed(VK_KHR_EXTERNAL_FENCE_EXTENSION_NAME), listed(VK_KHR_EXTERNAL_FENCE_FD_EXTENSION_NAME));
}

// A buffer of bytes for external memory, its memory exportable as an opaque file descriptor when export is set.
struct Shared
{
    const Gpu* gpu{};
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    VkDeviceSize size{};
    uint32_t type{};
    void Destroy()
    {
        if (buffer) vkDestroyBuffer(gpu->device, buffer, nullptr);
        if (memory) vkFreeMemory(gpu->device, memory, nullptr);
        buffer = VK_NULL_HANDLE;
        memory = VK_NULL_HANDLE;
    }
};

VkBuffer MakeBuffer(const Gpu& gpu, VkDeviceSize bytes, bool external)
{
    VkExternalMemoryBufferCreateInfo xi{VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_BUFFER_CREATE_INFO};
    xi.handleTypes = kFd;
    VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bi.pNext = external ? &xi : nullptr;
    bi.size = bytes;
    bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    VkBuffer b{};
    vkCreateBuffer(gpu.device, &bi, nullptr, &b);
    return b;
}

// Memory of the host-visible type, exported as an opaque file descriptor; 1 to 256 written into it.
Shared Export(const Gpu& gpu, VkDeviceSize bytes, int* fd)
{
    Shared s{&gpu};
    s.buffer = MakeBuffer(gpu, bytes, true);
    VkMemoryRequirements r;
    vkGetBufferMemoryRequirements(gpu.device, s.buffer, &r);
    s.size = r.size;
    s.type = TypeFor(gpu, r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VkExportMemoryAllocateInfo ex{VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO};
    ex.handleTypes = kFd;
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, &ex};
    ai.allocationSize = r.size;
    ai.memoryTypeIndex = s.type;
    vkAllocateMemory(gpu.device, &ai, nullptr, &s.memory);
    vkBindBufferMemory(gpu.device, s.buffer, s.memory, 0u);
    void* p = nullptr;
    vkMapMemory(gpu.device, s.memory, 0u, VK_WHOLE_SIZE, 0u, &p);
    for (uint32_t i = 0; i < bytes / 4u; ++i) static_cast<uint32_t*>(p)[i] = i + 1u;
    vkUnmapMemory(gpu.device, s.memory);
    VkMemoryGetFdInfoKHR gi{VK_STRUCTURE_TYPE_MEMORY_GET_FD_INFO_KHR};
    gi.memory = s.memory;
    gi.handleType = kFd;
    const VkResult got = gpu.getFd(gpu.device, &gi, fd);
    std::printf("    exported: %llu bytes, memory type %u, vkGetMemoryFdKHR %s, an fd %s\n",
                (unsigned long long)s.size, s.type, Name(got), *fd >= 0 ? "given" : "not given");
    return s;
}

// The memory behind fd imported into gpu, bound to a buffer made the same way; reads word 0 and the last, writes 1000
// into word 1. size and type as asked, external saying whether the importing buffer is made for external memory.
bool Import(const Gpu& gpu, int fd, VkDeviceSize bytes, VkDeviceSize size, uint32_t type, bool external)
{
    const VkBuffer buffer = MakeBuffer(gpu, bytes, external);
    VkImportMemoryFdInfoKHR im{VK_STRUCTURE_TYPE_IMPORT_MEMORY_FD_INFO_KHR};
    im.handleType = kFd;
    im.fd = fd;
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, &im};
    ai.allocationSize = size;
    ai.memoryTypeIndex = type;
    VkDeviceMemory memory{};
    const VkResult ar = vkAllocateMemory(gpu.device, &ai, nullptr, &memory);
    std::printf("    the import, %llu bytes, memory type %u: %s\n", (unsigned long long)size, type,
                ar == VK_ERROR_INVALID_EXTERNAL_HANDLE ? "VK_ERROR_INVALID_EXTERNAL_HANDLE" : Name(ar));
    if (ar != VK_SUCCESS) { vkDestroyBuffer(gpu.device, buffer, nullptr); return false; }
    vkBindBufferMemory(gpu.device, buffer, memory, 0u);
    void* p = nullptr;
    vkMapMemory(gpu.device, memory, 0u, VK_WHOLE_SIZE, 0u, &p);
    uint32_t* w = static_cast<uint32_t*>(p);
    std::printf("    read through the import: word 0 %u, word %llu %u\n", w[0], (unsigned long long)(bytes / 4u - 1u),
                w[bytes / 4u - 1u]);
    w[1] = 1000u;
    vkUnmapMemory(gpu.device, memory);
    vkDestroyBuffer(gpu.device, buffer, nullptr);
    vkFreeMemory(gpu.device, memory, nullptr);
    return true;
}

uint32_t Word1(const Shared& s)
{
    void* p = nullptr;
    vkMapMemory(s.gpu->device, s.memory, 0u, VK_WHOLE_SIZE, 0u, &p);
    const uint32_t w = static_cast<uint32_t*>(p)[1];
    vkUnmapMemory(s.gpu->device, s.memory);
    return w;
}

void SameProcess()
{
    const size_t mark = g_ids.size();
    {
        Gpu a, b;
        int fd = -1;
        Shared s = Export(a, 1024u, &fd);
        std::printf("  a second device in this process imports it:\n");
        Import(b, fd, 1024u, s.size, s.type, true);
        std::printf("    word 1, read by the first device after the second wrote it: %u\n", Word1(s));
        s.Destroy();
    }
    Said(mark);
}

void OtherProcess()
{
    const size_t mark = g_ids.size();
    {
        Gpu a;
        int fd = -1;
        Shared s = Export(a, 1024u, &fd);
        std::fflush(stdout);
        const pid_t child = fork();
        if (child == 0)
        {
            std::printf("  another process, with its own instance and device, imports it:\n");
            {
                Gpu b;
                Import(b, fd, 1024u, s.size, s.type, true);
            }
            std::fflush(stdout);
            _exit(g_ids.empty() ? 0 : 3);
        }
        int status = 0;
        waitpid(child, &status, 0);
        close(fd);   // this process's copy: the child's was the one imported
        std::printf("    word 1, read by the exporting process after the other wrote it: %u\n", Word1(s));
        std::printf("    the other process's layer: %s\n", WEXITSTATUS(status) == 0 ? "nothing" : "errors, above");
        s.Destroy();
    }
    Said(mark);
}

// Imports that break a rule: the size, the memory type, the buffer not made for external memory, the fd used twice.
void Rules(int which)
{
    const size_t mark = g_ids.size();
    {
        Gpu a, b;
        int fd = -1;
        Shared s = Export(a, 1024u, &fd);
        if (which == 0) Import(b, fd, 1024u, s.size / 2u, s.type, true);
        if (which == 1)
        {
            VkMemoryFdPropertiesKHR props{VK_STRUCTURE_TYPE_MEMORY_FD_PROPERTIES_KHR};
            const VkResult pr = b.fdProperties(b.device, kFd, fd, &props);
            std::printf("    vkGetMemoryFdPropertiesKHR %s, memoryTypeBits 0x%x\n", Name(pr), props.memoryTypeBits);
        }
        if (which == 2) Import(b, fd, 1024u, s.size, s.type, false);
        if (which == 4)
        {
            const VkDeviceSize size = s.size;
            const uint32_t type = s.type;
            s.Destroy();
            std::printf("    the exporter's buffer and memory destroyed and freed\n");
            Import(b, fd, 1024u, size, type, true);
        }
        if (which == 3)
        {
            Import(b, fd, 1024u, s.size, s.type, true);
            std::printf("  the same file descriptor imported again:\n");
            Import(b, fd, 1024u, s.size, s.type, true);
        }
        if (which == 5 || which == 6)
        {
            // A descriptor that is no memory at all: the read end of a pipe, or (6) a number just closed, so that
            // nothing in this process has it. The exporter's size and type, as a correct import would give them.
            int ends[2] = {-1, -1};
            if (pipe(ends) != 0) std::printf("    pipe() failed\n");
            close(ends[1]);
            if (which == 6) close(ends[0]);
            Import(b, ends[0], 1024u, s.size, s.type, true);
            if (which == 5)
            {
                std::printf("    the pipe's descriptor after the failed import: %s\n",
                            fcntl(ends[0], F_GETFD) != -1 ? "still open, the caller's" : "closed");
                close(ends[0]);
            }
            close(fd);
        }
        s.Destroy();
    }
    Said(mark);
}
} // namespace

int main()
{
    Case("1. what the device says it can share:", [] { Support(); });
    Case("2. exported by one device, imported by another, in one process:", [] { SameProcess(); }, 60u);
    Case("3. exported by one process, imported by another:", [] { OtherProcess(); }, 60u);
    std::printf("imports that break a rule:\n");
    Case("4. half the size:", [] { Rules(0); }, 60u);
    Case("5. vkGetMemoryFdPropertiesKHR asked which memory types the file descriptor allows:", [] { Rules(1); }, 60u);
    Case("6. the buffer made without VkExternalMemoryBufferCreateInfo:", [] { Rules(2); }, 60u);
    Case("7. the file descriptor imported twice:", [] { Rules(3); }, 60u);
    Case("8. the exporter's memory freed before the import:", [] { Rules(4); }, 60u);
    Case("9. a file descriptor that is not memory, a pipe's, with the exporter's size and type:", [] { Rules(5); }, 60u);
    Case("10. a file descriptor number that is closed, with the exporter's size and type:", [] { Rules(6); }, 60u);
    return 0;
}
