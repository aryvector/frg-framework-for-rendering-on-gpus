// Lesson 74's measurements. Part 1, in plain Vulkan with the validation layer: the device's own memory budget
// (VK_EXT_memory_budget) as memory is allocated and freed. Part 2, a model run on the CPU, not a GPU: a camera moving
// along a row of textures, each frame loading the textures it sees at the level their size on screen asks for, within
// a budget, in seven runs: three ways of choosing what to evict, one of the level loaded, and three of refusing a load
// that cannot fit (only the last refuses as ChooseEvictions does; the others evict as they go). Part 3: the bytes of a
// texture from each level down.
// In the model a texture the camera sees is marked as used by this frame before anything else is decided, as Lesson
// 74's Step 8 tells a caller to do, so a texture drawn at a coarser level while its upgrade is refused is in flight too.
#include <vulkan/vulkan.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace
{
std::vector<std::string> g_ids;

VKAPI_ATTR VkBool32 VKAPI_CALL OnMessage(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                         const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
    {
        const std::string id = data->pMessageIdName ? data->pMessageIdName : "?";
        g_ids.push_back(id);
        std::printf("    the layer: %s\n", id.c_str());
        std::fprintf(stderr, "%s\n    %s\n", id.c_str(), data->pMessage ? data->pMessage : "");
    }
    return VK_FALSE;
}

double MiB(VkDeviceSize b) { return double(b) / (1024.0 * 1024.0); }

// One line of /proc/meminfo ("MemTotal", "MemAvailable"), in bytes.
uint64_t Meminfo(const char* key)
{
    FILE* f = std::fopen("/proc/meminfo", "r");
    char line[256];
    unsigned long long kib = 0u;
    while (f && std::fgets(line, sizeof line, f))
        if (std::strncmp(line, key, std::strlen(key)) == 0 && line[std::strlen(key)] == ':')
            std::sscanf(line + std::strlen(key) + 1, "%llu", &kib);
    if (f) std::fclose(f);
    return uint64_t(kib) * 1024u;
}

// Part 1. The budget of heap 0, as the device reports it. The numbers themselves are the whole machine's and change
// with every other program, so what is printed is how they compare: with the heap's size, and with /proc/meminfo, read
// just before and just after the query.
void Budget()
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
    uint32_t layerCount = 0u;
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
    std::vector<VkLayerProperties> layers(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, layers.data());
    for (const auto& l : layers)
        if (std::strcmp(l.layerName, layer) == 0)
            std::printf("    the validation layer: %u.%u.%u\n", VK_API_VERSION_MAJOR(l.specVersion),
                        VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
    VkInstance instance{};
    vkCreateInstance(&ici, nullptr, &instance);
    VkDebugUtilsMessengerCreateInfoEXT mi{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
    mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    mi.pfnUserCallback = OnMessage;
    VkDebugUtilsMessengerEXT messenger{};
    reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"))(
        instance, &mi, nullptr, &messenger);
    uint32_t n = 1u;
    VkPhysicalDevice physical{};
    vkEnumeratePhysicalDevices(instance, &n, &physical);
    VkPhysicalDeviceProperties dp{};
    vkGetPhysicalDeviceProperties(physical, &dp);
    VkPhysicalDeviceMemoryProperties mp{};
    vkGetPhysicalDeviceMemoryProperties(physical, &mp);
    std::printf("    the GPU: Vulkan %u.%u.%u, memory heaps: %u\n", VK_API_VERSION_MAJOR(dp.apiVersion),
                VK_API_VERSION_MINOR(dp.apiVersion), VK_API_VERSION_PATCH(dp.apiVersion), mp.memoryHeapCount);
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> exts(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, exts.data());
    bool has = false;
    for (const auto& e : exts) has = has || std::strcmp(e.extensionName, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME) == 0;
    std::printf("    the extension supported: %s\n", has ? "yes" : "no");
    for (int enable = 0; enable < 2; ++enable)
    {
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        qi.queueCount = 1u;
        qi.pQueuePriorities = &priority;
        VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
        di.queueCreateInfoCount = 1u;
        di.pQueueCreateInfos = &qi;
        const char* budgetExt = VK_EXT_MEMORY_BUDGET_EXTENSION_NAME;
        di.enabledExtensionCount = enable ? 1u : 0u;
        di.ppEnabledExtensionNames = &budgetExt;
        VkDevice device{};
        vkCreateDevice(physical, &di, nullptr, &device);
        std::printf("  the device made %s the extension:\n", enable ? "with" : "without");
        auto print = [&](const char* when) {
            VkPhysicalDeviceMemoryBudgetPropertiesEXT budget{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT};
            VkPhysicalDeviceMemoryProperties2 props{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2};
            props.pNext = &budget;
            const uint64_t total = Meminfo("MemTotal"), before = total - Meminfo("MemAvailable");
            vkGetPhysicalDeviceMemoryProperties2(physical, &props);
            const uint64_t after = total - Meminfo("MemAvailable");
            const uint64_t size = props.memoryProperties.memoryHeaps[0].size, usage = budget.heapUsage[0];
            const bool machine = usage >= std::min(before, after) && usage <= std::max(before, after);
            std::printf("    %-22s size = MemTotal: %s; budget = size: %s;\n%29susage = MemTotal - MemAvailable: %s\n", when,
                        size == total ? "yes" : "no", budget.heapBudget[0] == size ? "yes" : "no", "", machine ? "yes" : "no");
        };
        print("at the start:");
        if (enable)
        {
            std::vector<VkDeviceMemory> blocks;
            for (VkDeviceSize mib : {64u, 256u})
            {
                VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
                ai.allocationSize = mib * 1024u * 1024u;
                ai.memoryTypeIndex = 0u;
                VkDeviceMemory m{};
                vkAllocateMemory(device, &ai, nullptr, &m);
                blocks.push_back(m);
                print((std::string("after ") + std::to_string(mib) + " MiB more:").c_str());
                void* p = nullptr;
                vkMapMemory(device, m, 0u, VK_WHOLE_SIZE, 0u, &p);
                std::memset(p, 1, ai.allocationSize);       // every page touched
                vkUnmapMemory(device, m);
                print("  and written:");
            }
            for (VkDeviceMemory m : blocks) vkFreeMemory(device, m, nullptr);
            print("after freeing both:");
        }
        vkDestroyDevice(device, nullptr);
    }
    reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"))(
        instance, messenger, nullptr);
    vkDestroyInstance(instance, nullptr);
    if (g_ids.empty()) std::printf("    the layer: nothing\n");
}

// Part 2. The model.
constexpr uint32_t kTextures = 48u, kBase = 2048u, kLevels = 12u, kFrames = 1000u, kInFlight = 2u;
constexpr uint64_t kBudget = 48ull << 20;   // 48 MiB

uint64_t BytesFrom(uint32_t level)   // RGBA8, the chain from this level down to 1 x 1
{
    uint64_t b = 0u;
    for (uint32_t l = level; l < kLevels; ++l) { const uint64_t s = std::max(kBase >> l, 1u); b += s * s * 4u; }
    return b;
}

uint32_t Desired(uint32_t pixels)   // the smallest level that still covers the footprint
{
    uint32_t level = 0u;
    while (level + 1u < kLevels && (kBase >> (level + 1u)) >= pixels) ++level;
    return level;
}

struct Item { uint32_t id; uint64_t bytes; float priority; uint64_t lastUsed; uint32_t level; };

enum class Policy { LruGuarded, PriorityFirst, LruUnguarded, EveryFrameMip0 };

struct Totals { uint64_t loads = 0, loaded = 0, evictions = 0, inFlightEvicted = 0, refused = 0, reloads = 0, wasted = 0;
                uint64_t spared = 0, sparedThenEvicted = 0; };

// checkFit: a load larger than the whole budget is refused before any eviction (CanEverFit). chooseFirst: a load is
// refused before any eviction when all that may be evicted would not make the room (ChooseEvictions' rule); without it,
// the candidates are evicted one by one, and the load is refused only when they run out.
Totals Run(Policy policy, bool oversize, bool checkFit = false, bool chooseFirst = false)
{
    std::map<uint32_t, Item> resident;
    std::vector<bool> evictedOnce(kTextures, false);
    std::vector<bool> spared(kTextures, false);   // resident, and once a candidate of a load refused before evicting
    Totals t;
    for (uint64_t frame = 1; frame <= kFrames; ++frame)
    {
        // The camera swings to and fro along the row, four times in the run, and sees two textures behind it to six ahead.
        const double camera = kTextures / 2.0 + (kTextures / 2.0 - 7.0) * std::sin(6.283185307 * double(frame) / 250.0);
        for (uint32_t id = 0; id < kTextures; ++id)
        {
            const double d = double(id) - camera;
            if (d < -2.0 || d > 6.0) continue;
            const uint32_t pixels = uint32_t(1400.0 / (1.0 + d * d));  // nearer is larger
            uint32_t level = policy == Policy::EveryFrameMip0 ? 0u : Desired(pixels);
            uint64_t bytes = BytesFrom(level);
            if (oversize && id == 20u) bytes = kBudget + 1u;           // one item larger than the budget
            auto it = resident.find(id);
            if (it != resident.end()) it->second.lastUsed = frame;      // seen, so drawn by this frame, at whatever level
            if (it != resident.end() && it->second.level <= level) continue;
            if (checkFit && bytes > kBudget) { ++t.refused; continue; }   // it can never fit: refused before any eviction
            uint64_t used = 0;
            for (const auto& [k, r] : resident) used += r.bytes;
            const uint64_t mine = it != resident.end() ? it->second.bytes : 0u;
            const uint64_t need = bytes - std::min(bytes, mine);
            if (used + need > kBudget)
            {
                std::vector<Item> candidates;
                for (const auto& [k, r] : resident)
                {
                    const bool inFlight = r.lastUsed + kInFlight > frame;
                    if (k == id) continue;   // an upgrade never evicts itself (it matters only where in flight is not kept)
                    if (policy != Policy::LruUnguarded && inFlight) continue;
                    candidates.push_back(r);
                }
                if (policy == Policy::PriorityFirst)
                    std::sort(candidates.begin(), candidates.end(), [](const Item& a, const Item& b) {
                        return a.priority != b.priority ? a.priority < b.priority : a.lastUsed < b.lastUsed; });
                else
                    std::sort(candidates.begin(), candidates.end(), [](const Item& a, const Item& b) {
                        return a.lastUsed != b.lastUsed ? a.lastUsed < b.lastUsed : a.priority < b.priority; });
                uint64_t evictable = 0u;
                for (const Item& c : candidates) evictable += c.bytes;
                if (chooseFirst && used + need > kBudget + evictable)   // decided before evicting
                {
                    for (const Item& c : candidates)
                        if (!spared[c.id]) { spared[c.id] = true; ++t.spared; }
                    ++t.refused;
                    continue;
                }
                uint64_t evictedNow = 0u;
                for (const Item& c : candidates)
                {
                    if (used + need <= kBudget) break;
                    if (c.lastUsed + kInFlight > frame) ++t.inFlightEvicted;
                    used -= c.bytes;
                    evictedOnce[c.id] = true;
                    if (spared[c.id]) { spared[c.id] = false; ++t.sparedThenEvicted; }
                    resident.erase(c.id);
                    ++t.evictions;
                    ++evictedNow;
                }
                if (used + need > kBudget) { ++t.refused; t.wasted += evictedNow; continue; }   // evicted for nothing
            }
            if (it == resident.end() && evictedOnce[id]) ++t.reloads;
            resident[id] = Item{id, bytes, float(pixels), frame, level};
            ++t.loads;
            t.loaded += bytes;
        }
    }
    return t;
}

void Model(const char* name, Policy p, bool oversize, bool checkFit = false, bool chooseFirst = false)
{
    const Totals t = Run(p, oversize, checkFit, chooseFirst);
    std::printf("  %s\n", name);
    std::printf("    loads %llu (%.1f MiB), %llu of them of a texture evicted before;\n", (unsigned long long)t.loads,
                MiB(t.loaded), (unsigned long long)t.reloads);
    std::printf("    evictions %llu, %llu of them in flight, %llu for a load then refused;\n", (unsigned long long)t.evictions,
                (unsigned long long)t.inFlightEvicted, (unsigned long long)t.wasted);
    std::printf("    loads refused %llu\n", (unsigned long long)t.refused);
    if (chooseFirst)
        std::printf("    items a refusal spared %llu, %llu of them evicted by a later load\n", (unsigned long long)t.spared,
                    (unsigned long long)t.sparedThenEvicted);
}
} // namespace

int main()
{
    std::printf("1. the device's memory budget, heap 0 (VK_EXT_memory_budget):\n");
    Budget();
    std::printf("2. a model, on the CPU: %u textures of %u x %u, %u frames,\n   a budget of %llu MiB, %u frames in flight:\n",
                kTextures, kBase, kBase, kFrames, (unsigned long long)(kBudget >> 20), kInFlight);
    Model("oldest first, in-flight kept:", Policy::LruGuarded, false);
    Model("lowest priority first:", Policy::PriorityFirst, false);
    Model("oldest first, in flight not kept:", Policy::LruUnguarded, false);
    Model("every texture at level 0:", Policy::EveryFrameMip0, false);
    Model("one texture over the budget, evicting for it:", Policy::LruGuarded, true);
    Model("the same, refused before any eviction:", Policy::LruGuarded, true, true);
    Model("oldest first, in-flight kept, refused before choosing (ChooseEvictions):", Policy::LruGuarded, false, true, true);
    std::printf("3. the bytes of a %u x %u RGBA8 texture, from a level down to 1 x 1:\n", kBase, kBase);
    for (uint32_t level : {0u, 1u, 2u, 3u, 4u})
        std::printf("    from level %u (%4u x %-4u): %8.2f MiB, %5.1f times level 4's\n", level, kBase >> level, kBase >> level,
                    MiB(BytesFrom(level)), double(BytesFrom(level)) / double(BytesFrom(4u)));
    std::printf("    the level for 100 pixels: %u; for 1 pixel: %u; for 3000 pixels: %u\n", Desired(100u), Desired(1u), Desired(3000u));
    return 0;
}
