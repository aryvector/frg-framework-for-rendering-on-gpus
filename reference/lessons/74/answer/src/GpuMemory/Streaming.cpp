#include "Pch.hpp"   // the standard library, for this module (frg/src/GpuMemory/Pch.hpp)
#include <GpuMemory/Streaming.hpp>

using namespace FRG::Core;

namespace FRG::GpuMemory
{

//@@ step 7
bool InFlight(const Streamable& item, uint64_t currentFrame, uint32_t framesInFlight) noexcept
{
    return item.lastUsedFrame + framesInFlight > currentFrame;   // used by this frame or one of the frames before it still running
}

uint64_t ResidentBytes(const std::vector<Streamable>& resident) noexcept
{
    uint64_t bytes = 0u;
    for (const Streamable& item : resident) bytes += item.bytes;
    return bytes;
}

uint64_t EvictableBytes(const std::vector<Streamable>& resident, uint64_t currentFrame, uint32_t framesInFlight) noexcept
{
    uint64_t bytes = 0u;
    for (const Streamable& item : resident)
        if (!InFlight(item, currentFrame, framesInFlight)) bytes += item.bytes;
    return bytes;
}

bool CanEverFit(uint64_t bytes, uint64_t budgetBytes) noexcept
{
    return bytes <= budgetBytes;
}
//@@ end

//@@ step 8
EvictionPlan ChooseEvictions(const std::vector<Streamable>& resident, uint64_t budgetBytes, uint64_t neededBytes,
                             uint64_t currentFrame, uint32_t framesInFlight)
{
    const uint64_t used = ResidentBytes(resident);
    const uint64_t room = budgetBytes > used ? budgetBytes - used : 0u;
    if (room >= neededBytes) return {true, {}};                               // already room: evict nothing
    const uint64_t short_ = used + neededBytes - budgetBytes;   // the overspend too; wraps only for a load CanEverFit refuses next
    if (!CanEverFit(neededBytes, budgetBytes) || EvictableBytes(resident, currentFrame, framesInFlight) < short_)
        return {false, {}};                                                    // decided before anything is chosen
    std::vector<Streamable> candidates;
    for (const Streamable& item : resident)
        if (!InFlight(item, currentFrame, framesInFlight)) candidates.push_back(item);
    std::sort(candidates.begin(), candidates.end(), [](const Streamable& a, const Streamable& b) {
        if (a.lastUsedFrame != b.lastUsedFrame) return a.lastUsedFrame < b.lastUsedFrame;   // least recently used first
        if (a.priority != b.priority) return a.priority < b.priority;                       // then the least wanted
        return a.id < b.id;                                                                 // then always the same order
    });
    EvictionPlan plan{true, {}};
    uint64_t freed = 0u;
    for (const Streamable& item : candidates)
    {
        if (freed >= short_) break;
        plan.evict.push_back(item.id);
        freed += item.bytes;
    }
    return plan;
}
//@@ end

//@@ step 9
uint32_t DesiredMip(uint32_t screenPixels, uint32_t baseSize, uint32_t mipLevels) noexcept
{
    if (mipLevels == 0u) return 0u;
    uint32_t level = 0u;
    // One level smaller while the next is still at least as wide as the image is seen, and exists.
    while (level + 1u < mipLevels && std::max(baseSize >> (level + 1u), 1u) >= screenPixels) ++level;
    return level;
}
//@@ end

//@@ step 10
Result<std::vector<HeapBudget>> QueryHeapBudgets(VkPhysicalDevice physical)
{
    uint32_t count = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, nullptr);
    std::vector<VkExtensionProperties> extensions(count);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &count, extensions.data());
    const bool supported = std::any_of(extensions.begin(), extensions.end(), [](const VkExtensionProperties& e) {
        return std::strcmp(e.extensionName, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME) == 0;
    });
    if (!supported) return Error(ErrorCode::FeatureUnsupported, "the device does not have VK_EXT_memory_budget");
    VkPhysicalDeviceMemoryBudgetPropertiesEXT budget{};
    budget.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_BUDGET_PROPERTIES_EXT;
    VkPhysicalDeviceMemoryProperties2 properties{};
    properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2;
    properties.pNext = &budget;                                   // filled with the budgets and usages of now
    vkGetPhysicalDeviceMemoryProperties2(physical, &properties);
    std::vector<HeapBudget> heaps;
    for (uint32_t h = 0; h < properties.memoryProperties.memoryHeapCount; ++h)
        heaps.push_back({properties.memoryProperties.memoryHeaps[h].size, budget.heapBudget[h], budget.heapUsage[h]});
    return heaps;
}
//@@ end

} // namespace FRG::GpuMemory
