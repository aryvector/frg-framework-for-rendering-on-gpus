/**
 * @file    Streaming.hpp
 * @brief   A memory budget for streamed resources: what to evict to make room, what can never fit, which mip level is
 *          worth loading, and the budget the device reports.
 * @details Design discussion: lessons/74-the-streaming-allocator.html
 *
 *          Every function here but QueryHeapBudgets is a decision on numbers, made before anything is freed or loaded:
 *          the caller asks whether a load fits, which resident items to evict for it, and at which level, and acts on
 *          the whole answer at once. An item used by any frame still in flight is never evicted (Lesson 37: its memory
 *          is still being read), and a load that cannot fit is refused before anything is evicted for it.
 */
#pragma once

#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <vector>

namespace FRG::GpuMemory
{

/// @brief One resident item: a texture at some level, a tile, a buffer; what it costs and when it was last used.
struct Streamable final
{
    uint32_t id{0u};
    uint64_t bytes{0u};
    float    priority{0.0f};       ///< higher is more wanted; breaks ties between items last used in the same frame
    uint64_t lastUsedFrame{0u};    ///< the number of the last frame that used it
};

/// @brief   Whether @p item may still be in use on the GPU: used by one of the last @p framesInFlight frames, this one
///          among them (lastUsedFrame + framesInFlight > currentFrame). With 0 frames in flight, nothing is.
[[nodiscard]] bool InFlight(const Streamable& item, uint64_t currentFrame, uint32_t framesInFlight) noexcept;

/// @brief   The bytes of every item in @p resident.
[[nodiscard]] uint64_t ResidentBytes(const std::vector<Streamable>& resident) noexcept;

/// @brief   The bytes of the items of @p resident that are not in flight: the most an eviction can free now.
[[nodiscard]] uint64_t EvictableBytes(const std::vector<Streamable>& resident, uint64_t currentFrame,
                                      uint32_t framesInFlight) noexcept;

/// @brief   Whether an item of @p bytes can ever be resident in a budget of @p budgetBytes: one larger than the whole
///          budget never can, however much is evicted for it.
[[nodiscard]] bool CanEverFit(uint64_t bytes, uint64_t budgetBytes) noexcept;

/// @brief   ChooseEvictions' answer: whether the load fits, and what to evict for it (nothing when it does not fit).
struct EvictionPlan final
{
    bool                  fits{false};
    std::vector<uint32_t> evict;   ///< ids, in the order chosen
};

/**
 * @brief   What to evict from @p resident so that @p neededBytes more fit in @p budgetBytes, at @p currentFrame.
 * @details
 *          * Already room (budget minus ResidentBytes at least @p neededBytes): fits, nothing evicted.
 *          * What is short is ResidentBytes plus @p neededBytes, minus the budget: a budget already overspent (it
 *            shrank) has its overspend freed too, not only the load's bytes.
 *          * Never (CanEverFit false), or not enough even with every item not in flight evicted (EvictableBytes less
 *            than what is short): does not fit, nothing evicted. Decided before choosing, so a load that will fail costs
 *            no eviction.
 *          * Otherwise: the items not in flight, the least recently used first, then the lowest priority, then the
 *            lowest id; taken in that order until the bytes they free reach what is short.
 *          An upgrade, an item already resident at a coarser level and loaded sharper: pass as @p neededBytes only the
 *          difference, the new level's bytes minus the old, and leave the item in @p resident with this frame as its
 *          lastUsedFrame. It is on screen, so that is true; and with framesInFlight at least 1 it is then in flight,
 *          and never chosen to make room for itself.
 */
[[nodiscard]] EvictionPlan ChooseEvictions(const std::vector<Streamable>& resident, uint64_t budgetBytes,
                                           uint64_t neededBytes, uint64_t currentFrame, uint32_t framesInFlight);

/**
 * @brief   The mip level to load for an image whose level 0 is @p baseSize texels across, seen @p screenPixels across:
 *          the smallest level (the highest number) still at least @p screenPixels across, and at most mipLevels - 1.
 *          0 for a @p mipLevels of 0. A 2048 texture seen 100 pixels across asks for level 4, 128 texels: from level 0
 *          it is 256 times the bytes (Lesson 74, Step 5).
 */
[[nodiscard]] uint32_t DesiredMip(uint32_t screenPixels, uint32_t baseSize, uint32_t mipLevels) noexcept;

/// @brief   One memory heap as the device reports it: its size, its budget and its usage, in bytes.
struct HeapBudget final
{
    VkDeviceSize size{0u};
    VkDeviceSize budget{0u};   ///< "a rough estimate of how much memory the process can allocate from that heap"
    VkDeviceSize usage{0u};    ///< "an estimate of how much memory the process is currently using in that heap"
};

/**
 * @brief   Each memory heap of @p physical with its budget and usage now (VK_EXT_memory_budget), in heap order. The values
 *          change from call to call; ask again rather than keep them.
 * @return  FeatureUnsupported when the device does not have VK_EXT_memory_budget.
 */
[[nodiscard]] Core::Result<std::vector<HeapBudget>> QueryHeapBudgets(VkPhysicalDevice physical);

} // namespace FRG::GpuMemory