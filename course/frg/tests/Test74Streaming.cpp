/**
 * @file    Test74Streaming.cpp
 * @brief   Lesson 74. A budget: what is in flight, what to evict, what never fits, which level to load, and the budget
 *          the device reports.
 */
#include "GpuKit.hpp"
#include "TestSupport.hpp"
#include <GpuMemory/Streaming.hpp>

#include <cstdint>
#include <cstring>
#include <vector>

using namespace FRG::Core;
using namespace FRG::GpuMemory;

TEST_SUITE("L74")
{

namespace
{
/// Frame 1000, 2 frames in flight, a budget of 400 bytes, all of it resident.
std::vector<Streamable> Resident()
{
    return {
        {1u, 100u, 0.9f, 500u},   // wanted most, not used for 500 frames
        {2u, 100u, 0.1f, 998u},   // wanted least, used two frames ago: no longer in flight
        {3u, 100u, 0.5f, 100u},   // the oldest
        {4u, 100u, 0.5f, 1000u},  // used this frame: in flight
    };
}

bool Has(const std::vector<uint32_t>& ids, uint32_t id)
{
    for (uint32_t x : ids)
        if (x == id) return true;
    return false;
}

/// The bytes the items of @p ids have in @p resident.
uint64_t Freed(const std::vector<Streamable>& resident, const std::vector<uint32_t>& ids)
{
    uint64_t bytes = 0u;
    for (const Streamable& item : resident)
        if (Has(ids, item.id)) bytes += item.bytes;
    return bytes;
}

/// Whether @p physical lists VK_EXT_memory_budget: asked here, so that the code under test does not decide whether the
/// test runs.
bool HasMemoryBudget(VkPhysicalDevice physical)
{
    uint32_t n = 0u;
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &n, nullptr);
    std::vector<VkExtensionProperties> all(n);
    vkEnumerateDeviceExtensionProperties(physical, nullptr, &n, all.data());
    for (const VkExtensionProperties& e : all)
        if (std::strcmp(e.extensionName, VK_EXT_MEMORY_BUDGET_EXTENSION_NAME) == 0) return true;
    return false;
}
} // namespace

FRG_TEST("An item is in flight for as many frames as are in flight",
         "With two frames in flight, the frame before this one may still be running on the GPU: its items are as busy as "
         "this frame's. Lesson 41 measured what freeing too early does: the next frame's texture, drawn.",
         "lastUsedFrame + framesInFlight > currentFrame.")
{
    const Streamable now{1u, 1u, 0.0f, 1000u}, last{2u, 1u, 0.0f, 999u}, before{3u, 1u, 0.0f, 998u};
    CHECK(InFlight(now, 1000u, 2u));
    CHECK(InFlight(last, 1000u, 2u));
    CHECK_FALSE(InFlight(before, 1000u, 2u));
    CHECK(InFlight(before, 1000u, 3u));
    CHECK_FALSE(InFlight(now, 1000u, 0u));   // nothing waits on the GPU
}

FRG_TEST("Resident and evictable bytes are counted apart",
         "The first is what the budget holds now; the second is the most an eviction could free, the in-flight items "
         "left out: three of the four here.",
         "Add every item's bytes; then only those not in flight.")
{
    CHECK(ResidentBytes(Resident()) == 400u);
    CHECK(EvictableBytes(Resident(), 1000u, 2u) == 300u);
    CHECK(EvictableBytes(Resident(), 1000u, 3u) == 200u);   // item 2, used two frames ago, is in flight with three
    CHECK(ResidentBytes({}) == 0u);
}

FRG_TEST("An item larger than the budget can never fit",
         "Lesson 74 measured a texture larger than the budget: refused before any eviction, 151 evictions were made for a "
         "load then refused, where evicting for it made 167.",
         "One comparison: the bytes against the whole budget.")
{
    CHECK_FALSE(CanEverFit(401u, 400u));
    CHECK(CanEverFit(400u, 400u));
    CHECK(CanEverFit(0u, 0u));
}

FRG_TEST("Nothing is evicted when there is already room",
         "A budget of 800 holds 400: a load of 100 more fits as it is, and evicting anyway would load again what was "
         "thrown out.",
         "Room is the budget minus the resident bytes; compare it with what is needed first.")
{
    const EvictionPlan plan = ChooseEvictions(Resident(), 800u, 100u, 1000u, 2u);
    CHECK(plan.fits);
    CHECK(plan.evict.empty());
    CHECK(ChooseEvictions(Resident(), 400u, 0u, 1000u, 2u).fits);
}

FRG_TEST("The least recently used item is evicted first",
         "Item 1 is the most wanted, and has not been used for 500 frames: it is not on screen, whatever its priority "
         "said when it was. The oldest, item 3, goes first.",
         "Sort the items not in flight by lastUsedFrame, then priority, then id; take from the front.")
{
    const EvictionPlan plan = ChooseEvictions(Resident(), 400u, 100u, 1000u, 2u);
    CHECK(plan.fits);
    REQUIRE(plan.evict.size() == 1u);
    CHECK(plan.evict[0] == 3u);
}

FRG_TEST("Items last used in the same frame go by priority, then by id",
         "When recency says nothing, the least wanted goes first; when priority says nothing either, the lower id, so "
         "the same inputs always give the same evictions.",
         "The second and third keys of the sort.")
{
    const std::vector<Streamable> same = {{7u, 100u, 0.8f, 10u}, {6u, 100u, 0.2f, 10u}, {5u, 100u, 0.2f, 10u}};
    const EvictionPlan two = ChooseEvictions(same, 300u, 200u, 1000u, 2u);
    REQUIRE(two.evict.size() == 2u);
    CHECK(two.evict[0] == 5u);
    CHECK(two.evict[1] == 6u);
    const EvictionPlan one = ChooseEvictions(same, 300u, 100u, 1000u, 2u);
    REQUIRE(one.evict.size() == 1u);
    CHECK(one.evict[0] == 5u);   // 6 comes first in the list; the lower id goes first
}

FRG_TEST("Enough items are taken to make the room, and no more",
         "250 more in a full budget of 400 needs three items of 100, the in-flight one left: the three not in flight, "
         "oldest first.",
         "Take until the bytes freed reach what is short.")
{
    const EvictionPlan plan = ChooseEvictions(Resident(), 400u, 250u, 1000u, 2u);
    CHECK(plan.fits);
    REQUIRE(plan.evict.size() == 3u);
    CHECK(plan.evict[0] == 3u);
    CHECK(plan.evict[1] == 1u);
    CHECK(plan.evict[2] == 2u);
    const EvictionPlan partly = ChooseEvictions(Resident(), 450u, 150u, 1000u, 2u);   // 50 of the 150 already free
    REQUIRE(partly.evict.size() == 1u);
    CHECK(partly.evict[0] == 3u);
}

FRG_TEST("An item in flight is never evicted",
         "Lesson 74 measured the same walk with in-flight items not kept: 5186 evictions of an item a running frame "
         "still used, and six times the loads.",
         "Leave the in-flight items out of the candidates, before sorting.")
{
    const EvictionPlan plan = ChooseEvictions(Resident(), 400u, 300u, 1000u, 2u);
    CHECK(plan.fits);
    CHECK_FALSE(Has(plan.evict, 4u));
    const EvictionPlan three = ChooseEvictions(Resident(), 400u, 200u, 1000u, 3u);   // items 2 and 4 in flight
    CHECK(three.fits);
    CHECK_FALSE(Has(three.evict, 2u));
    CHECK_FALSE(Has(three.evict, 4u));
}

FRG_TEST("A load that cannot fit evicts nothing",
         "Evicting for a load that fails anyway throws out what will be loaded again. Too large for the budget, or "
         "larger than all that may be evicted: refused, nothing chosen.",
         "CanEverFit and EvictableBytes, before choosing anything.")
{
    const EvictionPlan tooLarge = ChooseEvictions(Resident(), 400u, 401u, 1000u, 2u);
    CHECK_FALSE(tooLarge.fits);
    CHECK(tooLarge.evict.empty());
    const EvictionPlan notEnough = ChooseEvictions(Resident(), 400u, 301u, 1000u, 2u);   // 300 evictable
    CHECK_FALSE(notEnough.fits);
    CHECK(notEnough.evict.empty());
    // A budget shrunk to 300 under 400 resident, nothing in flight: all 400 could be evicted, and 350 still never fits in 300.
    const EvictionPlan shrunk = ChooseEvictions(Resident(), 300u, 350u, 2000u, 2u);
    CHECK_FALSE(shrunk.fits);
    CHECK(shrunk.evict.empty());
    // So large that 400 resident plus it passes 2^64 and wraps to 0 short: only CanEverFit refuses it.
    const EvictionPlan wraps = ChooseEvictions(Resident(), 300u, UINT64_MAX - 99u, 1000u, 2u);
    CHECK_FALSE(wraps.fits);
    CHECK(wraps.evict.empty());
}

FRG_TEST("A budget already overspent frees the overspend too",
         "When the budget shrinks below what is resident, the room is 0, not a number that wrapped around, and what must "
         "be freed is the overspend and the load: 400 resident in a budget of 300, and 50 more, is 150 to free. Freeing "
         "only the 50 would say \"fits\" and leave the budget overspent.",
         "Room: the budget minus the resident bytes, or 0 when they are more. What is short: resident plus needed, minus "
         "the budget.")
{
    const EvictionPlan plan = ChooseEvictions(Resident(), 300u, 50u, 1000u, 2u);   // 400 resident in a budget of 300
    CHECK(plan.fits);
    REQUIRE(plan.evict.size() == 2u);
    CHECK(plan.evict[0] == 3u);   // the oldest
    CHECK(plan.evict[1] == 1u);
    CHECK(ResidentBytes(Resident()) - Freed(Resident(), plan.evict) + 50u <= 300u);   // within the budget afterwards
    const EvictionPlan tooMuch = ChooseEvictions(Resident(), 300u, 250u, 1000u, 2u);   // 350 to free; 300 evictable
    CHECK_FALSE(tooMuch.fits);
    CHECK(tooMuch.evict.empty());
}

FRG_TEST("The desired level is the smallest that still covers the screen",
         "Lesson 74 measured a 2048 texture from level 0: 256 times the bytes of level 4, which already covers 100 pixels.",
         "Go one level smaller while the next is still at least as wide as the image is seen.")
{
    CHECK(DesiredMip(100u, 2048u, 12u) == 4u);     // 128 covers 100; 64 does not
    CHECK(DesiredMip(2048u, 2048u, 12u) == 0u);
    CHECK(DesiredMip(3000u, 2048u, 12u) == 0u);    // larger than level 0: level 0 is the best there is
    CHECK(DesiredMip(128u, 2048u, 12u) == 4u);     // exactly 128 is covered by 128
    CHECK(DesiredMip(100u, 1000u, 10u) == 3u);     // 125 covers 100; 62 does not
}

FRG_TEST("A tiny footprint asks for the last level, and no further",
         "A texture one pixel across, or none, asks for the smallest level there is, never one past the last.",
         "Stop at mipLevels - 1; and a count of 0 levels gives 0.")
{
    CHECK(DesiredMip(1u, 2048u, 12u) == 11u);
    CHECK(DesiredMip(0u, 2048u, 12u) == 11u);
    // 1000 wide and 2048 high: 12 levels. From level 10 on, 1000 >> level is 0, and the width is kept at 1 texel.
    CHECK(DesiredMip(1u, 1000u, 12u) == 11u);
    CHECK(DesiredMip(1u, 2048u, 5u) == 4u);
    CHECK(DesiredMip(1u, 2048u, 1u) == 0u);
    CHECK(DesiredMip(1u, 2048u, 0u) == 0u);
}

FRG_TEST("The device reports a budget for every heap",
         "The budget is the device's estimate of what the process can use; Lesson 74 measured what it says on the "
         "course's GPU, and the specification says a budget is never 0 and never more than the heap.",
         "VK_EXT_memory_budget asked for by name; VkPhysicalDeviceMemoryBudgetPropertiesEXT in the pNext of "
         "vkGetPhysicalDeviceMemoryProperties2; one HeapBudget a heap.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
        FRG_REQUIRE_GPU_SUPPORT(HasMemoryBudget(gpu.device.PhysicalHandle()), "the GPU does not have VK_EXT_memory_budget");
        Result<std::vector<HeapBudget>> heaps = QueryHeapBudgets(gpu.device.PhysicalHandle());
        REQUIRE_MESSAGE(heaps, (heaps ? "" : heaps.GetError().Detail()));
        VkPhysicalDeviceMemoryProperties props;
        vkGetPhysicalDeviceMemoryProperties(gpu.device.PhysicalHandle(), &props);
        REQUIRE(heaps->size() == props.memoryHeapCount);
        for (uint32_t h = 0; h < props.memoryHeapCount; ++h)
        {
            CHECK((*heaps)[h].size == props.memoryHeaps[h].size);
            CHECK((*heaps)[h].budget > 0u);
            CHECK((*heaps)[h].budget <= (*heaps)[h].size);
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
