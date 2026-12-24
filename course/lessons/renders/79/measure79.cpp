// Lesson 79's measurements, in plain Vulkan with the validation layer: what the GPU says it can share, memory exported
// as a Windows NT handle and imported by a second device, imports that break a rule, handles that are no memory, and
// what the GPU says of semaphores and fences. Each device has an instance of its own, as two programs would.
// The messenger listens to errors only and answers VK_FALSE: a call the layer reports still goes on to the driver, so
// what the GPU then does can be seen. Every read and write of the shared memory is the GPU's (vkCmdUpdateBuffer, then a
// copy into a buffer the CPU can map): on this GPU a buffer made for export allows no memory type the CPU can map.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifdef _WIN32
#include <windows.h>
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_win32.h>
#else
#include <fcntl.h>
#include <sys/eventfd.h>
#include <unistd.h>
#include <vulkan/vulkan.h>
#endif

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace
{
#ifdef _WIN32
#define OS(windows, linux) windows
const VkExternalMemoryHandleTypeFlagBits kOpaque = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT;
#define GET "vkGetMemoryWin32HandleKHR"
#define PROPERTIES "vkGetMemoryWin32HandlePropertiesKHR"
using GetHandle = PFN_vkGetMemoryWin32HandleKHR;
using GetProperties = PFN_vkGetMemoryWin32HandlePropertiesKHR;
using GetInfo = VkMemoryGetWin32HandleInfoKHR;
using ImportInfo = VkImportMemoryWin32HandleInfoKHR;
using HandleProperties = VkMemoryWin32HandlePropertiesKHR;
const HANDLE kNone = nullptr;
HANDLE MakeEvent() { return CreateEventW(nullptr, TRUE, FALSE, nullptr); }
#else   // Linux: the handle is a file descriptor
#define OS(windows, linux) linux
using HANDLE = int;
const VkExternalMemoryHandleTypeFlagBits kOpaque = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;
#define GET "vkGetMemoryFdKHR"
#define PROPERTIES "vkGetMemoryFdPropertiesKHR"
using GetHandle = PFN_vkGetMemoryFdKHR;
using GetProperties = PFN_vkGetMemoryFdPropertiesKHR;
using GetInfo = VkMemoryGetFdInfoKHR;
using ImportInfo = VkImportMemoryFdInfoKHR;
using HandleProperties = VkMemoryFdPropertiesKHR;
const HANDLE kNone = -1;
HANDLE MakeEvent() { return eventfd(0u, 0); }
void CloseHandle(HANDLE h) { close(h); }
#endif
const VkBufferUsageFlags kUsage =
    VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;

std::vector<std::string> g_ids;                             // the layer's errors, in order
std::vector<std::string> g_seen;                            // each VUID once, its words written to standard error

VKAPI_ATTR VkBool32 VKAPI_CALL OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    const std::string id = data->pMessageIdName ? data->pMessageIdName : "?";
    const std::string text = data->pMessage ? data->pMessage : "";
    g_ids.push_back(id);
    std::printf("    the layer: %s\n", id.c_str());
    std::fflush(stdout);
    bool seen = false;
    for (const std::string& s : g_seen) seen = seen || s == id;
    if (!seen)
    {
        g_seen.push_back(id);
        std::fprintf(stderr, "%s\n    %s\n", id.c_str(), text.c_str());
        std::fflush(stderr);
    }
    return VK_FALSE;
}

void Said(size_t mark)
{
    if (g_ids.size() == mark) std::printf("    the layer: nothing\n");
}

const char* Name(VkResult r)
{
    switch (r)
    {
        case VK_SUCCESS: return "VK_SUCCESS";
        case VK_ERROR_INVALID_EXTERNAL_HANDLE: return "VK_ERROR_INVALID_EXTERNAL_HANDLE";
        case VK_ERROR_OUT_OF_DEVICE_MEMORY: return "VK_ERROR_OUT_OF_DEVICE_MEMORY";
        case VK_ERROR_OUT_OF_HOST_MEMORY: return "VK_ERROR_OUT_OF_HOST_MEMORY";
        case VK_ERROR_INITIALIZATION_FAILED: return "VK_ERROR_INITIALIZATION_FAILED";
        case VK_ERROR_DEVICE_LOST: return "VK_ERROR_DEVICE_LOST";
        case VK_ERROR_UNKNOWN: return "VK_ERROR_UNKNOWN";
        default: return "another VkResult";
    }
}

std::string MemoryFeatures(VkExternalMemoryFeatureFlags f)
{
    std::string s;
    if (f & VK_EXTERNAL_MEMORY_FEATURE_EXPORTABLE_BIT) s += " exportable";
    if (f & VK_EXTERNAL_MEMORY_FEATURE_IMPORTABLE_BIT) s += " importable";
    if (f & VK_EXTERNAL_MEMORY_FEATURE_DEDICATED_ONLY_BIT) s += " dedicated-only";
    return s.empty() ? " none" : s;
}

std::string SyncFeatures(uint32_t f)   // the semaphore's and the fence's bits have the same values
{
    std::string s;
    if (f & VK_EXTERNAL_SEMAPHORE_FEATURE_EXPORTABLE_BIT) s += " exportable";
    if (f & VK_EXTERNAL_SEMAPHORE_FEATURE_IMPORTABLE_BIT) s += " importable";
    return s.empty() ? " none" : s;
}

std::string Hex(const uint8_t* bytes)
{
    std::string s;
    char two[3];
    for (int k = 0; k < VK_UUID_SIZE; ++k)
    {
        std::snprintf(two, sizeof two, "%02x", bytes[k]);
        s += two;
    }
    return s;
}

// An instance of its own and a device, with VK_KHR_external_memory_win32 when asked, the validation layer on.
struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};
    VkCommandPool pool{};
    GetHandle getHandle{};
    GetProperties handleProperties{};

    explicit Gpu(bool sharing = true)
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
        qi.queueFamilyIndex = 0u;   // family 0 draws, computes and copies
        qi.queueCount = 1u;
        qi.pQueuePriorities = &priority;
        VkPhysicalDeviceSynchronization2Features sync2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SYNCHRONIZATION_2_FEATURES};
        sync2.synchronization2 = VK_TRUE;
        const char* exts[1] = {OS(VK_KHR_EXTERNAL_MEMORY_WIN32_EXTENSION_NAME, VK_KHR_EXTERNAL_MEMORY_FD_EXTENSION_NAME)};
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        di.pNext = &sync2;
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        di.enabledExtensionCount = sharing ? 1u : 0u;
        di.ppEnabledExtensionNames = exts;
        if (vkCreateDevice(physical, &di, nullptr, &device) != VK_SUCCESS) std::exit(1);
        vkGetDeviceQueue(device, 0u, 0u, &queue);
        VkCommandPoolCreateInfo pi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        pi.queueFamilyIndex = 0u;
        vkCreateCommandPool(device, &pi, nullptr, &pool);
        getHandle = reinterpret_cast<GetHandle>(vkGetDeviceProcAddr(device, GET));
        handleProperties = reinterpret_cast<GetProperties>(vkGetDeviceProcAddr(device, PROPERTIES));
    }
    ~Gpu()
    {
        vkDeviceWaitIdle(device);
        vkDestroyCommandPool(device, pool, nullptr);
        vkDestroyDevice(device, nullptr);
        reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"))(
            instance, messenger, nullptr);
        vkDestroyInstance(instance, nullptr);
    }
    Gpu(const Gpu&) = delete;
    Gpu& operator=(const Gpu&) = delete;

    // Records body into a command buffer, submits it, and waits for the GPU to finish it.
    void Run(const std::function<void(VkCommandBuffer)>& body)
    {
        VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        ai.commandPool = pool;
        ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        ai.commandBufferCount = 1u;
        VkCommandBuffer cb{};
        vkAllocateCommandBuffers(device, &ai, &cb);
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        vkBeginCommandBuffer(cb, &bi);
        body(cb);
        vkEndCommandBuffer(cb);
        VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        si.commandBufferCount = 1u;
        si.pCommandBuffers = &cb;
        vkQueueSubmit(queue, 1u, &si, VK_NULL_HANDLE);
        vkQueueWaitIdle(queue);
        vkFreeCommandBuffers(device, pool, 1u, &cb);
    }

    uint32_t FirstType(uint32_t bits, VkMemoryPropertyFlags want) const
    {
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(physical, &mp);
        for (uint32_t t = 0; t < mp.memoryTypeCount; ++t)
            if (((bits >> t) & 1u) && (mp.memoryTypes[t].propertyFlags & want) == want) return t;
        return UINT32_MAX;
    }

    VkBuffer Buffer(VkBufferUsageFlags usage, bool external) const
    {
        VkExternalMemoryBufferCreateInfo x{VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_BUFFER_CREATE_INFO};
        x.handleTypes = kOpaque;
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.pNext = external ? &x : nullptr;
        bi.size = 1024u;
        bi.usage = usage;
        VkBuffer b{};
        vkCreateBuffer(device, &bi, nullptr, &b);
        return b;
    }
};

// A barrier on the whole buffer that hands it between queue families (VK_QUEUE_FAMILY_EXTERNAL: another device).
void Hand(VkCommandBuffer cb, VkBuffer buffer, uint32_t from, uint32_t to, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess,
          VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess)
{
    VkBufferMemoryBarrier2 b{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2};
    b.srcStageMask = srcStage;
    b.srcAccessMask = srcAccess;
    b.dstStageMask = dstStage;
    b.dstAccessMask = dstAccess;
    b.srcQueueFamilyIndex = from;
    b.dstQueueFamilyIndex = to;
    b.buffer = buffer;
    b.size = VK_WHOLE_SIZE;
    VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    d.bufferMemoryBarrierCount = 1u;
    d.pBufferMemoryBarriers = &b;
    vkCmdPipelineBarrier2(cb, &d);
}

const VkPipelineStageFlags2 kCopy = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT;

// The 256 words of the shared buffer as g's GPU sees them: taken from VK_QUEUE_FAMILY_EXTERNAL, copied into a buffer the
// CPU can map. write1000, when set, then writes 1000 into word 1; the buffer goes back to VK_QUEUE_FAMILY_EXTERNAL.
std::vector<uint32_t> Words(Gpu& g, VkBuffer shared, bool write1000 = false)
{
    const VkBuffer seen = g.Buffer(VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
    VkMemoryRequirements r;
    vkGetBufferMemoryRequirements(g.device, seen, &r);
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.allocationSize = r.size;
    ai.memoryTypeIndex = g.FirstType(r.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VkDeviceMemory m{};
    vkAllocateMemory(g.device, &ai, nullptr, &m);
    vkBindBufferMemory(g.device, seen, m, 0u);
    const uint32_t thousand = 1000u;
    g.Run([&](VkCommandBuffer cb) {
        Hand(cb, shared, VK_QUEUE_FAMILY_EXTERNAL, 0u, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, kCopy,
             VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT);
        const VkBufferCopy all{0u, 0u, 1024u};
        vkCmdCopyBuffer(cb, shared, seen, 1u, &all);
        if (write1000)
        {
            Hand(cb, shared, VK_QUEUE_FAMILY_IGNORED, VK_QUEUE_FAMILY_IGNORED, kCopy, VK_ACCESS_2_NONE, kCopy,
                 VK_ACCESS_2_TRANSFER_WRITE_BIT);
            vkCmdUpdateBuffer(cb, shared, 4u, 4u, &thousand);
        }
        Hand(cb, shared, 0u, VK_QUEUE_FAMILY_EXTERNAL, kCopy, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_NONE,
             VK_ACCESS_2_NONE);
        VkMemoryBarrier2 host{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        host.srcStageMask = kCopy;
        host.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        host.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
        host.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
        VkDependencyInfo d{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        d.memoryBarrierCount = 1u;
        d.pMemoryBarriers = &host;
        vkCmdPipelineBarrier2(cb, &d);
    });
    void* p = nullptr;
    vkMapMemory(g.device, m, 0u, VK_WHOLE_SIZE, 0u, &p);
    std::vector<uint32_t> words(static_cast<const uint32_t*>(p), static_cast<const uint32_t*>(p) + 256);
    vkUnmapMemory(g.device, m);
    vkDestroyBuffer(g.device, seen, nullptr);
    vkFreeMemory(g.device, m, nullptr);
    return words;
}

// Memory exported by a's device: a 1024-byte buffer made for OPAQUE_WIN32, its memory allocated for export, the values
// 1 to 256 written into its 256 words by a's GPU, the buffer handed to VK_QUEUE_FAMILY_EXTERNAL, and the NT handle.
struct Export
{
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    VkDeviceSize size{0u};
    uint32_t type{0u};
    HANDLE handle{kNone};
};

Export MakeExport(Gpu& a)
{
    Export e;
    e.buffer = a.Buffer(kUsage, true);
    VkMemoryRequirements r;
    vkGetBufferMemoryRequirements(a.device, e.buffer, &r);
    e.size = r.size;
    e.type = a.FirstType(r.memoryTypeBits, 0u);
    VkExportMemoryAllocateInfo x{VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO};
    x.handleTypes = kOpaque;
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.pNext = &x;
    ai.allocationSize = e.size;
    ai.memoryTypeIndex = e.type;
    vkAllocateMemory(a.device, &ai, nullptr, &e.memory);
    vkBindBufferMemory(a.device, e.buffer, e.memory, 0u);
    std::vector<uint32_t> words(256u);
    for (uint32_t i = 0; i < 256u; ++i) words[i] = i + 1u;
    a.Run([&](VkCommandBuffer cb) {
        vkCmdUpdateBuffer(cb, e.buffer, 0u, 1024u, words.data());
        Hand(cb, e.buffer, 0u, VK_QUEUE_FAMILY_EXTERNAL, kCopy, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_NONE,
             VK_ACCESS_2_NONE);
    });
    GetInfo gi{OS(VK_STRUCTURE_TYPE_MEMORY_GET_WIN32_HANDLE_INFO_KHR, VK_STRUCTURE_TYPE_MEMORY_GET_FD_INFO_KHR)};
    gi.memory = e.memory;
    gi.handleType = kOpaque;
    const VkResult got = a.getHandle(a.device, &gi, &e.handle);
    std::printf("    exported: %llu bytes, memory type %u, " GET " %s, %s\n", (unsigned long long)e.size,
                e.type, Name(got), e.handle != kNone ? "a handle given" : "no handle");
    return e;
}

void Free(Gpu& a, Export& e)
{
    if (e.buffer) vkDestroyBuffer(a.device, e.buffer, nullptr);
    if (e.memory) vkFreeMemory(a.device, e.memory, nullptr);
    if (e.handle != kNone) CloseHandle(e.handle);
    e = Export{};
}

VkDeviceMemory Import(Gpu& b, HANDLE handle, VkDeviceSize size, uint32_t type, VkResult* result = nullptr)
{
    ImportInfo ii{OS(VK_STRUCTURE_TYPE_IMPORT_MEMORY_WIN32_HANDLE_INFO_KHR, VK_STRUCTURE_TYPE_IMPORT_MEMORY_FD_INFO_KHR)};
    ii.handleType = kOpaque;
#ifdef _WIN32
    ii.handle = handle;
#else   // an import that succeeds takes the descriptor: it is given a copy (a closed one cannot be copied)
    const int copy = dup(handle);
    ii.fd = copy >= 0 ? copy : handle;
#endif
    VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    ai.pNext = &ii;
    ai.allocationSize = size;
    ai.memoryTypeIndex = type;
    VkDeviceMemory m{};
    const VkResult r = vkAllocateMemory(b.device, &ai, nullptr, &m);
    std::printf("    the import, %llu bytes, memory type %u: %s\n", (unsigned long long)size, type, Name(r));
    if (result) *result = r;
#ifndef _WIN32
    if (r != VK_SUCCESS && copy >= 0) close(copy);
#endif
    return r == VK_SUCCESS ? m : VK_NULL_HANDLE;
}

bool StillOpen(HANDLE h)
{
#ifdef _WIN32
    DWORD flags = 0;
    return GetHandleInformation(h, &flags) != 0;
#else
    return fcntl(h, F_GETFD) != -1;
#endif
}
} // namespace

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    {
        std::printf("1. what the GPU says it can share:\n");
        Gpu g(false);
        VkPhysicalDeviceIDProperties id{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES};
        VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &id};
        vkGetPhysicalDeviceProperties2(g.physical, &p2);
        std::printf("    %s\n", p2.properties.deviceName);
        std::printf("    deviceUUID %s\n    driverUUID %s\n", Hex(id.deviceUUID).c_str(), Hex(id.driverUUID).c_str());
        const std::pair<VkExternalMemoryHandleTypeFlagBits, const char*> memoryTypes[] = {
            {VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_BIT, "OPAQUE_WIN32"},
            {VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_WIN32_KMT_BIT, "OPAQUE_WIN32_KMT"},
            {VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT, "OPAQUE_FD"},
            {VK_EXTERNAL_MEMORY_HANDLE_TYPE_DMA_BUF_BIT_EXT, "DMA_BUF"}};
        for (const auto& [type, name] : memoryTypes)
        {
            VkPhysicalDeviceExternalBufferInfo bi{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_BUFFER_INFO};
            bi.usage = kUsage;
            bi.handleType = type;
            VkExternalBufferProperties bp{VK_STRUCTURE_TYPE_EXTERNAL_BUFFER_PROPERTIES};
            vkGetPhysicalDeviceExternalBufferProperties(g.physical, &bi, &bp);
            std::printf("    a storage buffer, %s:%s\n", name,
                        MemoryFeatures(bp.externalMemoryProperties.externalMemoryFeatures).c_str());
        }
        const std::pair<VkExternalSemaphoreHandleTypeFlagBits, const char*> semaphoreTypes[] = {
            {VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_WIN32_BIT, "OPAQUE_WIN32"},
            {VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_WIN32_KMT_BIT, "OPAQUE_WIN32_KMT"},
            {VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_D3D12_FENCE_BIT, "D3D12_FENCE"},
            {VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_FD_BIT, "OPAQUE_FD"},
            {VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_SYNC_FD_BIT, "SYNC_FD"}};
        for (const bool timeline : {false, true})
            for (const auto& [type, name] : semaphoreTypes)
            {
                VkSemaphoreTypeCreateInfo ti{VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO};
                ti.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
                VkPhysicalDeviceExternalSemaphoreInfo si{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_SEMAPHORE_INFO};
                si.pNext = timeline ? &ti : nullptr;
                si.handleType = type;
                VkExternalSemaphoreProperties sp{VK_STRUCTURE_TYPE_EXTERNAL_SEMAPHORE_PROPERTIES};
                vkGetPhysicalDeviceExternalSemaphoreProperties(g.physical, &si, &sp);
                std::printf("    a %s semaphore, %s:%s\n", timeline ? "timeline" : "binary", name,
                            SyncFeatures(sp.externalSemaphoreFeatures).c_str());
            }
        const std::pair<VkExternalFenceHandleTypeFlagBits, const char*> fenceTypes[] = {
            {VK_EXTERNAL_FENCE_HANDLE_TYPE_OPAQUE_WIN32_BIT, "OPAQUE_WIN32"},
            {VK_EXTERNAL_FENCE_HANDLE_TYPE_OPAQUE_WIN32_KMT_BIT, "OPAQUE_WIN32_KMT"},
            {VK_EXTERNAL_FENCE_HANDLE_TYPE_OPAQUE_FD_BIT, "OPAQUE_FD"},
            {VK_EXTERNAL_FENCE_HANDLE_TYPE_SYNC_FD_BIT, "SYNC_FD"}};
        for (const auto& [type, name] : fenceTypes)
        {
            VkPhysicalDeviceExternalFenceInfo fi{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_FENCE_INFO};
            fi.handleType = type;
            VkExternalFenceProperties fp{VK_STRUCTURE_TYPE_EXTERNAL_FENCE_PROPERTIES};
            vkGetPhysicalDeviceExternalFenceProperties(g.physical, &fi, &fp);
            std::printf("    a fence, %s:%s\n", name, SyncFeatures(fp.externalFenceFeatures).c_str());
        }
        uint32_t n = 0u;
        vkEnumerateDeviceExtensionProperties(g.physical, nullptr, &n, nullptr);
        std::vector<VkExtensionProperties> ext(n);
        vkEnumerateDeviceExtensionProperties(g.physical, nullptr, &n, ext.data());
        auto listed = [&](const char* name) {
            for (const VkExtensionProperties& e : ext)
                if (std::strcmp(e.extensionName, name) == 0) return "listed";
            return "not listed";
        };
        for (const char* name : {"VK_KHR_external_memory_win32", "VK_KHR_external_memory_fd", "VK_KHR_external_semaphore_win32",
                                 "VK_KHR_external_semaphore_fd", "VK_KHR_external_fence_win32", "VK_KHR_external_fence_fd"})
            std::printf("    %s: %s\n", name, listed(name));
        std::printf("    on a device made without them: vkGetMemoryWin32HandleKHR %s, vkGetMemoryFdKHR %s\n",
                    vkGetDeviceProcAddr(g.device, "vkGetMemoryWin32HandleKHR") ? "given" : "null",
                    vkGetDeviceProcAddr(g.device, "vkGetMemoryFdKHR") ? "given" : "null");
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(g.physical, &mp);
        for (const bool external : {false, true})
        {
            const VkBuffer b = g.Buffer(kUsage, external);
            VkMemoryRequirements r;
            vkGetBufferMemoryRequirements(g.device, b, &r);
            std::string mappable;
            for (uint32_t t = 0; t < mp.memoryTypeCount; ++t)
                if (((r.memoryTypeBits >> t) & 1u) && (mp.memoryTypes[t].propertyFlags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT))
                    mappable += " " + std::to_string(t);
            std::printf("    a 1024-byte storage buffer%s: memoryTypeBits 0x%x of %u types; the CPU can map:%s\n",
                        external ? " made for " OS("OPAQUE_WIN32", "OPAQUE_FD") : "", r.memoryTypeBits, mp.memoryTypeCount,
                        mappable.empty() ? " none of them" : mappable.c_str());
            vkDestroyBuffer(g.device, b, nullptr);
        }
    }
    {
        std::printf("2. exported by one device, imported by another, in one process:\n");
        Gpu a, b;
        const size_t mark = g_ids.size();
        Export e = MakeExport(a);
        const VkDeviceMemory m = Import(b, e.handle, e.size, e.type);
        CloseHandle(e.handle);
        e.handle = kNone;
        std::printf("    the handle closed after the import\n");
        const VkBuffer to = b.Buffer(kUsage, true);
        vkBindBufferMemory(b.device, to, m, 0u);
        const std::vector<uint32_t> atB = Words(b, to, true);
        std::printf("    read by the second device's GPU: word 0 %u, word 255 %u; it then wrote 1000 into word 1\n", atB[0],
                    atB[255]);
        const std::vector<uint32_t> atA = Words(a, e.buffer);
        std::printf("    word 1, read by the first device's GPU: %u\n", atA[1]);
        Said(mark);
        vkDestroyBuffer(b.device, to, nullptr);
        vkFreeMemory(b.device, m, nullptr);
        Free(a, e);
    }
    std::printf("imports that break a rule, or test one:\n");
    {
        std::printf("3. half the size:\n");
        Gpu a, b;
        Export e = MakeExport(a);
        const size_t mark = g_ids.size();
        const VkDeviceMemory m = Import(b, e.handle, e.size / 2u, e.type);
        if (m)
        {
            const VkBuffer to = b.Buffer(kUsage, true);
            std::printf("    vkBindBufferMemory of the 1024-byte buffer: %s\n", Name(vkBindBufferMemory(b.device, to, m, 0u)));
            std::printf("    (nothing read through it: a read past the memory is undefined)\n");
            vkDestroyBuffer(b.device, to, nullptr);
            vkFreeMemory(b.device, m, nullptr);
        }
        Said(mark);
        Free(a, e);
    }
    {
        std::printf("4. " PROPERTIES " asked which memory types the handle allows:\n");
        Gpu a, b;
        Export e = MakeExport(a);
        const size_t mark = g_ids.size();
        HandleProperties hp{OS(VK_STRUCTURE_TYPE_MEMORY_WIN32_HANDLE_PROPERTIES_KHR, VK_STRUCTURE_TYPE_MEMORY_FD_PROPERTIES_KHR)};
        const VkResult r = b.handleProperties(b.device, kOpaque, e.handle, &hp);
        std::printf("    " PROPERTIES " %s, memoryTypeBits 0x%x\n", Name(r), hp.memoryTypeBits);
        Said(mark);
        Free(a, e);
    }
    {
        std::printf("5. the buffer made without VkExternalMemoryBufferCreateInfo:\n");
        Gpu a, b;
        Export e = MakeExport(a);
        const size_t mark = g_ids.size();
        const VkDeviceMemory m = Import(b, e.handle, e.size, e.type);
        if (m)
        {
            const VkBuffer plain = b.Buffer(kUsage, false);
            std::printf("    vkBindBufferMemory of a buffer made without it: %s\n", Name(vkBindBufferMemory(b.device, plain, m, 0u)));
            vkDestroyBuffer(b.device, plain, nullptr);
            vkFreeMemory(b.device, m, nullptr);
        }
        Said(mark);
        Free(a, e);
    }
    {
        std::printf("6. the handle imported twice:\n");
        Gpu a, b;
        Export e = MakeExport(a);
        const size_t mark = g_ids.size();
        const VkDeviceMemory first = Import(b, e.handle, e.size, e.type);
        const VkDeviceMemory second = Import(b, e.handle, e.size, e.type);
        std::printf("    the handle after both imports: %s\n", StillOpen(e.handle) ? "still open, the caller's" : "closed");
        if (second)
        {
            const VkBuffer to = b.Buffer(kUsage, true);
            vkBindBufferMemory(b.device, to, second, 0u);
            const std::vector<uint32_t> w = Words(b, to);
            std::printf("    read through the second import: word 0 %u, word 255 %u\n", w[0], w[255]);
            vkDestroyBuffer(b.device, to, nullptr);
            vkFreeMemory(b.device, second, nullptr);
        }
        if (first) vkFreeMemory(b.device, first, nullptr);
        Said(mark);
        Free(a, e);
    }
    {
        std::printf("7. the exporter's buffer and memory freed before the import:\n");
        Gpu a, b;
        Export e = MakeExport(a);
        const size_t mark = g_ids.size();
        vkDestroyBuffer(a.device, e.buffer, nullptr);
        vkFreeMemory(a.device, e.memory, nullptr);
        e.buffer = VK_NULL_HANDLE;
        e.memory = VK_NULL_HANDLE;
        std::printf("    the exporter's buffer destroyed and its memory freed; the handle still open\n");
        const VkDeviceMemory m = Import(b, e.handle, e.size, e.type);
        if (m)
        {
            const VkBuffer to = b.Buffer(kUsage, true);
            vkBindBufferMemory(b.device, to, m, 0u);
            const std::vector<uint32_t> w = Words(b, to);
            std::printf("    read through the import: word 0 %u, word 255 %u\n", w[0], w[255]);
            vkDestroyBuffer(b.device, to, nullptr);
            vkFreeMemory(b.device, m, nullptr);
        }
        Said(mark);
        Free(a, e);
    }
    {
        std::printf("8. " OS("an NT handle that is no memory, an event's,", "a file descriptor that is no memory, an eventfd's,") " with the exporter's size and type:\n");
        Gpu a, b;
        Export e = MakeExport(a);
        const size_t mark = g_ids.size();
        const HANDLE event = MakeEvent();
        const VkDeviceMemory m = Import(b, event, e.size, e.type);
        if (m) vkFreeMemory(b.device, m, nullptr);
        std::printf("    the event's handle after the failed import: %s\n", StillOpen(event) ? "still open, the caller's" : "closed");
        CloseHandle(event);
        Said(mark);
        std::printf("9. a handle closed before the import, with the exporter's size and type:\n");
        const size_t mark2 = g_ids.size();
        const HANDLE closed = MakeEvent();
        CloseHandle(closed);
        const VkDeviceMemory m2 = Import(b, closed, e.size, e.type);
        if (m2) vkFreeMemory(b.device, m2, nullptr);
        Said(mark2);
        Free(a, e);
    }
    {
        std::printf("10. memory allocated without VkExportMemoryAllocateInfo, exported:\n");
        Gpu a;
        const size_t mark = g_ids.size();
        const VkBuffer buffer = a.Buffer(kUsage, true);
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(a.device, buffer, &r);
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = a.FirstType(r.memoryTypeBits, 0u);
        VkDeviceMemory m{};
        vkAllocateMemory(a.device, &ai, nullptr, &m);
        GetInfo gi{OS(VK_STRUCTURE_TYPE_MEMORY_GET_WIN32_HANDLE_INFO_KHR, VK_STRUCTURE_TYPE_MEMORY_GET_FD_INFO_KHR)};
        gi.memory = m;
        gi.handleType = kOpaque;
        HANDLE h = kNone;
        const VkResult got = a.getHandle(a.device, &gi, &h);
        std::printf("    " GET " %s, %s\n", Name(got), h != kNone ? "a handle given" : "no handle");
        if (h != kNone) CloseHandle(h);
        Said(mark);
        vkDestroyBuffer(a.device, buffer, nullptr);
        vkFreeMemory(a.device, m, nullptr);
    }
    return 0;
}
