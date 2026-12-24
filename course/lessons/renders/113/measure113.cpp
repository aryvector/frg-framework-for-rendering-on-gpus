// Lesson 113's measurements, in plain Vulkan: vkCmdCopyQueryPoolResults recorded with each of its rules broken alone,
// with two broken at once, and at each rule's edge, with the validation layer's core checks on, and what the layer
// reported for each (the commands recorded, never submitted); then three copies run, every byte of the buffer read, and
// the values compared with what vkGetQueryPoolResults reads of the same queries.
#include <vulkan/vulkan.h>

#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace
{
std::vector<std::string> g_heard;   // the IDs of one case's messages, in order; for 00824, its numbers after it
std::string g_last;                  // the last message's text, whole, as pMessage holds it

VKAPI_ATTR VkBool32 VKAPI_CALL OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* d, void*)
{
    const std::string id = d->pMessageIdName ? d->pMessageIdName : "?";
    if (id == "WARNING-CreateInstance-status-message") return VK_FALSE;
    g_heard.push_back(id);
    g_last = d->pMessage ? d->pMessage : "";
    const std::string text = d->pMessage ? d->pMessage : "";
    const size_t from = text.find("storage required");
    if (from != std::string::npos)   // "storage required (104) equal to dstOffset + (queryCount * stride) is greater ..."
    {
        const size_t to = text.find(" of buffer", from), split = text.find(" is greater", from);
        if (split != std::string::npos && to != std::string::npos && split < to)
        {
            g_heard.push_back("  " + text.substr(from, split - from));       // its words, on two lines
            g_heard.push_back("  " + text.substr(split + 1u, to - split - 1u));
        }
        else
            g_heard.push_back("  " + text.substr(from, 160u));                // another layer's wording: shown as it is
    }
    if (const char* states = d->pMessage ? std::strstr(d->pMessage, "The Vulkan spec states: ") : nullptr)
    {
        std::string words = states + 24;
        const size_t link = words.find(" (https://");
        if (link != std::string::npos) words.resize(link);
        std::fprintf(stderr, "%s\n    %s\n", id.c_str(), words.c_str());
    }
    return VK_FALSE;
}

struct Gpu
{
    VkInstance instance{};
    VkDebugUtilsMessengerEXT messenger{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};
    VkCommandPool pool{};
    VkQueryPool queries{};
    VkQueryPool occlusion{};   // 4 occlusion queries, never written: only recorded against

    Gpu()
    {
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        const char* layer = "VK_LAYER_KHRONOS_validation";
        const char* ext = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
        VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT;
        mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT;
        mi.pfnUserCallback = OnMessage;
        VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
        ici.pApplicationInfo = &app;
        ici.enabledLayerCount = 1u;
        ici.ppEnabledLayerNames = &layer;
        ici.enabledExtensionCount = 1u;
        ici.ppEnabledExtensionNames = &ext;
        vkCreateInstance(&ici, nullptr, &instance);
        reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"))(
            instance, &mi, nullptr, &messenger);
        uint32_t n = 1u;
        vkEnumeratePhysicalDevices(instance, &n, &physical);
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueCount = 1u;
        qi.pQueuePriorities = &priority;
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        v13.synchronization2 = VK_TRUE;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &v13};
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        vkCreateDevice(physical, &di, nullptr, &device);
        vkGetDeviceQueue(device, 0u, 0u, &queue);
        VkCommandPoolCreateInfo pci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        vkCreateCommandPool(device, &pci, nullptr, &pool);
        VkQueryPoolCreateInfo qpi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        qpi.queryType = VK_QUERY_TYPE_TIMESTAMP;
        qpi.queryCount = 4u;
        vkCreateQueryPool(device, &qpi, nullptr, &queries);
        qpi.queryType = VK_QUERY_TYPE_OCCLUSION;
        vkCreateQueryPool(device, &qpi, nullptr, &occlusion);
    }
    ~Gpu()
    {
        vkDestroyQueryPool(device, occlusion, nullptr);
        vkDestroyQueryPool(device, queries, nullptr);
        vkDestroyCommandPool(device, pool, nullptr);
        vkDestroyDevice(device, nullptr);
        reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"))(
            instance, messenger, nullptr);
        vkDestroyInstance(instance, nullptr);
    }
};

struct HostBuffer
{
    VkDevice d;
    VkBuffer buffer{};
    VkDeviceMemory memory{};
    void* mapped{};
    HostBuffer(Gpu& g, VkDeviceSize size, VkBufferUsageFlags usage) : d(g.device)
    {
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        bi.size = size;
        bi.usage = usage;
        vkCreateBuffer(d, &bi, nullptr, &buffer);
        VkMemoryRequirements r;
        vkGetBufferMemoryRequirements(d, buffer, &r);
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(g.physical, &mp);
        uint32_t type = 0u;
        const VkMemoryPropertyFlags want = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        while (!((r.memoryTypeBits >> type) & 1u) || (mp.memoryTypes[type].propertyFlags & want) != want) ++type;
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = r.size;
        ai.memoryTypeIndex = type;
        vkAllocateMemory(d, &ai, nullptr, &memory);
        vkBindBufferMemory(d, buffer, memory, 0u);
        vkMapMemory(d, memory, 0u, VK_WHOLE_SIZE, 0u, &mapped);
    }
    ~HostBuffer()
    {
        vkDestroyBuffer(d, buffer, nullptr);
        vkFreeMemory(d, memory, nullptr);
    }
};

// One copy as recorded: the pool always holds 4 queries, timestamp ones unless `occlusion`.
struct Copy
{
    bool occlusion = false;
    uint32_t first = 0u, count = 4u;
    VkDeviceSize size = 128u;
    VkBufferUsageFlags usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    VkDeviceSize offset = 8u, stride = 24u;
    VkQueryResultFlags flags = VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT;
};

VkCommandBuffer Begin(Gpu& g)
{
    VkCommandBufferAllocateInfo ai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    ai.commandPool = g.pool;
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ai.commandBufferCount = 1u;
    VkCommandBuffer cb{};
    vkAllocateCommandBuffers(g.device, &ai, &cb);
    VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &bi);
    return cb;
}

// Records `c` (and nothing else) into a command buffer that is never submitted; prints what the layer said.
void Record(Gpu& g, const char* title, const Copy& c)
{
    HostBuffer b(g, c.size, c.usage);
    g_heard.clear();
    VkCommandBuffer cb = Begin(g);
    vkCmdCopyQueryPoolResults(cb, c.occlusion ? g.occlusion : g.queries, c.first, c.count, b.buffer, c.offset, c.stride,
                              c.flags);
    vkEndCommandBuffer(cb);
    vkFreeCommandBuffers(g.device, g.pool, 1u, &cb);
    std::printf("  %s\n", title);
    if (g_heard.empty()) std::printf("    the layer: nothing\n");
    for (const std::string& id : g_heard) std::printf("    %s\n", id.c_str());
}

// Records `c` as Record does, then prints the last message whole: each line break written \n, broken at a space.
// The layer's last message for c, whole, under title; false, and nothing printed, when it had none.
bool Whole(Gpu& g, const char* title, const Copy& c)
{
    HostBuffer b(g, c.size, c.usage);
    g_last.clear();
    VkCommandBuffer cb = Begin(g);
    vkCmdCopyQueryPoolResults(cb, g.queries, c.first, c.count, b.buffer, c.offset, c.stride, c.flags);
    vkEndCommandBuffer(cb);
    vkFreeCommandBuffers(g.device, g.pool, 1u, &cb);
    if (g_last.empty()) return false;
    std::printf("  %s\n", title);
    std::string text;
    for (const char ch : g_last) text += ch == '\n' ? std::string("\\n") : std::string(1u, ch);
    while (!text.empty())
    {
        size_t cut = text.size();
        if (cut > 84u)
        {
            cut = text.rfind(' ', 84u);
            if (cut == std::string::npos || cut == 0u) cut = text.find(' ');   // a link longer than a line: kept whole
            if (cut == std::string::npos) cut = text.size();
        }
        std::printf("    %s\n", text.substr(0u, cut).c_str());
        text.erase(0u, cut < text.size() && text[cut] == ' ' ? cut + 1u : cut);
    }
    return true;
}

// Resets the 4 queries, writes a timestamp into each, copies them with `c`'s offset, stride and flags into a buffer of
// `c.size` bytes, each byte 0xAB before, and prints what each piece of the buffer holds after; then reads the same
// queries with vkGetQueryPoolResults, 64-bit, and says whether the copy wrote the same values.
void Run(Gpu& g, const char* title, const Copy& c)
{
    HostBuffer b(g, c.size, c.usage | VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
    std::memset(b.mapped, 0xAB, size_t(c.size));
    g_heard.clear();
    VkCommandBuffer cb = Begin(g);
    vkCmdResetQueryPool(cb, g.queries, 0u, 4u);
    for (uint32_t q = 0u; q < 4u; ++q) vkCmdWriteTimestamp2(cb, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, g.queries, q);
    vkCmdCopyQueryPoolResults(cb, g.queries, c.first, c.count, b.buffer, c.offset, c.stride, c.flags);
    VkMemoryBarrier2 mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    mb.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
    mb.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    mb.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
    mb.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
    VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dep.memoryBarrierCount = 1u;
    dep.pMemoryBarriers = &mb;
    vkCmdPipelineBarrier2(cb, &dep);
    vkEndCommandBuffer(cb);
    VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
    si.commandBufferCount = 1u;
    si.pCommandBuffers = &cb;
    vkQueueSubmit(g.queue, 1u, &si, VK_NULL_HANDLE);
    vkQueueWaitIdle(g.queue);
    vkFreeCommandBuffers(g.device, g.pool, 1u, &cb);
    std::printf("  %s\n", title);
    for (const std::string& id : g_heard) std::printf("    the layer: %s\n", id.c_str());
    const bool wide = (c.flags & VK_QUERY_RESULT_64_BIT) != 0u;
    const size_t w = wide ? 8u : 4u;
    const auto* bytes = static_cast<const unsigned char*>(b.mapped);
    auto value = [&](size_t at) {
        uint64_t v = 0u;
        std::memcpy(&v, bytes + at, w);
        return v;
    };
    // Each piece: a run of untouched bytes, or one value the copy wrote.
    size_t at = 0u;
    uint64_t last = 0u;
    bool rising = true;
    while (at < c.size)
    {
        size_t query = 0u, slot = 0u;
        bool written = false;
        for (size_t q = 0u; q < c.count && !written; ++q)
            for (size_t s = 0u; s < 2u; ++s)
                if (at == c.offset + q * c.stride + s * w)
                {
                    written = true;
                    query = q;
                    slot = s;
                    break;
                }
        if (written)
        {
            const uint64_t v = value(at);
            if (slot == 0u)
            {
                if (v < last) rising = false;
                last = v;
                std::printf("    bytes %3zu to %3zu  query %zu's timestamp: %s\n", at, at + w - 1u, c.first + query,
                            v == 0u ? "0" : "not 0");
            }
            else
                std::printf("    bytes %3zu to %3zu  query %zu's availability: %" PRIu64 "\n", at, at + w - 1u,
                            c.first + query, v);
            at += w;
            continue;
        }
        size_t end = at;
        bool clean = true;
        auto isWritten = [&](size_t x) {
            for (size_t q = 0u; q < c.count; ++q)
                for (size_t s = 0u; s < 2u; ++s)
                    if (x == c.offset + q * c.stride + s * w) return true;
            return false;
        };
        while (end < c.size && !isWritten(end))
        {
            if (bytes[end] != 0xABu) clean = false;
            ++end;
        }
        std::printf("    bytes %3zu to %3zu  %s\n", at, end - 1u, clean ? "0xAB, as before" : "CHANGED");
        at = end;
    }
    std::printf("    the timestamps never go down: %s\n", rising ? "yes" : "no");
    uint64_t stamps[4] = {};
    const VkResult got = vkGetQueryPoolResults(g.device, g.queries, 0u, 4u, sizeof(stamps), stamps, sizeof(uint64_t),
                                               VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
    bool same = got == VK_SUCCESS, low32 = true, apart = true;
    for (size_t q = 0u; q < c.count; ++q)
    {
        const uint64_t copied = value(c.offset + q * c.stride), read = stamps[c.first + q];
        if (copied != (wide ? read : read & 0xFFFFFFFFu)) same = false;
        if (read <= 0xFFFFFFFFu) low32 = false;
    }
    for (size_t q = 1u; q < 4u; ++q)   // every pair of the four, six in all
        for (size_t p = 0u; p < q; ++p)
            if (stamps[q] == stamps[p]) apart = false;
    std::printf("    vkGetQueryPoolResults of the same queries, 64-bit: no two of the four equal: %s\n", apart ? "yes" : "no");
    if (wide)
        std::printf("    each value copied is the one vkGetQueryPoolResults read: %s\n", same ? "yes" : "no");
    else
        std::printf("    each read is over 32 bits, and each value copied is its low 32 bits: %s\n",
                    same && low32 ? "yes" : "no");
}
} // namespace

int main()
{
    Gpu g;
    const VkQueryResultFlags k64 = VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT;
    const VkQueryResultFlags k32 = VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT;
    std::printf("1. One rule broken at a time; the rest as in the copy every case starts from:\n"
                "   a pool of 4 timestamp queries; first 0, count 4; a buffer of 128 bytes for\n"
                "   TRANSFER_DST; offset 8, stride 24; 64-bit values with availability, 16 bytes\n"
                "   a query: the last value ends at byte 96\n");
    Copy c;
    c.first = 4u, c.count = 0u;
    Record(g, "firstQuery 4, queryCount 0", c);
    c = Copy{};
    c.first = 1u;
    Record(g, "firstQuery 1, queryCount 4", c);
    c = Copy{};
    c.count = 2u, c.stride = 0u;
    Record(g, "queryCount 2, stride 0", c);
    c = Copy{};
    c.flags |= VK_QUERY_RESULT_PARTIAL_BIT;
    Record(g, "VK_QUERY_RESULT_PARTIAL_BIT, on a timestamp pool", c);
    c = Copy{};
    c.count = 0u, c.offset = 128u;
    Record(g, "dstOffset 128, queryCount 0", c);
    c = Copy{};
    c.flags = k32, c.offset = 2u;
    Record(g, "32-bit values, dstOffset 2", c);
    c = Copy{};
    c.flags = k32, c.stride = 22u;
    Record(g, "32-bit values, stride 22", c);
    c = Copy{};
    c.offset = 4u;
    Record(g, "64-bit values, dstOffset 4", c);
    c = Copy{};
    c.stride = 20u;
    Record(g, "64-bit values, stride 20", c);
    c = Copy{};
    c.size = 95u;
    Record(g, "a buffer of 95 bytes", c);
    c = Copy{};
    c.size = 88u;
    Record(g, "a buffer of 88 bytes: enough without the availability values", c);
    c = Copy{};
    c.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    Record(g, "a buffer for TRANSFER_SRC only", c);
    std::printf("2. Two rules broken at once\n");
    c = Copy{};
    c.offset = 4u, c.size = 91u;
    Record(g, "64-bit values, dstOffset 4, a buffer of 91 bytes", c);
    std::printf("3. Each rule at its edge\n");
    Record(g, "the copy every case starts from", Copy{});
    c = Copy{};
    c.size = 96u;
    Record(g, "a buffer of 96 bytes, exactly what the copy writes", c);
    c = Copy{};
    c.first = 2u, c.count = 2u;
    Record(g, "firstQuery 2, queryCount 2: up to the pool's last query", c);
    c = Copy{};
    c.first = 3u, c.count = 1u, c.stride = 0u;
    Record(g, "firstQuery 3, queryCount 1, stride 0", c);
    c = Copy{};
    c.count = 1u, c.stride = 0u, c.size = 24u;
    Record(g, "one query, stride 0, a buffer of 24 bytes: its 16 bytes from byte 8 end at 24", c);
    c = Copy{};
    c.flags = k32, c.offset = 4u, c.stride = 12u, c.size = 48u;
    Record(g, "32-bit values, dstOffset 4, stride 12, a buffer of 48 bytes", c);
    c = Copy{};
    c.count = 0u, c.offset = 120u;
    Record(g, "queryCount 0, dstOffset 120", c);
    c = Copy{};
    c.occlusion = true, c.flags |= VK_QUERY_RESULT_PARTIAL_BIT;
    Record(g, "VK_QUERY_RESULT_PARTIAL_BIT, on an occlusion pool", c);
    std::printf("4. Where the layer draws the line for the storage rule\n");
    c = Copy{};
    c.size = 103u;
    Record(g, "a buffer of 103 bytes", c);
    c = Copy{};
    c.size = 104u;
    Record(g, "a buffer of 104 bytes: dstOffset 8 and four strides of 24", c);
    c = Copy{};
    c.count = 1u, c.stride = 0u, c.size = 16u;
    Record(g, "one query, stride 0, a buffer of 16 bytes", c);
    c = Copy{};
    c.count = 1u, c.stride = 0u, c.size = 23u;
    Record(g, "one query, stride 0, a buffer of 23 bytes", c);
    std::printf("5. Run: 4 timestamps written, then copied into a buffer whose every byte was 0xAB\n");
    Run(g, "64-bit values with availability, dstOffset 8, stride 24", Copy{});
    c = Copy{};
    c.flags = k32, c.offset = 4u, c.stride = 12u, c.size = 64u;
    Run(g, "32-bit values with availability, dstOffset 4, stride 12, a buffer of 64 bytes", c);
    c = Copy{};
    c.first = 1u, c.count = 2u;
    Run(g, "firstQuery 1, queryCount 2: 64-bit with availability, dstOffset 8, stride 24", c);
    std::printf("6. Two messages whole, as the callback's pMessage holds them, broken at a space here\n"
                "   (a handle's value may differ from run to run)\n");
    c = Copy{};
    c.size = 96u;
    if (!Whole(g, "a buffer of 96 bytes", c))   // a newer layer allows the exact fit
    {
        c.size = 95u;
        Whole(g, "a buffer of 95 bytes", c);
    }
    c = Copy{};
    c.flags = k32, c.stride = 22u;
    Whole(g, "32-bit values, stride 22", c);
    return 0;
}
