/**
 * @file    Test11Allocator.cpp
 * @brief   Lesson 11. The range bookkeeping inside a memory block.
 * @details The free list first: no Vulkan, and the mistakes that matter, tested with sizes chosen to provoke them rather
 *          than sizes a GPU would produce. Then the allocator itself, on the GPU: real memory, real buffers bound to it, and
 *          the validation layer as referee. Without a Vulkan device those are recorded as skipped (GpuSupport.hpp).
 */
#include "TestSupport.hpp"
#include "GpuDevice.hpp"
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;

TEST_SUITE("L11")
{

FRG_TEST("A fresh list offers the whole block",
         "Before anything is taken, every byte is available as one range.",
         "One range, offset zero, size equal to the block.")
{
    FreeList list{1024u};
    CHECK(list.TotalFree() == 1024u);
    CHECK(list.LargestFree() == 1024u);
    CHECK(list.RangeCount() == 1u);
}

FRG_TEST("Taking bytes reduces what is free",
         "The simplest possible allocation. Everything else builds on it.",
         "Take from a range, then shrink or remove that range.")
{
    FreeList list{1024u};
    const auto offset = list.Take(256u, 1u);
    REQUIRE(offset.has_value());
    CHECK(*offset == 0u);
    CHECK(list.TotalFree() == 768u);
}

FRG_TEST("A returned offset honours the requested alignment",
         "Vulkan reports an alignment in VkMemoryRequirements and binding at a "
         "misaligned offset is invalid. Without the validation layer nothing "
         "tells you; the corruption shows up later, somewhere far from here.",
         "Round the range's start upward to the alignment before deciding "
         "whether the request fits.")
{
    FreeList list{1024u};
    CHECK(list.Take(10u, 1u).has_value());        // leaves offset 10 free
    const auto aligned = list.Take(64u, 256u);
    REQUIRE(aligned.has_value());
    CHECK(*aligned % 256u == 0u);
}

FRG_TEST("Alignment padding is counted against the range",
         "This is the subtle one. A free range of exactly the requested size "
         "may still not fit, because aligning the start upward eats into it. "
         "Code that checks size before aligning hands back an offset that "
         "runs past the end of the block.",
         "Compute the aligned offset first, then check that the range still "
         "has room from there.")
{
    FreeList list{300u};
    REQUIRE(list.Take(10u, 1u).has_value());   // 290 bytes free from offset 10
    // Aligning to 256 moves the start to 256, leaving only 44 usable bytes.
    CHECK_FALSE(list.Take(64u, 256u).has_value());
    CHECK(list.Take(44u, 256u).has_value());
}

FRG_TEST("A request larger than the block is refused",
         "Refusing is correct. The allocator above will then give the caller a "
         "block of its own rather than corrupting this one.",
         "Return nothing rather than clamping the size. A huge size that \"fits\" means padding + size wrapped round: "
         "compare padding with the range first, then size with what is left.")
{
    FreeList list{128u};
    CHECK_FALSE(list.Take(256u, 1u).has_value());
    CHECK(list.TotalFree() == 128u);
    // A range at offset 1, so aligning to 16 pads by 15: 15 + (2^64 - 9) wraps round to 6, which a sum would call a fit.
    FreeList shifted{1024u};
    REQUIRE(shifted.Take(1u, 1u) == VkDeviceSize{0u});
    CHECK_FALSE(shifted.Take(~VkDeviceSize{0u} - 8u, 16u).has_value());
    CHECK(shifted.TotalFree() == 1023u);
}

FRG_TEST("Returned ranges become available again",
         "Freeing is half of an allocator, and the half that is easy to get "
         "subtly wrong because nothing fails immediately.",
         "Insert the range back, keeping the list sorted by offset.")
{
    FreeList list{1024u};
    const auto offset = list.Take(256u, 1u);
    REQUIRE(offset.has_value());
    list.Give(*offset, 256u);
    CHECK(list.TotalFree() == 1024u);
}

FRG_TEST("Adjacent free ranges merge back into one",
         "Without merging, a block that has been used and freed a thousand "
         "times has a thousand tiny ranges and cannot satisfy a large request "
         "despite being entirely empty. That is fragmentation, and it shows up "
         "as an out-of-memory error on a machine with free memory.",
         "After inserting, look at the range before and the range after. If "
         "either touches this one exactly, they are one range.")
{
    FreeList list{1024u};
    const auto a = list.Take(256u, 1u);
    const auto b = list.Take(256u, 1u);
    const auto c = list.Take(256u, 1u);
    REQUIRE(a.has_value()); REQUIRE(b.has_value()); REQUIRE(c.has_value());

    list.Give(*a, 256u);
    list.Give(*c, 256u);
    list.Give(*b, 256u);   // this one touches both neighbours

    CHECK(list.TotalFree() == 1024u);
    CHECK(list.RangeCount() == 1u);
    CHECK(list.LargestFree() == 1024u);
}

FRG_TEST("Non-adjacent ranges stay separate",
         "Merging must be based on ranges actually touching, not on them both "
         "being free. Merging across a live allocation would hand out memory "
         "that is still in use.",
         "Two ranges merge only when one ends exactly where the other begins.")
{
    FreeList list{1024u};
    const auto a = list.Take(256u, 1u);
    const auto b = list.Take(256u, 1u);
    const auto c = list.Take(256u, 1u);
    REQUIRE(a.has_value()); REQUIRE(b.has_value()); REQUIRE(c.has_value());
    list.Give(*a, 256u);
    list.Give(*c, 256u);   // b is still taken and sits between them
    CHECK(list.RangeCount() == 2u);

    // Two free ranges of different sizes, the larger first: the counts add them up and find the larger.
    FreeList two{1024u};
    const auto big = two.Take(512u, 1u);
    REQUIRE(big.has_value());
    REQUIRE(two.Take(256u, 1u).has_value());       // stays taken, between the two free ranges
    two.Give(*big, 512u);                          // free: [0, 512) and [768, 1024)
    CHECK(two.RangeCount() == 2u);
    CHECK(two.TotalFree() == 768u);
    CHECK(two.LargestFree() == 512u);
}

FRG_TEST("A fully used block offers nothing",
         "The allocator above uses this to decide it needs another block.",
         "Zero free means zero ranges, not one range of size zero.")
{
    FreeList list{256u};
    REQUIRE(list.Take(256u, 1u).has_value());
    CHECK(list.TotalFree() == 0u);
    CHECK(list.LargestFree() == 0u);
    CHECK_FALSE(list.Take(1u, 1u).has_value());
}

FRG_TEST("Many allocate and free cycles do not leak space",
         "The property that matters over an application's lifetime. If this "
         "drifts downward, something is being lost on every cycle.",
         "Run it in a loop and compare the total against the start. A slow "
         "leak is invisible in a single round trip.")
{
    FreeList list{4096u};
    for (int cycle = 0; cycle < 200; ++cycle) {
        const auto a = list.Take(128u, 64u);
        const auto b = list.Take(512u, 256u);
        REQUIRE(a.has_value());
        REQUIRE(b.has_value());
        list.Give(*b, 512u);
        list.Give(*a, 128u);
    }
    CHECK(list.TotalFree() == 4096u);
    CHECK_MESSAGE(list.RangeCount() == 1u,
                  "after 200 allocate-and-free cycles the free list is in " << list.RangeCount()
                  << " ranges, not one: does Give merge with the range before as well as the range after?");
}

FRG_TEST("An allocator builder sets block size, flags and structures",
         "The block size, the allocate flags — device addresses above all, which Lesson 75 teaches — and your "
         "own structures. A block of 0 bytes is a bug.",
         "One field per setter; OR the flags; SetDeviceAddresses sets or clears one bit.")
{
    VkMemoryPriorityAllocateInfoEXT priority{};  priority.sType = VK_STRUCTURE_TYPE_MEMORY_PRIORITY_ALLOCATE_INFO_EXT;
    const auto b = AllocatorBuilder().SetBlockSize(16u << 20).SetDeviceAddresses(true).AddExtensionStruct(&priority);
    CHECK(b.Desc().blockSize == (16u << 20));
    CHECK(b.Desc().allocateFlags == VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT);
    REQUIRE(b.Desc().extensionStructs.size() == 1u);
    const auto off = AllocatorBuilder().AddAllocateFlags(VK_MEMORY_ALLOCATE_DEVICE_MASK_BIT).SetDeviceAddresses(true).SetDeviceAddresses(false);
    CHECK(off.Desc().allocateFlags == VK_MEMORY_ALLOCATE_DEVICE_MASK_BIT);          // the other bit survives
    FRG::Test::ExpectAssertions expect;
    const auto zero = AllocatorBuilder().SetBlockSize(0u);
    CHECK(expect.Count() == 1);
    CHECK(zero.Desc().blockSize == AllocatorDesc{}.blockSize);
}

FRG_TEST("A block's allocate info carries its flags, then your structures",
         "The size and memory type land in VkMemoryAllocateInfo. With flags, a VkMemoryAllocateFlagsInfo — in "
         "storage you own — comes first in the chain, then your structures; with none, your structures come "
         "straight after.",
         "Fill flagsStorage only if there are flags; link the structures with LinkExtensionStructs.")
{
    VkMemoryPriorityAllocateInfoEXT priority{};  priority.sType = VK_STRUCTURE_TYPE_MEMORY_PRIORITY_ALLOCATE_INFO_EXT;
    AllocatorDesc d; d.allocateFlags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT; d.extensionStructs = {&priority};
    VkMemoryAllocateFlagsInfo flags{};
    const VkMemoryAllocateInfo info = MakeMemoryAllocateInfo(d, 1u << 20, 3u, flags);
    CHECK(info.sType == VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO);
    CHECK(info.allocationSize == (1u << 20));
    CHECK(info.memoryTypeIndex == 3u);
    CHECK(info.pNext == &flags);
    CHECK(flags.sType == VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO);
    CHECK(flags.flags == VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT);
    CHECK(flags.pNext == &priority);
    AllocatorDesc plain; plain.extensionStructs = {&priority};
    VkMemoryAllocateFlagsInfo unused{};
    CHECK(MakeMemoryAllocateInfo(plain, 64u, 0u, unused).pNext == &priority);
    CHECK(MakeMemoryAllocateInfo(AllocatorDesc{}, 64u, 0u, unused).pNext == nullptr);
}

// ------------------------------------------------------------------ the allocator, on the GPU

// A raw buffer, made without Lesson 15's Buffer class: the allocator must serve a buffer however it was made.
static VkBuffer RawBuffer(VkDevice device, VkDeviceSize size, VkBufferUsageFlags usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
{
    VkBufferCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    info.size = size;
    info.usage = usage;
    VkBuffer buffer = VK_NULL_HANDLE;
    REQUIRE(vkCreateBuffer(device, &info, nullptr, &buffer) == VK_SUCCESS);
    return buffer;
}

FRG_TEST("An allocator is created, starts empty, and says how it was made",
         "Every buffer and image from Lesson 15 on gets its memory here; its first log line is how a slow program's block "
         "size gets noticed.",
         "Create asks Vulkan for nothing yet - blocks come with the first allocation - so Stats is all zeros. Log at Info: "
         "\"Memory allocator created: \", the block size in MiB, and whether device addresses are on.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto gpu = FRG::Test::MakeGpu();
        auto sink = std::make_shared<MemorySink>();
        Log::AddSink(sink);
        auto allocator = MemoryAllocator::Create(gpu.device);
        Log::ClearSinks();
        REQUIRE_MESSAGE(allocator, "no allocator: " << (allocator ? "" : allocator.GetError().Detail()));
        const AllocatorStats stats = allocator->Stats();
        CHECK_MESSAGE(stats.blockCount == 0u, stats.blockCount << " block(s) before any allocation");
        CHECK(stats.liveAllocations == 0u);
        const auto records = sink->Records();
        const bool said = std::any_of(records.begin(), records.end(), [](const LogRecord& r) {
            return r.level == LogLevel::Info && r.message.rfind("Memory allocator created: 64 MiB blocks", 0) == 0; });
        CHECK_MESSAGE(said, "no Info line beginning \"Memory allocator created: 64 MiB blocks\"");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("An allocation serves a real buffer: bound at its offset, without complaint",
         "Memory is only useful once something is bound to it. Binding checks everything at once - the offset's alignment, "
         "the range fitting the block, the memory type being one the buffer accepts - and the layer reports any of them.",
         "A validation error at vkBindBufferMemory means the allocation broke one of the buffer's requirements: align the "
         "offset UP to the alignment asked for (aligning consumes bytes), and choose a type whose bit is in typeBits.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto gpu = FRG::Test::MakeGpu();
        auto allocator = MemoryAllocator::Create(gpu.device);
        REQUIRE(allocator);
        const VkDevice device = gpu.device.Handle();
        // An unaligned allocation first, so the buffer's range starts somewhere that needs aligning.
        auto first = allocator->Allocate(3u, 1u, ~0u, MemoryUsage::HostVisible);
        REQUIRE(first);
        const VkBuffer buffer = RawBuffer(device, 1000u);
        VkMemoryRequirements req{};
        vkGetBufferMemoryRequirements(device, buffer, &req);
        auto a = allocator->Allocate(req.size, req.alignment, req.memoryTypeBits, MemoryUsage::HostVisible);
        REQUIRE_MESSAGE(a, "no allocation for a 1000-byte buffer: " << (a ? "" : a.GetError().Detail()));
        CHECK(a->IsValid());
        CHECK_MESSAGE(a->offset % req.alignment == 0u, "offset " << a->offset << " is not a multiple of the alignment " << req.alignment);
        CHECK_MESSAGE(a->size >= req.size, "size " << a->size << " is less than the " << req.size << " asked for");
        CHECK_MESSAGE(a->mapped != nullptr, "host-visible memory came back unmapped");
        CHECK(vkBindBufferMemory(device, buffer, a->memory, a->offset) == VK_SUCCESS);
        vkDestroyBuffer(device, buffer, nullptr);
        allocator->Free(*a);
        allocator->Free(*first);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Allocations share a block, aligned, and never overlap",
         "One vkAllocateMemory per buffer runs out: the specification promises only 4096 allocations alive at once. Sharing blocks is the "
         "point of the allocator - and two allocations overlapping is memory corruption that no error ever reports.",
         "A block per allocation means existing blocks were never searched; overlaps mean the free range was not split, or "
         "was split before aligning. Search blocks of the chosen type first; carve [aligned start, start + size) and keep "
         "what is left on either side.")
{
    FRG_REQUIRE_GPU();
    auto gpu = FRG::Test::MakeGpu();
    auto allocator = MemoryAllocator::Create(gpu.device);
    REQUIRE(allocator);
    std::vector<Allocation> all;
    for (VkDeviceSize size : {1000u, 24u, 4096u, 7u, 500u}) {
        auto a = allocator->Allocate(size, 256u, ~0u, MemoryUsage::DeviceLocal);
        REQUIRE(a);
        CHECK_MESSAGE(a->offset % 256u == 0u, "offset " << a->offset << " is not aligned to 256");
        all.push_back(*a);
    }
    const AllocatorStats stats = allocator->Stats();
    CHECK_MESSAGE(stats.blockCount == 1u, "five small allocations used " << stats.blockCount << " blocks");
    CHECK_MESSAGE(stats.liveAllocations == 5u, stats.liveAllocations << " live allocations counted, not 5");
    for (size_t i = 0; i < all.size(); ++i)
        for (size_t j = i + 1; j < all.size(); ++j)
            if (all[i].memory == all[j].memory)
                CHECK_MESSAGE((all[i].offset + all[i].size <= all[j].offset || all[j].offset + all[j].size <= all[i].offset),
                              "allocations " << i << " and " << j << " overlap: [" << all[i].offset << ", " << all[i].offset + all[i].size
                              << ") and [" << all[j].offset << ", " << all[j].offset + all[j].size << ")");
    for (const Allocation& a : all) allocator->Free(a);
    CHECK(allocator->Stats().liveAllocations == 0u);
}

FRG_TEST("An allocation larger than a block gets one of its own, with a warning",
         "A single large texture must not fail just because it is bigger than the block size - but it is a sign the block "
         "size is wrong for this program, which is worth saying.",
         "Failing here means the new block was made at the block size regardless. Make it max(block size, size), and log a "
         "Warning when size was the larger.")
{
    FRG_REQUIRE_GPU();
    auto gpu = FRG::Test::MakeGpu();
    AllocatorDesc desc;
    desc.blockSize = 1u << 20;
    auto allocator = MemoryAllocator::Create(gpu.device, desc);
    REQUIRE(allocator);
    auto sink = std::make_shared<MemorySink>();
    Log::AddSink(sink);
    auto big = allocator->Allocate(3u << 20, 256u, ~0u, MemoryUsage::DeviceLocal);
    Log::ClearSinks();
    REQUIRE_MESSAGE(big, "a 3 MiB allocation failed with 1 MiB blocks: " << (big ? "" : big.GetError().Detail()));
    CHECK_MESSAGE(allocator->Stats().totalBytes >= (3u << 20), "the block holding it is only " << allocator->Stats().totalBytes << " bytes");
    const auto records = sink->Records();
    CHECK_MESSAGE(std::any_of(records.begin(), records.end(), [](const LogRecord& r) { return r.level == LogLevel::Warning; }),
                  "no Warning for an allocation larger than a block");
    allocator->Free(*big);
}

FRG_TEST("Freed ranges merge, and are used again",
         "A long-running program allocates and frees for hours. Without merging, the block ends up in pieces too small for "
         "anything - plenty free, and nothing that fits.",
         "A second block here means the freed ranges were not merged back into one: after inserting a range, join it with "
         "the neighbour before and the neighbour after whenever they touch.")
{
    FRG_REQUIRE_GPU();
    auto gpu = FRG::Test::MakeGpu();
    AllocatorDesc desc;
    desc.blockSize = 1u << 20;
    auto allocator = MemoryAllocator::Create(gpu.device, desc);
    REQUIRE(allocator);
    const VkDeviceSize quarter = 256u << 10;
    auto a = allocator->Allocate(quarter, 256u, ~0u, MemoryUsage::DeviceLocal);
    auto b = allocator->Allocate(quarter, 256u, ~0u, MemoryUsage::DeviceLocal);
    auto c = allocator->Allocate(quarter, 256u, ~0u, MemoryUsage::DeviceLocal);
    auto d = allocator->Allocate(quarter, 256u, ~0u, MemoryUsage::DeviceLocal);
    REQUIRE((a && b && c && d));
    REQUIRE(allocator->Stats().blockCount == 1u);
    allocator->Free(*b);
    allocator->Free(*c);
    CHECK_MESSAGE(allocator->Stats().largestFreeRange >= 2 * quarter, "largest free range " << allocator->Stats().largestFreeRange
                  << " after freeing two neighbours of " << quarter << " - not merged");
    auto half = allocator->Allocate(2 * quarter, 256u, ~0u, MemoryUsage::DeviceLocal);
    REQUIRE(half);
    CHECK_MESSAGE(allocator->Stats().blockCount == 1u, "a half-block allocation made a new block, though two freed quarters sat side by side");
    allocator->Free(*a); allocator->Free(*d); allocator->Free(*half);
}

FRG_TEST("Emptied blocks can be trimmed, and every block is freed at the end",
         "Blocks are raw VkDeviceMemory: nothing frees them but the allocator. One still alive when the device goes is "
         "reported by the validation layer - and on a real GPU, is memory the program never gets back.",
         "Blocks left after TrimEmptyBlocks mean it skipped the empty ones; an error when the device goes means the "
         "destructor never called vkFreeMemory. Unmap, free, and mark the block empty rather than erasing it: live "
         "allocations still name their block by index.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto gpu = FRG::Test::MakeGpu();
        AllocatorDesc desc;
        desc.blockSize = 1u << 20;
        auto allocator = MemoryAllocator::Create(gpu.device, desc);
        REQUIRE(allocator);
        auto a = allocator->Allocate(900u << 10, 256u, ~0u, MemoryUsage::DeviceLocal);
        auto b = allocator->Allocate(900u << 10, 256u, ~0u, MemoryUsage::DeviceLocal);
        REQUIRE((a && b));
        REQUIRE(allocator->Stats().blockCount == 2u);
        allocator->Free(*a);
        allocator->TrimEmptyBlocks();
        CHECK_MESSAGE(allocator->Stats().blockCount == 1u, allocator->Stats().blockCount << " blocks after trimming; one was empty");
        auto c = allocator->Allocate(100u, 256u, ~0u, MemoryUsage::DeviceLocal);
        REQUIRE_MESSAGE(c, "allocating after a trim failed: " << (c ? "" : c.GetError().Detail()));
        // b still names its block by index: freeing it must reach that block, though the one before it was trimmed.
        allocator->Free(*b);
        CHECK_MESSAGE(allocator->Stats().liveAllocations == 1u, allocator->Stats().liveAllocations
                      << " live allocations after freeing b: b's block index named no block, or another one");
        // c still live: the destructor must free its block.
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Memory for device addresses is allocated with the flag",
         "From Lesson 75 on, shaders can read buffers through their GPU addresses. A buffer can only have one if its memory "
         "was allocated asking for it - forgotten, and the first bind is invalid.",
         "A validation error at vkBindBufferMemory means the block was allocated without VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT: "
         "put desc.allocateFlags in a VkMemoryAllocateFlagsInfo chained into every vkAllocateMemory.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto gpu = FRG::Test::MakeGpu([](DeviceBuilder& b) { b.SetBufferDeviceAddress(true); });
        auto allocator = AllocatorBuilder().SetDeviceAddresses(true).Build(gpu.device);
        REQUIRE(allocator);
        const VkDevice device = gpu.device.Handle();
        const VkBuffer buffer = RawBuffer(device, 256u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);
        VkMemoryRequirements req{};
        vkGetBufferMemoryRequirements(device, buffer, &req);
        auto a = allocator->Allocate(req.size, req.alignment, req.memoryTypeBits, MemoryUsage::DeviceLocal);
        REQUIRE(a);
        CHECK(vkBindBufferMemory(device, buffer, a->memory, a->offset) == VK_SUCCESS);
        VkBufferDeviceAddressInfo info{};
        info.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
        info.buffer = buffer;
        CHECK(vkGetBufferDeviceAddress(device, &info) != 0u);
        vkDestroyBuffer(device, buffer, nullptr);
        allocator->Free(*a);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A moved allocator keeps its blocks, and nothing is freed twice",
         "Allocators are returned by value, so each is moved at least once. A move that copies the blocks leaves two owners, "
         "and the second vkFreeMemory of the same memory is invalid.",
         "An error as the device goes means a block was freed twice, or never. The moves take the blocks and leave the "
         "source with none - so its destructor frees nothing.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto gpu = FRG::Test::MakeGpu();
        auto made = MemoryAllocator::Create(gpu.device);
        REQUIRE(made);
        auto a = made->Allocate(1000u, 256u, ~0u, MemoryUsage::DeviceLocal);
        REQUIRE(a);
        MemoryAllocator moved = std::move(made).Value();
        CHECK_MESSAGE(moved.Stats().blockCount == 1u, "the moved allocator has " << moved.Stats().blockCount << " blocks");
        MemoryAllocator again = std::move(moved);
        CHECK_MESSAGE(moved.Stats().blockCount == 0u, "the moved-from allocator still holds " << moved.Stats().blockCount << " block(s)");
        again.Free(*a);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Assigning an allocator frees what it held, and takes the other's blocks",
         "Move assignment replaces an allocator that may already own blocks. Those must be freed exactly once, and the "
         "source left owning nothing - or the device's destruction reports memory never freed, or freed twice.",
         "An error as the device goes means the old blocks were leaked or freed twice; a crash means the assignment used "
         "members after destroying them (calling your own destructor, then assigning, is that). Move *this into a "
         "temporary, whose destructor frees the old blocks, then take the other's members - unless other is *this: "
         "an allocator assigned to itself must keep its blocks.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto gpu = FRG::Test::MakeGpu();
        auto target = MemoryAllocator::Create(gpu.device);
        auto source = MemoryAllocator::Create(gpu.device);
        REQUIRE((target && source));
        REQUIRE(target->Allocate(1000u, 256u, ~0u, MemoryUsage::DeviceLocal));   // a block the assignment must free
        auto kept = source->Allocate(2000u, 256u, ~0u, MemoryUsage::DeviceLocal);
        REQUIRE(kept);
        *target = std::move(*source);
        CHECK_MESSAGE(target->Stats().blockCount == 1u, "after the assignment the target holds " << target->Stats().blockCount << " blocks, not the source's one");
        CHECK_MESSAGE(target->Stats().liveAllocations == 1u, target->Stats().liveAllocations << " live allocations: not the source's");
        CHECK_MESSAGE(source->Stats().blockCount == 0u, "the moved-from allocator still holds " << source->Stats().blockCount << " block(s)");
        MemoryAllocator& same = *target;                   // assigned to itself, through a second name
        *target = std::move(same);
        CHECK_MESSAGE(target->Stats().blockCount == 1u, "assigned to itself, the allocator holds " << target->Stats().blockCount
                      << " blocks, not its one: is there a check for this == &other?");
        CHECK_MESSAGE(target->Stats().liveAllocations == 1u, target->Stats().liveAllocations << " live allocations after assigning to itself");
        target->Free(*kept);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("An allocation of 0 bytes is a bug",
         "A resource's VkMemoryRequirements never asks for 0 bytes, so a 0 is a mistake in the caller's code - and an "
         "allocation of nothing would have no range to hand out.",
         "Check size before anything else: AssertionFailed, then return an error (InvalidArgument) without touching the blocks.")
{
    FRG_REQUIRE_GPU();
    auto gpu = FRG::Test::MakeGpu();
    auto allocator = MemoryAllocator::Create(gpu.device);
    REQUIRE(allocator);
    FRG::Test::ExpectAssertions expect;
    auto none = allocator->Allocate(0u, 16u, ~0u, MemoryUsage::DeviceLocal);
    CHECK_MESSAGE(expect.Count() == 1, expect.Count() << " assertions for an allocation of 0 bytes, not 1");
    CHECK_MESSAGE(!none, "an allocation of 0 bytes succeeded");
    if (!none) CHECK(none.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(allocator->Stats().blockCount == 0u);
}

FRG_TEST("An allocation no memory type can hold fails, and says why",
         "typeBits comes from the resource: a mistake there must fail at the allocation, with a reason - not as index 0, "
         "memory the resource cannot use.",
         "Returning something here means no type was actually matched: FindMemoryType (Lesson 10) returns an error when no "
         "type fits. When none of the usage's preferences finds one, return a NotSupported error naming the usage.")
{
    FRG_REQUIRE_GPU();
    auto gpu = FRG::Test::MakeGpu();
    auto allocator = MemoryAllocator::Create(gpu.device);
    REQUIRE(allocator);
    auto none = allocator->Allocate(256u, 16u, 0u, MemoryUsage::DeviceLocal);
    CHECK_MESSAGE(!none, "an allocation was made with typeBits 0");
    if (!none) {
        CHECK(none.GetError().Code() == ErrorCode::NotSupported);
        CHECK_MESSAGE(none.GetError().Detail().find("device local") != std::string::npos,
                      "the error does not name the usage: \"" << none.GetError().Detail() << "\"");
    }
    CHECK(allocator->Stats().blockCount == 0u);
}

} // TEST_SUITE
