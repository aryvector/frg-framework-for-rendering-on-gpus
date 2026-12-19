// Lesson 16's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 16 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py.
// Lesson 16's functions are this lesson's own answer (answer/src), linked ahead of the reference engine (refimpl.cpp),
// which supplies the earlier lessons' code (CORRECTIONS C8). The GPU traces run on this machine's lavapipe, with
// validation layer 1.4.357, through the engine's own Instance, Device and MemoryAllocator, under FRG's own messenger
// (VK_FALSE: as an app runs, not the tests' StopReportedCalls; no result on the page depends on the difference, C14).
//
// Three stand-ins, defined below, take the place of the loader's functions for the calls the engine code makes (as
// Lesson 11's traces do for vkAllocateMemory); each calls the real one, the Vulkan loader's (vulkan-1.dll's) export of
// that name, found with GetProcAddress:
//   calls    counts every vkFlushMappedMemoryRanges and vkInvalidateMappedMemoryRanges, and keeps the last range;
//   pretend  when pretend.notCoherent is true, vkGetPhysicalDeviceMemoryProperties reports every memory type without
//            HOST_COHERENT. The memory itself stays coherent: this shows which calls are made, with which ranges,
//            not that data would be lost.
#include <Core/Log.hpp>
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Resources/Buffer.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <memory>
#include <utility>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;

// ---- the three stand-ins
struct Calls
{
    int flushes = 0;
    int invalidates = 0;
    VkMappedMemoryRange last{};
};
static Calls calls;
struct Pretend
{
    bool notCoherent = false;
};
static Pretend pretend;
// The loader's own function of that name: the stand-ins below take the name inside this program only.
static FARPROC Loader(const char* name) { return GetProcAddress(GetModuleHandleA("vulkan-1.dll"), name); }

extern "C" VKAPI_ATTR void VKAPI_CALL vkGetPhysicalDeviceMemoryProperties(VkPhysicalDevice physicalDevice,
                                                                           VkPhysicalDeviceMemoryProperties* properties)
{
    static const auto real = reinterpret_cast<PFN_vkGetPhysicalDeviceMemoryProperties>(
        Loader("vkGetPhysicalDeviceMemoryProperties"));
    real(physicalDevice, properties);
    if (pretend.notCoherent)
        for (uint32_t i = 0; i < properties->memoryTypeCount; ++i)
            properties->memoryTypes[i].propertyFlags &= ~VkMemoryPropertyFlags{VK_MEMORY_PROPERTY_HOST_COHERENT_BIT};
}
extern "C" VKAPI_ATTR VkResult VKAPI_CALL vkFlushMappedMemoryRanges(VkDevice device, uint32_t count,
                                                                     const VkMappedMemoryRange* ranges)
{
    static const auto real = reinterpret_cast<PFN_vkFlushMappedMemoryRanges>(Loader("vkFlushMappedMemoryRanges"));
    ++calls.flushes;
    if (count) calls.last = ranges[count - 1];
    return real(device, count, ranges);
}
extern "C" VKAPI_ATTR VkResult VKAPI_CALL vkInvalidateMappedMemoryRanges(VkDevice device, uint32_t count,
                                                                          const VkMappedMemoryRange* ranges)
{
    static const auto real = reinterpret_cast<PFN_vkInvalidateMappedMemoryRanges>(
        Loader("vkInvalidateMappedMemoryRanges"));
    ++calls.invalidates;
    if (count) calls.last = ranges[count - 1];
    return real(device, count, ranges);
}
static void Restart() { calls = Calls{}; pretend = Pretend{}; }

// ---- a device as Lesson 10 makes one, with the validation layer on, and an allocator
struct Gpu
{
    Instance instance;   // first: destroyed last
    Device   device;
};
static std::unique_ptr<Gpu> MakeGpu()
{
    auto instance = InstanceBuilder().SetApplicationName("lesson 16 traces").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    DeviceBuilder builder;
    builder.SetPresentRequired(false);
    auto device = builder.Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    return std::unique_ptr<Gpu>(new Gpu{std::move(instance).Value(), std::move(device).Value()});
}
static MemoryAllocator MakeAllocator(const Device& device) { return AllocatorBuilder().Build(device).Value(); }
static bool Refused(const Result<void>& r) { return !r && r.GetError().Code() == ErrorCode::InvalidArgument; }
static const VkDeviceSize top = UINT64_MAX;   // 2^64 - 1, the largest VkDeviceSize

// =====================================================================================================================
// Step 1: one value, by numbers. The table is a model of memory that is not coherent; this machine has none (Step 5).
// Step 2: the figure's numbers, 100 + 50 in atoms of 64: offset 64, size 128 (step10 checks it).
// Step 2 / Step 5: the atom and the memory type, as this machine reports them (make.out says the same).
TRACE(byhand_step5_machine)
{
    Restart();
    auto gpu = MakeGpu();
    // what this ran on: the device's Vulkan version and the validation layer's (also in make.out)
    const uint32_t api = gpu->device.Properties().apiVersion;
    std::printf("device %s, Vulkan %u.%u.%u\n", gpu->device.Properties().deviceName, VK_API_VERSION_MAJOR(api),
                VK_API_VERSION_MINOR(api), VK_API_VERSION_PATCH(api));
    uint32_t layerCount = 0;
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
    std::vector<VkLayerProperties> layers(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, layers.data());
    uint32_t layerVersion = 0;
    for (const VkLayerProperties& l : layers)
        if (std::strcmp(l.layerName, "VK_LAYER_KHRONOS_validation") == 0) layerVersion = l.specVersion;
    std::printf("VK_LAYER_KHRONOS_validation %u.%u.%u\n", VK_API_VERSION_MAJOR(layerVersion),
                VK_API_VERSION_MINOR(layerVersion), VK_API_VERSION_PATCH(layerVersion));
    CHECK(api == VK_MAKE_API_VERSION(0, 1, 4, 318) && layerVersion == VK_MAKE_API_VERSION(0, 1, 4, 357));
    CHECK(gpu->device.Properties().limits.nonCoherentAtomSize == 64u);
    VkPhysicalDeviceMemoryProperties m{};
    vkGetPhysicalDeviceMemoryProperties(gpu->device.PhysicalHandle(), &m);
    CHECK(m.memoryTypeCount == 1u);
    CHECK(m.memoryTypes[0].propertyFlags == (VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                             VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT));
    // Step 5 and Step 12: on this machine Flush and Invalidate call no Vulkan function
    MemoryAllocator allocator = MakeAllocator(gpu->device);
    auto a = allocator.Allocate(300u, 16u, ~0u, MemoryUsage::HostVisible);
    const Result<void> flushed = allocator.Flush(*a);
    const Result<void> invalidated = allocator.Invalidate(*a, 10u, 20u);
    CHECK(a && allocator.IsCoherent(*a) && flushed.HasValue() && invalidated.HasValue());
    CHECK(calls.flushes == 0 && calls.invalidates == 0);
    allocator.Free(*a);
}

// Step 3: two allocations of 100 bytes, alignment 16: 0 and 112 on coherent memory; with the atom rule, 0 and 128
// (step11 checks 128, byhand_step11 checks 112).

// Step 6: one flush followed through the three levels (the table): the allocation at 128 of its block, the buffer's
// bytes 3 to 7, block bytes 131 to 135, widened to offset 128, size 64.
TRACE(byhand_step6_levels)
{
    Restart();
    auto gpu = MakeGpu();
    MemoryAllocator allocator = MakeAllocator(gpu->device);
    pretend.notCoherent = true;
    auto first = allocator.Allocate(100u, 16u, ~0u, MemoryUsage::HostCached);
    CHECK(first && first->offset == 0u);
    auto made = BufferBuilder().SetSize(1000u).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT).SetMemory(MemoryUsage::HostCached)
                    .Build(gpu->device, allocator);
    CHECK(made.HasValue());
    Buffer buffer = std::move(made).Value();
    // the buffer's allocation: block offset 128, 1000 bytes (as large as the buffer, Lesson 15, Step 14). 128 because
    // the buffer asks for an alignment of 64 here: with or without the atom rule (the wrong version keeps it at 128)
    CHECK(buffer.MappedData() == static_cast<char*>(first->mapped) + 128);
    WRONG("alloc_not_raised", buffer.MappedData() == static_cast<char*>(first->mapped) + 128);
    const Result<void> part = buffer.Flush(3u, 5u);
    CHECK(part.HasValue());
    CHECK(calls.flushes == 1 && calls.last.offset == 128u && calls.last.size == 64u);
    // VK_WHOLE_SIZE: the rest of the buffer, 1000 bytes: block bytes 128 to 1127, widened to 128 + 1024
    const Result<void> whole = buffer.Flush();
    CHECK(whole.HasValue());
    CHECK(calls.flushes == 2 && calls.last.offset == 128u && calls.last.size == 1024u);
    allocator.Free(*first);
}

// Step 7: a sum that wraps
TRACE(step7_wrap)
{
    VkDeviceSize offset = 100u;             // where the range starts, in a memory of 4096 bytes
    CHECK(offset == 100u);
    VkDeviceSize size = UINT64_MAX - 50u;   // 2^64 - 51: a size passed by mistake
    CHECK(size == 18446744073709551565u);
    VkDeviceSize end = offset + size;       // 49: the sum went past 2^64 - 1 and wrapped round
    CHECK(end == 49u);
    bool tooBig = size > 4096u - offset;    // true: compared with what is left, 3996, nothing wraps
    CHECK(tooBig);
}

TRACE(byhand_step7)
{
    // 4090 + 1000 = 5090, past 4096; the short last atom of a 4090-byte memory starts at 4032 and is 58 bytes long
    CHECK(VkDeviceSize{4090u} + 1000u == 5090u);
    CHECK(4090u / 64u * 64u == 4032u && 4090u - 4032u == 58u);
    // the usual rounding up, (end + atom - 1) / atom * atom, near the top: 2^64 - 6 + 63 wraps to 57, rounds to 0
    const VkDeviceSize end = top - 5u;
    CHECK(end + 63u == 57u && (end + 63u) / 64u * 64u == 0u);
    // the reminder: with VkDeviceSize x = 0u, x - 1u is 2^64 - 1
    VkDeviceSize x = 0u;
    CHECK(x - 1u == top);
    // Step 7: 100 + (2^64 - 51) wraps to 49; what is left after offset 100 of 4096 is 3996
    CHECK(VkDeviceSize{100u} + (top - 50u) == 49u && 4096u - VkDeviceSize{100u} == 3996u);
}

// =====================================================================================================================
// Step 9
TRACE(step9)
{
    const VkMemoryPropertyFlags visible = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT;     // the CPU can map it
    const VkMemoryPropertyFlags coherent = VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;   // kept in step by the hardware
    const VkMemoryPropertyFlags cached = VK_MEMORY_PROPERTY_HOST_CACHED_BIT;       // the CPU's cache keeps a copy

    VkDeviceSize a = MappedAlignment(16u, visible, 64u);             // 64: visible, not coherent
    CHECK(a == 64u);
    VkDeviceSize b = MappedAlignment(256u, visible | cached, 64u);   // 256: already a multiple of 64
    CHECK(b == 256u);
    VkDeviceSize c = MappedAlignment(16u, visible | coherent, 64u);  // 16: coherent memory needs no flush
    CHECK(c == 16u);
    VkDeviceSize d = MappedAlignment(16u, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, 64u);
                                                                     // 16: the CPU cannot map it
    CHECK(d == 16u);
    WRONG("align_atom_only", a == 64u && b == 64u && c == 16u && d == 16u);
    WRONG("align_coherent_too", a == 64u && b == 256u && c == 64u && d == 16u);
}

TRACE(byhand_step9)
{
    CHECK(MappedAlignment(128u, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, 64u) == 128u);
    CHECK(MappedAlignment(16u, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, 1u) == 16u);
    CHECK(MappedAlignment(16u, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT |
                          VK_MEMORY_PROPERTY_HOST_CACHED_BIT, 64u) == 16u);
}

// =====================================================================================================================
// Step 10
TRACE(step10)
{
    VkDeviceMemory memory = reinterpret_cast<VkDeviceMemory>(uintptr_t{0x1234u});
                                         // a made-up handle: MakeMappedRange only copies it
    VkMappedMemoryRange r = MakeMappedRange(memory, 4096u, 200u, 10u, 64u);
                                         // r: offset 192, size 64 (bytes 192 to 255),
                                         //    sType VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE,
                                         //    pNext null, memory 0x1234
    CHECK(r.offset == 192u && r.size == 64u);
    CHECK(r.sType == VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE && r.pNext == nullptr && r.memory == memory);
}

// the further cases: (memory size, offset, size, atom) -> (offset, size)
TRACE(byhand_step10_table)
{
    const VkDeviceMemory m = reinterpret_cast<VkDeviceMemory>(uintptr_t{0x1234u});
    auto is = [&](VkDeviceSize ms, VkDeviceSize o, VkDeviceSize s, VkDeviceSize atom, VkDeviceSize wo, VkDeviceSize ws) {
        const VkMappedMemoryRange r = MakeMappedRange(m, ms, o, s, atom);
        return r.offset == wo && r.size == ws;
    };
    CHECK(is(4096u, 100u, 50u, 64u, 64u, 128u));   // Step 2's range
    CHECK(is(4096u, 128u, 64u, 64u, 128u, 64u));
    CHECK(is(4096u, 70u, 1u, 64u, 64u, 64u));
    CHECK(is(4096u, 4000u, 96u, 64u, 3968u, 128u));
    CHECK(is(4090u, 4050u, 40u, 64u, 4032u, 58u));
    CHECK(is(4096u, 4090u, 1000u, 64u, 4032u, 64u));
    CHECK(is(4096u, 100u, VK_WHOLE_SIZE, 64u, 64u, VK_WHOLE_SIZE));
    CHECK(is(4096u, 5000u, VK_WHOLE_SIZE, 64u, 4992u, 0u));
    CHECK(is(4096u, 4096u, 10u, 64u, 4096u, 0u));
    CHECK(is(top - 1u, top - 10u, 5u, 64u, top - 63u, 62u));
    CHECK(is(4096u, 101u, 7u, 1u, 101u, 7u));
    CHECK(is(4096u, 101u, 7u, 0u, 101u, 7u));
    CHECK(is(4096u, 100u, top - 50u, 64u, 64u, 4032u));
    // By hand: the wrong versions
    const VkMappedMemoryRange whole = MakeMappedRange(m, 4096u, 5000u, VK_WHOLE_SIZE, 64u);
    WRONG("range_whole_first", whole.size == VK_WHOLE_SIZE);
    const VkMappedMemoryRange shortEnd = MakeMappedRange(m, 4090u, 4050u, 40u, 64u);
    WRONG("range_round_unclamped", shortEnd.offset == 4032u && shortEnd.offset + shortEnd.size == 4096u);
    const VkMappedMemoryRange high = MakeMappedRange(m, top - 1u, top - 10u, 5u, 64u);
    WRONG("range_add_atom_minus_1", high.offset == top - 63u && high.offset + high.size == 0u);
    const VkMappedMemoryRange wrap = MakeMappedRange(m, 4096u, 100u, top - 50u, 64u);
    WRONG("range_sum_then_clamp", wrap.offset == 64u && wrap.size == 0u);
    // and the same wrong version on every other row gives the right answer: no test tells it apart
    WRONG("range_sum_then_clamp", is(4096u, 4000u, 96u, 64u, 3968u, 128u) && is(4090u, 4050u, 40u, 64u, 4032u, 58u)
                                  && is(4096u, 4090u, 1000u, 64u, 4032u, 64u) && is(top - 1u, top - 10u, 5u, 64u, top - 63u, 62u));
}

// =====================================================================================================================
// Step 11
TRACE(step11)
{
    Restart();                                                     //~
    auto gpu = MakeGpu();                                          //~
    MemoryAllocator allocator = MakeAllocator(gpu->device);        //~
    pretend.notCoherent = true;          // memory type 0 is now reported without HOST_COHERENT
    auto a = allocator.Allocate(100u, 16u, ~0u, MemoryUsage::HostCached);
                                         // a: offset 0, in a new block
    CHECK(a && a->offset == 0u && a->size == 100u && allocator.Stats().blockCount == 1u);
    auto b = allocator.Allocate(100u, 16u, ~0u, MemoryUsage::HostCached);
                                         // b: offset 128, the next atom; not 112
    CHECK(b && b->offset == 128u && b->memory == a->memory);
    WRONG("alloc_not_raised", b && b->offset == 112u);
    allocator.Free(*a);                                            //~
    allocator.Free(*b);                                            //~
}

TRACE(byhand_step11)
{
    Restart();
    auto gpu = MakeGpu();
    MemoryAllocator allocator = MakeAllocator(gpu->device);
    // the same two, on the real (coherent) memory: 0 and 112
    auto a = allocator.Allocate(100u, 16u, ~0u, MemoryUsage::HostCached);
    auto b = allocator.Allocate(100u, 16u, ~0u, MemoryUsage::HostCached);
    CHECK(a && b && a->offset == 0u && b->offset == 112u);
    // the block keeps its flags: IsCoherent is true on this machine
    CHECK(allocator.IsCoherent(*a));
    WRONG("alloc_flags_not_kept", !allocator.IsCoherent(*a));
    // an alignment of 4 asked for after 100 bytes, under the atom rule: 128 (the larger of 4 and 64); 100 without it
    pretend.notCoherent = true;
    MemoryAllocator other = MakeAllocator(gpu->device);
    auto c = other.Allocate(100u, 16u, ~0u, MemoryUsage::HostCached);
    auto d = other.Allocate(10u, 4u, ~0u, MemoryUsage::HostCached);
    CHECK(c && d && c->offset == 0u && d->offset == 128u);
    WRONG("alloc_not_raised", c && d && c->offset == 0u && d->offset == 100u);
    other.Free(*c); other.Free(*d);
    allocator.Free(*a); allocator.Free(*b);
}

// =====================================================================================================================
// Step 12: on this machine's memory, which is coherent
TRACE(step12)
{
    Restart();                                                     //~
    auto gpu = MakeGpu();                                          //~
    MemoryAllocator allocator = MakeAllocator(gpu->device);        //~
    auto a = allocator.Allocate(300u, 16u, ~0u, MemoryUsage::HostVisible);
                                                // a: 300 bytes of coherent, mapped memory
    CHECK(a && a->mapped != nullptr && a->size == 300u);
    bool coherent = allocator.IsCoherent(*a);   // true: its block kept HOST_COHERENT
    CHECK(coherent);
    Result<void> f = allocator.Flush(*a);       // success; calls.flushes 0: nothing to do
    CHECK(f.HasValue() && calls.flushes == 0);
    WRONG("flush_coherent_anyway", f.HasValue() && calls.flushes == 1);
    Result<void> g = allocator.Flush(*a, 0u, 301u);
                                                // InvalidArgument: one byte past the end
    CHECK(Refused(g));
    Result<void> h = allocator.Invalidate(*a, 301u);
                                                // InvalidArgument: it starts past the end
    CHECK(Refused(h));
    Result<void> i = allocator.Flush(Allocation{});
                                                // InvalidArgument: not this allocator's
    CHECK(Refused(i));
    bool none = allocator.IsCoherent(Allocation{});
                                                // false, for the same reason
    CHECK(!none);
    allocator.Free(*a);                                            //~
}

// Step 12: the further case, the same calls on memory reported as not coherent
TRACE(step12_pretend)
{
    Restart();                                                     //~
    auto gpu = MakeGpu();                                          //~
    MemoryAllocator allocator = MakeAllocator(gpu->device);        //~
    pretend.notCoherent = true;
    auto a = allocator.Allocate(100u, 16u, ~0u, MemoryUsage::HostCached);
                                                // a: offset 0
    CHECK(a && a->offset == 0u);
    auto b = allocator.Allocate(100u, 16u, ~0u, MemoryUsage::HostCached);
                                                // b: offset 128 (Step 11)
    CHECK(b && b->offset == 128u);
    bool coherent = allocator.IsCoherent(*b);   // false
    CHECK(!coherent);
    Result<void> f = allocator.Flush(*b, 10u, 20u);
                                                // success; calls.flushes 1, with the range
                                                // offset 128, size 64: b's bytes 10 to 29 are
                                                // block bytes 138 to 157, widened
    CHECK(f.HasValue() && calls.flushes == 1 && calls.last.offset == 128u && calls.last.size == 64u);
    CHECK(calls.last.memory == b->memory);
    Result<void> w = allocator.Invalidate(*b);  // success; calls.invalidates 1, with the range
                                                // offset 128, size 128: all of b, block bytes
                                                // 128 to 227, widened to 128 to 255
    CHECK(w.HasValue() && calls.invalidates == 1 && calls.last.offset == 128u && calls.last.size == 128u);
    WRONG("flush_whole_handed_on", w.HasValue() && calls.invalidates == 1 && calls.last.offset == 128u
                                   && calls.last.size == VK_WHOLE_SIZE);
    Result<void> z = allocator.Flush(*b, 100u, 0u);
                                                // success; calls.flushes still 1: no byte
    CHECK(z.HasValue() && calls.flushes == 1);
    allocator.Free(*a);                                            //~
    allocator.Free(*b);                                            //~
}

TRACE(byhand_step12)
{
    Restart();
    auto gpu = MakeGpu();
    MemoryAllocator allocator = MakeAllocator(gpu->device);
    auto a = allocator.Allocate(300u, 16u, ~0u, MemoryUsage::HostVisible);
    // one from another allocator: block index 0 in both, a different VkDeviceMemory
    MemoryAllocator other = MakeAllocator(gpu->device);
    auto b = other.Allocate(300u, 16u, ~0u, MemoryUsage::HostVisible);
    CHECK(a && b && a->blockIndex == 0u && b->blockIndex == 0u && a->memory != b->memory);
    const Result<void> foreignFlush = allocator.Flush(*b);
    const int flushesAfter = calls.flushes;
    const Result<void> foreignInvalidate = allocator.Invalidate(*b);
    CHECK(Refused(foreignFlush) && Refused(foreignInvalidate) && !allocator.IsCoherent(*b) && flushesAfter == 0);
    // the wrong version: success, and one real flush, of this allocator's block 0
    WRONG("ownership_index_only", foreignFlush.HasValue() && flushesAfter == 1 && calls.last.memory == a->memory);
    // the bounds as one sum: offset 10 and a size of 2^64 - 6 wrap to 4, which "fits"
    const Result<void> huge = allocator.Flush(*a, 10u, top - 5u);
    CHECK(Refused(huge));
    WRONG("flush_bounds_sum", huge.HasValue());
    // a range ending exactly at the end, and 0 bytes at the end: accepted
    const Result<void> noneOfMine = allocator.Invalidate(Allocation{});
    CHECK(Refused(noneOfMine));
    const Result<void> full = allocator.Flush(*a, 0u, 300u);
    const Result<void> empty = allocator.Flush(*a, 300u, 0u);
    CHECK(full.HasValue() && empty.HasValue());
    other.Free(*b);
    allocator.Free(*a);
}

// =====================================================================================================================
// Step 13: a buffer of 1000 bytes on this machine's (coherent) memory
TRACE(step13)
{
    Restart();                                                     //~
    auto gpu = MakeGpu();                                          //~
    MemoryAllocator allocator = MakeAllocator(gpu->device);        //~
    Buffer buffer = BufferBuilder().SetSize(1000u).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT).SetMemory(MemoryUsage::HostVisible).Build(gpu->device, allocator).Value();   //~
    Result<void> f = buffer.Flush();             // success: the whole buffer
    CHECK(f.HasValue());
    Result<void> g = buffer.Flush(1000u, 0u);    // success: no byte, at the end
    CHECK(g.HasValue());
    Result<void> h = buffer.Flush(998u, 3u);     // InvalidArgument: one byte past the end
    CHECK(Refused(h));
    Result<void> i = buffer.Invalidate(1001u);   // InvalidArgument: it starts past the end
    CHECK(Refused(i));
    Buffer moved = std::move(buffer);            // buffer owns nothing now
    Result<void> j = buffer.Flush();             // InvalidArgument: no memory to flush
    CHECK(Refused(j));
    Result<void> k = moved.Flush();              // success
    CHECK(k.HasValue());
    const Result<void> l = buffer.Invalidate();                    //~
    CHECK(Refused(l));
}

TRACE(byhand_step13)
{
    Restart();
    auto gpu = MakeGpu();
    MemoryAllocator allocator = MakeAllocator(gpu->device);
    Buffer buffer = BufferBuilder().SetSize(1000u).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT).SetMemory(MemoryUsage::HostVisible)
                        .Build(gpu->device, allocator).Value();
    // the tests' other ranges: 5 bytes at 3, 3 at 997, an invalidate of the whole buffer
    const Result<void> a = buffer.Flush(3u, 5u);
    const Result<void> b = buffer.Invalidate(997u, 3u);
    const Result<void> c = buffer.Invalidate();
    CHECK(a.HasValue() && b.HasValue() && c.HasValue());
    // a size near 2^64 is refused
    const Result<void> huge = buffer.Flush(10u, top - 5u);
    CHECK(Refused(huge));
    CHECK(calls.flushes == 0 && calls.invalidates == 0);
}
