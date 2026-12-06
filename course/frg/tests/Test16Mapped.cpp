/**
 * @file    Test16Mapped.cpp
 * @brief   Lesson 16. Mapped memory that is not coherent: flushes, invalidates, and the atoms they work in.
 * @details The rules first, pure arithmetic: how a range is widened to whole atoms, and how allocations in such memory
 *          are kept from sharing one. Then the GPU tests, on real mapped memory. The course's GPU (lavapipe) has only
 *          coherent memory, so its flushes and invalidates do nothing: the tests there check that they are valid, that
 *          they refuse what is wrong, and that the ranges MakeMappedRange builds pass the validation layer.
 */
#include "TestSupport.hpp"
#include "GpuDevice.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>

#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;

TEST_SUITE("L16")
{

FRG_TEST("A range is widened to whole atoms",
         "Vulkan flushes and invalidates in atoms of nonCoherentAtomSize bytes: the range's offset must be a multiple of "
         "one, and its size too unless it ends at the end of the memory. Offset 100, size 50, in atoms of 64, is offset 64, "
         "size 128.",
         "Round the offset DOWN to an atom and the end (offset + size) UP to one; the size is the difference. Rounding "
         "the size up instead, from the unrounded offset, leaves the end short.")
{
    const VkDeviceMemory memory = reinterpret_cast<VkDeviceMemory>(uintptr_t{0x1234u});
    const VkMappedMemoryRange r = MakeMappedRange(memory, 4096u, 100u, 50u, 64u);
    CHECK(r.sType == VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE);
    CHECK(r.pNext == nullptr);
    CHECK(r.memory == memory);
    CHECK_MESSAGE(r.offset == 64u, "offset " << r.offset << ", not 64: 100 rounded down to a multiple of 64");
    CHECK_MESSAGE(r.size == 128u, "size " << r.size << ", not 128: the end, 150, rounded up to 192, less the offset 64");
    const VkMappedMemoryRange aligned = MakeMappedRange(memory, 4096u, 128u, 64u, 64u);
    CHECK_MESSAGE((aligned.offset == 128u && aligned.size == 64u), "a range already in whole atoms changed: "
                  << aligned.offset << " + " << aligned.size);
    const VkMappedMemoryRange tiny = MakeMappedRange(memory, 4096u, 70u, 1u, 64u);
    CHECK_MESSAGE((tiny.offset == 64u && tiny.size == 64u), "one byte at 70 is the atom at offset 64, size 64, not "
                  << tiny.offset << " + " << tiny.size);
}

FRG_TEST("A range at the end of the memory stops there",
         "Rounding the end up must not run past the memory: the last atom may be short, and Vulkan accepts a size that "
         "is not a whole number of atoms when the range ends exactly at the memory's end.",
         "Clamp the rounded-up end to memorySize. A size of VK_WHOLE_SIZE stays VK_WHOLE_SIZE, from the rounded-down "
         "offset to the end.")
{
    const VkDeviceMemory memory = reinterpret_cast<VkDeviceMemory>(uintptr_t{0x1234u});
    const VkMappedMemoryRange last = MakeMappedRange(memory, 4096u, 4000u, 96u, 64u);
    CHECK_MESSAGE((last.offset == 3968u && last.size == 128u), "4000 + 96 in 4096 bytes gave " << last.offset << " + " << last.size);
    const VkMappedMemoryRange shortEnd = MakeMappedRange(memory, 4090u, 4050u, 40u, 64u);
    CHECK_MESSAGE(shortEnd.offset == 4032u, "offset " << shortEnd.offset << ", not 4032");
    CHECK_MESSAGE(shortEnd.offset + shortEnd.size == 4090u, "the range ends at " << shortEnd.offset + shortEnd.size
                  << ", not at the memory's end, 4090: rounded up past it");
    const VkMappedMemoryRange whole = MakeMappedRange(memory, 4096u, 100u, VK_WHOLE_SIZE, 64u);
    CHECK((whole.offset == 64u && whole.size == VK_WHOLE_SIZE));
    const VkMappedMemoryRange beyond = MakeMappedRange(memory, 4096u, 4090u, 1000u, 64u);
    CHECK_MESSAGE(beyond.offset + beyond.size == 4096u, "a range asked to run past the memory was not stopped at its end");
    const VkMappedMemoryRange outside = MakeMappedRange(memory, 4096u, 5000u, VK_WHOLE_SIZE, 64u);
    CHECK_MESSAGE(outside.size == 0u, "VK_WHOLE_SIZE from an offset past the memory is not a range: its size must be 0");
    // At the very top of 64-bit sizes, rounding the end up by adding would wrap round to a small number.
    const VkDeviceSize top = UINT64_MAX - 1u;
    const VkMappedMemoryRange high = MakeMappedRange(memory, top, UINT64_MAX - 10u, 5u, 64u);
    CHECK_MESSAGE(high.offset + high.size == top, "near 2^64 the rounded end wrapped round: it ends at " << high.offset + high.size);
}

FRG_TEST("Atoms of one byte change nothing",
         "An atom of 1 means no rounding at all: the range is exactly what was asked for. An atom of 0 is not a value "
         "Vulkan allows, but a function of numbers must not divide by it.",
         "With an atom of 1, rounding down and up are both the identity. Take an atom of 0 as 1 before dividing by it.")
{
    const VkDeviceMemory memory = reinterpret_cast<VkDeviceMemory>(uintptr_t{0x1234u});
    const VkMappedMemoryRange r = MakeMappedRange(memory, 4096u, 101u, 7u, 1u);
    CHECK((r.offset == 101u && r.size == 7u));
    const VkMappedMemoryRange zero = MakeMappedRange(memory, 4096u, 101u, 7u, 0u);
    CHECK_MESSAGE((zero.offset == 101u && zero.size == 7u), "an atom of 0 was not taken as 1");
}

FRG_TEST("The alignment rule gives the atom to non-coherent memory only",
         "Two allocations that share an atom cannot be invalidated apart: invalidating one throws away the other's "
         "unflushed writes. Coherent memory, and memory the CPU cannot see, need no such rule.",
         "The larger of the alignment and the atom, but only for memory that is HOST_VISIBLE and not HOST_COHERENT; "
         "otherwise the alignment as given.")
{
    CHECK(MappedAlignment(16u, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, 64u) == 64u);
    CHECK(MappedAlignment(256u, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_CACHED_BIT, 64u) == 256u);
    CHECK_MESSAGE(MappedAlignment(16u, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, 64u) == 16u,
                  "coherent memory was given the atom's alignment: it needs no flushes, so atoms do not matter there");
    CHECK_MESSAGE(MappedAlignment(16u, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, 64u) == 16u,
                  "memory the CPU cannot see was given the atom's alignment");
}

// ------------------------------------------------------------------ on the GPU

namespace {
struct Kit final
{
    FRG::Test::Gpu                 gpu;
    std::optional<MemoryAllocator> allocator;
};
std::unique_ptr<Kit> MakeKit(VkDeviceSize blockSize = 64u << 20)
{
    auto kit = std::make_unique<Kit>(Kit{FRG::Test::MakeGpu(), std::nullopt});
    auto allocator = AllocatorBuilder().SetBlockSize(blockSize).Build(kit->gpu.device);
    REQUIRE_MESSAGE(allocator, "no allocator: " << (allocator ? "" : allocator.GetError().Detail()));
    kit->allocator.emplace(std::move(allocator).Value());
    return kit;
}
} // namespace

FRG_TEST("The allocator says whether an allocation's memory is coherent",
         "Code that writes through a mapping must know whether a flush is needed; the memory type knows, and the "
         "allocator knows the type of every block.",
         "IsCoherent reads the block's properties, kept by Allocate when it made the block (Lesson 16, Step 11): false "
         "here means the block never kept them, or HOST_COHERENT is not tested. An allocation the allocator does not "
         "hold - a default one - is not coherent memory of this allocator's.")
{
    FRG_REQUIRE_GPU();
    auto kit = MakeKit();
    auto a = kit->allocator->Allocate(256u, 16u, ~0u, MemoryUsage::HostVisible);
    REQUIRE(a);
    VkPhysicalDeviceMemoryProperties props{};
    vkGetPhysicalDeviceMemoryProperties(kit->gpu.device.PhysicalHandle(), &props);
    bool anyCoherentHostVisible = false;
    for (uint32_t i = 0; i < props.memoryTypeCount; ++i)
        if ((props.memoryTypes[i].propertyFlags & (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))
            == (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))
            anyCoherentHostVisible = true;
    if (anyCoherentHostVisible)    // HostVisible asks for coherent memory first (Lesson 11, Step 5)
        CHECK_MESSAGE(kit->allocator->IsCoherent(*a), "a HostVisible allocation on a GPU with coherent host-visible memory is not coherent");
    CHECK_FALSE_MESSAGE(kit->allocator->IsCoherent(Allocation{}), "a default Allocation, which no allocator holds, is called coherent");
    kit->allocator->Free(*a);
}

FRG_TEST("The allocator flushes and invalidates only what it holds",
         "Flush and Invalidate are the allocator's, because it knows each allocation's block, its offset in the block and "
         "its memory type. An allocation from somewhere else, or a range past its end, must be refused, not flushed.",
         "An allocation this allocator does not hold (a default one, or one whose memory is not its block's) is "
         "InvalidArgument. Then the range against the allocation's own size, as Buffer::Write checks its bounds.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeKit();
        auto a = kit->allocator->Allocate(300u, 16u, ~0u, MemoryUsage::HostVisible);
        REQUIRE(a);
        CHECK(kit->allocator->Flush(*a));
        CHECK(kit->allocator->Invalidate(*a, 10u, 20u));
        CHECK(kit->allocator->Flush(*a, 0u, 300u));
        CHECK_MESSAGE(!kit->allocator->Flush(*a, 0u, 301u), "a flush one byte longer than the allocation was accepted");
        CHECK_MESSAGE(!kit->allocator->Invalidate(*a, 301u), "an invalidate starting past the allocation was accepted");
        const auto empty = kit->allocator->Flush(Allocation{});
        CHECK_MESSAGE(!empty, "a default Allocation, which no allocator holds, was flushed");
        if (!empty) CHECK(empty.GetError().Code() == ErrorCode::InvalidArgument);
        CHECK_MESSAGE(!kit->allocator->Invalidate(Allocation{}), "a default Allocation was invalidated");
        // One from another allocator: its block index is valid here too (both are 0), but its memory is not this block's.
        auto other = AllocatorBuilder().Build(kit->gpu.device);
        REQUIRE(other);
        auto b = other->Allocate(300u, 16u, ~0u, MemoryUsage::HostVisible);
        REQUIRE(b);
        REQUIRE(b->blockIndex == a->blockIndex);
        const auto foreign = kit->allocator->Flush(*b);
        CHECK_MESSAGE(!foreign, "an allocation from another allocator was flushed against this one's block");
        if (!foreign) CHECK(foreign.GetError().Code() == ErrorCode::InvalidArgument);
        const auto foreignInvalidate = kit->allocator->Invalidate(*b);
        CHECK_MESSAGE(!foreignInvalidate, "an allocation from another allocator was invalidated against this one's block");
        if (!foreignInvalidate) CHECK(foreignInvalidate.GetError().Code() == ErrorCode::InvalidArgument);
        CHECK_FALSE_MESSAGE(kit->allocator->IsCoherent(*b), "another allocator's allocation was called coherent memory of this one's");
        other->Free(*b);
        kit->allocator->Free(*a);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Flush and Invalidate accept a buffer's own range, and refuse any other",
         "A flush or an invalidate is the CPU's half of sharing memory with the GPU. One that runs past the buffer would "
         "flush or discard another buffer's bytes.",
         "Check the range against the buffer's size first: an offset past it, or a size past what is left after the "
         "offset, is InvalidArgument. On coherent memory, or with nothing to do, return success without a Vulkan call.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeKit();
        auto b = BufferBuilder().SetSize(1000u).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT).SetMemory(MemoryUsage::HostVisible)
                     .Build(kit->gpu.device, *kit->allocator);
        REQUIRE(b);
        CHECK(b->Flush());
        CHECK(b->Invalidate());
        CHECK(b->Flush(3u, 5u));
        CHECK(b->Invalidate(997u, 3u));
        CHECK(b->Flush(1000u, 0u));
        CHECK_MESSAGE(!b->Flush(998u, 3u), "a flush that runs one byte past the buffer was accepted");
        CHECK_MESSAGE(!b->Invalidate(1001u), "an invalidate that starts past the buffer was accepted");
        Buffer moved = std::move(b).Value();
        CHECK(moved.Flush());
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A buffer that owns no memory cannot be flushed",
         "After a move the source owns nothing: flushing it must say so, not reach into the other buffer's memory.",
         "Buffer::Flush and Invalidate return InvalidArgument when the buffer has no allocator.")
{
    FRG_REQUIRE_GPU();
    auto kit = MakeKit();
    auto b = BufferBuilder().SetSize(64u).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT).SetMemory(MemoryUsage::HostVisible)
                 .Build(kit->gpu.device, *kit->allocator);
    REQUIRE(b);
    Buffer source = std::move(b).Value();
    Buffer target = std::move(source);
    const auto flushed = source.Flush();      // NOLINT: a moved-from buffer is asked on purpose
    CHECK_MESSAGE(!flushed, "a moved-from buffer flushed");
    if (!flushed) CHECK(flushed.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK_MESSAGE(!source.Invalidate(), "a moved-from buffer invalidated");
    CHECK(target.Flush());
}

FRG_TEST("The ranges MakeMappedRange builds pass the validation layer",
         "The atom rules are Vulkan's, and the validation layer knows them. Every range made here is flushed and "
         "invalidated for real, on a whole mapped block; a range left unaligned on purpose shows the layer is checking.",
         "A validation error naming VUID-VkMappedMemoryRange-offset-00687 means an offset not rounded down to an atom; "
         "-size-01390, a size not rounded up to one, or a range that does not end at the memory's end.")
{
    FRG_REQUIRE_GPU();
    if (!FRG::Test::ValidationLayerAvailable()) return;      // without the layer there is nothing to check against
    auto kit = MakeKit(1u << 20);
    auto a = kit->allocator->Allocate(4096u, 16u, ~0u, MemoryUsage::HostVisible);
    REQUIRE(a);
    REQUIRE(a->mapped != nullptr);
    const VkDeviceSize blockSize = kit->allocator->Stats().totalBytes;
    REQUIRE(blockSize == (1u << 20));
    const VkDeviceSize atom = kit->gpu.device.Properties().limits.nonCoherentAtomSize;
    const VkDevice device = kit->gpu.device.Handle();
    const struct { VkDeviceSize offset, size; } cases[] = {
        {100u, 50u}, {3u, 5u}, {0u, 1u}, {blockSize - 7u, 7u}, {blockSize - atom - 1u, atom}, {12345u, VK_WHOLE_SIZE}};
    {
        const FRG::Test::ValidationWatch watch;
        for (const auto& c : cases) {
            const VkMappedMemoryRange range = MakeMappedRange(a->memory, blockSize, c.offset, c.size, atom);
            CHECK(vkFlushMappedMemoryRanges(device, 1u, &range) == VK_SUCCESS);
            CHECK(vkInvalidateMappedMemoryRanges(device, 1u, &range) == VK_SUCCESS);
        }
        FRG_CHECK_NO_VALIDATION_ERRORS(watch);
    }
    if (atom > 1u) {                                          // the control: an offset left unaligned is reported
        auto quiet = std::make_shared<MemorySink>();
        Log::AddSink(quiet);
        const FRG::Test::ValidationWatch watch;
        VkMappedMemoryRange bad{};
        bad.sType = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
        bad.memory = a->memory;
        bad.offset = 3u;
        bad.size = atom;
        (void)vkFlushMappedMemoryRanges(device, 1u, &bad);
        Log::ClearSinks();
        CHECK_MESSAGE(watch.New() >= 1u, "an offset of 3 with atoms of " << atom << " was not reported: is the layer checking?");
        CHECK(LastValidationErrorOnThisThread().find("00687") != std::string::npos);
    }
    kit->allocator->Free(*a);
}

FRG_TEST("What the CPU writes and flushes, the GPU reads",
         "The whole point of Flush: after it, the GPU sees the bytes. On coherent memory it does nothing, and the bytes "
         "arrive anyway; on non-coherent memory, it is what makes them arrive.",
         "Write through MappedData, Flush, then copy on the GPU into a second buffer and Invalidate that before reading "
         "it. On coherent memory Flush does nothing, so wrong data there means the pointer or the offsets are wrong; on "
         "non-coherent memory, check the ranges Flush and Invalidate hand to Vulkan as well.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeKit();
        CommandPoolDesc poolDesc;
        poolDesc.queueFamily = kit->gpu.device.GraphicsQueue().FamilyIndex();
        auto pool = CommandPool::Create(kit->gpu.device, poolDesc);
        REQUIRE(pool);
        auto source = BufferBuilder().SetSize(256u).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT).SetMemory(MemoryUsage::HostVisible)
                          .Build(kit->gpu.device, *kit->allocator);
        auto target = BufferBuilder().SetSize(256u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostCached)
                          .Build(kit->gpu.device, *kit->allocator);
        REQUIRE((source && target));
        std::vector<uint32_t> values(64);
        for (uint32_t i = 0; i < 64u; ++i) values[i] = 0x16000000u | (i * 977u);
        std::memcpy(source->MappedData(), values.data(), 256u);
        REQUIRE(source->Flush());
        auto ran = ImmediateSubmit(kit->gpu.device, *pool, [&](VkCommandBuffer cb) {
            const VkBufferCopy region{0u, 0u, 256u};
            vkCmdCopyBuffer(cb, source->Handle(), target->Handle(), 1u, &region);
            // The copy's writes made visible to the CPU's reads: a fence alone does not do that (barriers are Lesson 26's).
            VkMemoryBarrier2 toHost{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
            toHost.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
            toHost.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
            toHost.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
            toHost.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
            VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
            dependency.memoryBarrierCount = 1u;
            dependency.pMemoryBarriers = &toHost;
            vkCmdPipelineBarrier2(cb, &dependency);
        });
        REQUIRE(ran);
        REQUIRE(target->Invalidate());
        std::vector<uint32_t> seen(64);
        std::memcpy(seen.data(), target->MappedData(), 256u);
        CHECK_MESSAGE(seen == values, "the GPU's copy does not hold what the CPU wrote and flushed");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
