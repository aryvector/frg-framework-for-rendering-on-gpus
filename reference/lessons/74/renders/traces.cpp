// Lesson 74's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 74 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/GpuMemory/Streaming.cpp), which is linked first, so the answer's
// definitions are what runs.
// Step 10's trace runs on this machine's lavapipe (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357,
// through the engine's own Instance and Device.
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/Streaming.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;

namespace
{
// The tests' four items (Test74Streaming.cpp, Resident()), Step 7's trace.
std::vector<Streamable> Four()
{
    return {{1u, 100u, 0.9f, 500u}, {2u, 100u, 0.1f, 998u}, {3u, 100u, 0.5f, 100u}, {4u, 100u, 0.5f, 1000u}};
}
using Ids = std::vector<uint32_t>;
bool Is(const EvictionPlan& p, bool fits, const Ids& evict) { return p.fits == fits && p.evict == evict; }
uint64_t Freed(const std::vector<Streamable>& r, const Ids& ids)
{
    uint64_t b = 0u;
    for (const Streamable& s : r)
        for (uint32_t id : ids)
            if (s.id == id) b += s.bytes;
    return b;
}
} // namespace

TRACE(step7)
{
    std::vector<Streamable> resident = {
        {1u, 100u, 0.9f, 500u},                          // the most wanted, not used for 500 frames
        {2u, 100u, 0.1f, 998u},                          // the least wanted, used two frames ago
        {3u, 100u, 0.5f, 100u},                          // the oldest
        {4u, 100u, 0.5f, 1000u}};                        // used by this frame
    CHECK(resident.size() == 4u && resident[0].priority > resident[1].priority && resident[2].lastUsedFrame == 100u);
    bool a = InFlight(resident[3], 1000u, 2u);           // a: true: 1000 + 2 is above 1000
    CHECK(a);
    bool b = InFlight(resident[1], 1000u, 2u);           // b: false: 998 + 2 is not above 1000
    CHECK(!b);
    WRONG("inflight_ge", b);
    uint64_t all = ResidentBytes(resident);              // all: 400
    CHECK(all == 400u);
    uint64_t spare = EvictableBytes(resident, 1000u, 2u); // spare: 300, items 1, 2 and 3
    CHECK(spare == 300u);
    CHECK(!InFlight(resident[0], 1000u, 2u) && !InFlight(resident[2], 1000u, 2u));
    WRONG("inflight_ge", spare == 200u);
    bool fits = CanEverFit(400u, 400u);                  // fits: true: a load of the whole budget fits in an empty one
    CHECK(fits);
    WRONG("fit_strict", !fits);
    bool never = CanEverFit(401u, 400u);                 // never: false: no eviction can make 401 bytes of room
    CHECK(!never);
}

TRACE(byhand_step7_table)
{
    const std::vector<Streamable> resident = Four();
    CHECK(InFlight(resident[1], 1000u, 3u));
    CHECK(!InFlight(resident[3], 1000u, 0u));
    CHECK(EvictableBytes(resident, 1000u, 3u) == 200u);
    CHECK(ResidentBytes({}) == 0u);
    CHECK(CanEverFit(0u, 0u));
}

TRACE(step8)
{
    const std::vector<Streamable> resident = Four();   //~
    EvictionPlan plan = ChooseEvictions(resident, 400u, 250u, 1000u, 2u);  // plan: fits; evict {3, 1, 2}: 250 short
    CHECK(Is(plan, true, Ids{3u, 1u, 2u}));
    EvictionPlan room = ChooseEvictions(resident, 800u, 100u, 1000u, 2u);  // room: fits; evict {}: the room is 400
    CHECK(Is(room, true, Ids{}));
    WRONG("room_never_checked", Is(room, false, Ids{}));
    EvictionPlan none = ChooseEvictions(resident, 400u, 301u, 1000u, 2u);  // none: does not fit; evict {}: 301 short,
                                                                           //       300 evictable
    CHECK(Is(none, false, Ids{}) && EvictableBytes(resident, 1000u, 2u) == 300u);
    EvictionPlan over = ChooseEvictions(resident, 300u, 50u, 1000u, 2u);   // over: fits; evict {3, 1}: the room is 0,
                                                                           //       and 400 + 50 - 300 is 150 short
    CHECK(Is(over, true, Ids{3u, 1u}) && ResidentBytes(resident) - Freed(resident, over.evict) + 50u <= 300u);
    WRONG("room_wraps", Is(over, true, Ids{}));
    WRONG("short_no_overspend", Is(over, true, Ids{3u}) && ResidentBytes(resident) - Freed(resident, over.evict) + 50u == 350u);
}

TRACE(byhand_step8_table)
{
    const std::vector<Streamable> r = Four();
    CHECK(Is(ChooseEvictions(r, 400u, 100u, 1000u, 2u), true, Ids{3u}));
    CHECK(Is(ChooseEvictions(r, 450u, 150u, 1000u, 2u), true, Ids{3u}));
    WRONG("take_needed", Is(ChooseEvictions(r, 450u, 150u, 1000u, 2u), true, Ids{3u, 1u}));
    CHECK(Is(ChooseEvictions(r, 400u, 0u, 1000u, 2u), true, Ids{}));
    CHECK(Is(ChooseEvictions(r, 400u, 300u, 1000u, 2u), true, Ids{3u, 1u, 2u}) && EvictableBytes(r, 1000u, 2u) == 300u);
    WRONG("refuse_at_equal", Is(ChooseEvictions(r, 400u, 300u, 1000u, 2u), false, Ids{}));
    CHECK(Is(ChooseEvictions(r, 400u, 200u, 1000u, 3u), true, Ids{3u, 1u}));
    CHECK(Is(ChooseEvictions(r, 300u, 250u, 1000u, 2u), false, Ids{}));
    CHECK(Is(ChooseEvictions(r, 400u, 401u, 1000u, 2u), false, Ids{}));
    CHECK(Is(ChooseEvictions(r, 300u, 350u, 2000u, 2u), false, Ids{}) && EvictableBytes(r, 2000u, 2u) == 400u);
    CHECK(Is(ChooseEvictions(r, 300u, UINT64_MAX - 99u, 1000u, 2u), false, Ids{}));
    CHECK(400u + (UINT64_MAX - 99u) - 300u == 0u);                    // what is short wraps round to 0
    WRONG("no_never_fit", Is(ChooseEvictions(r, 300u, UINT64_MAX - 99u, 1000u, 2u), true, Ids{}));
    const std::vector<Streamable> same = {{7u, 100u, 0.8f, 10u}, {6u, 100u, 0.2f, 10u}, {5u, 100u, 0.2f, 10u}};
    CHECK(Is(ChooseEvictions(same, 300u, 200u, 1000u, 2u), true, Ids{5u, 6u}));
    CHECK(Is(ChooseEvictions(same, 300u, 100u, 1000u, 2u), true, Ids{5u}));
    // "fits: false" in the room check's answer, refused because 500 - 800 wraps round to just under 2^64
    CHECK(uint64_t{400u} + 100u - 800u > UINT64_MAX - 300u);
    // the unsigned-wrap reminder: 300 - 400 is 2^64 - 100
    const uint64_t w = 300u;   //~
    CHECK(w - 400u == UINT64_MAX - 99u);
}

TRACE(step9)
{
    uint32_t a = DesiredMip(100u, 2048u, 12u);    // a: 4: level 4 is 128 across and covers 100; level 5, 64, does not
    CHECK(a == 4u && (2048u >> 4u) == 128u && (2048u >> 5u) == 64u);
    uint32_t b = DesiredMip(3000u, 2048u, 12u);   // b: 0: nothing is sharper than level 0
    CHECK(b == 0u);
    uint32_t c = DesiredMip(1u, 2048u, 12u);      // c: 11: the last level, 1 across
    CHECK(c == 11u && (2048u >> 11u) == 1u);
    WRONG("mip_this_level", c == 12u);
}

TRACE(byhand_step9_table)
{
    CHECK(DesiredMip(128u, 2048u, 12u) == 4u);
    CHECK(DesiredMip(2048u, 2048u, 12u) == 0u && (2048u >> 1u) == 1024u);
    CHECK(DesiredMip(100u, 1000u, 10u) == 3u && (1000u >> 3u) == 125u && (1000u >> 4u) == 62u);
    CHECK(DesiredMip(1u, 1000u, 12u) == 11u && (1000u >> 10u) == 0u);
    WRONG("mip_no_floor", DesiredMip(1u, 1000u, 12u) == 9u);
    CHECK(DesiredMip(0u, 2048u, 12u) == 11u);
    CHECK(DesiredMip(1u, 2048u, 5u) == 4u);
    CHECK(DesiredMip(1u, 2048u, 1u) == 0u);
    CHECK(DesiredMip(1u, 2048u, 0u) == 0u);
    CHECK((1000u >> 3u) == 125u && (1000u >> 10u) == 0u);   // the reminder's shifts
}

TRACE(step10)
{
    auto instance = InstanceBuilder().SetApplicationName("lesson 74 traces").SetValidation(true).Build();   //~
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }   //~
    auto made = DeviceBuilder().SetPresentRequired(false).Build(*instance);   //~
    if (!made) { std::printf("no device: %s\n", made.GetError().Detail().c_str()); std::exit(2); }   //~
    const Device& device = *made;   //~
    Result<std::vector<HeapBudget>> heaps = QueryHeapBudgets(device.PhysicalHandle());
                                                      // heaps: a value, 1 HeapBudget: the course's GPU has one heap
    CHECK(heaps.HasValue() && heaps->size() == 1u);
    WRONG("heap_too_many", heaps.HasValue() && heaps->size() == 2u);
    VkPhysicalDeviceMemoryProperties props{};   //~
    vkGetPhysicalDeviceMemoryProperties(device.PhysicalHandle(), &props);   //~
    CHECK(props.memoryHeapCount == 1u);
    const HeapBudget& h = (*heaps)[0];                // h.budget equals h.size; h.usage is above 0 and below h.size
    CHECK(h.size == props.memoryHeaps[0].size && h.budget == h.size && h.usage > 0u && h.usage < h.size);
    WRONG("not_chained", h.budget == 0u);
    WRONG("usage_as_budget", h.budget == h.usage && h.budget > 0u && h.budget <= h.size);
}
