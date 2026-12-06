/**
 * @file    Test15Buffer.cpp
 * @brief   Lesson 15. Deciding how to get data into a buffer - then doing it, on the GPU.
 * @details The route in first, pure logic. Then the GPU tests: fences, command pools and ImmediateSubmit - the first work
 *          your engine submits - and real buffers, checked by what the GPU itself copies back. Without a Vulkan
 *          device those are recorded as skipped (GpuSupport.hpp).
 */
#include "TestSupport.hpp"
#include "GpuDevice.hpp"
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Commands/Recording.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Sync/Sync.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Sync;

TEST_SUITE("L15")
{

FRG_TEST("Host-visible memory is written directly",
         "If the CPU can already see the memory, a staging copy is pure waste: "
         "an extra allocation, an extra copy and a queue submission.",
         "This is the simple path. Return Direct when the memory is host "
         "visible and the write fits.")
{
    CHECK(ChooseUploadPath({.hostVisible = true, .bufferSize = 1024u, .byteCount = 256u, .offset = 0u, .canTransfer = true}) == UploadPath::Direct);
}

FRG_TEST("Device-local memory goes through staging",
         "Device-local memory is the fastest for the GPU and invisible to the "
         "CPU. The only way in is a copy issued on the queue.",
         "Return Staging when the memory is not host visible.")
{
    CHECK(ChooseUploadPath({.hostVisible = false, .bufferSize = 1024u, .byteCount = 256u, .offset = 0u, .canTransfer = true}) == UploadPath::Staging);
}

FRG_TEST("A write larger than the buffer is refused",
         "Overrunning a mapped pointer corrupts whatever the allocator put "
         "after it, and the symptom appears in an unrelated resource later.",
         "Check the size before choosing a path. The span the caller passes "
         "carries its own length, so this is a comparison rather than trust.")
{
    CHECK(ChooseUploadPath({.hostVisible = true, .bufferSize = 256u, .byteCount = 512u, .offset = 0u, .canTransfer = true}) == UploadPath::Rejected);
}

FRG_TEST("A write that overflows because of its offset is refused",
         "The size alone fitting is not enough. A 200-byte write at offset 100 "
         "into a 256-byte buffer overruns by 44, and checking only the size "
         "misses it entirely.",
         "The condition involves offset and byteCount together, without adding them: offset + byteCount can wrap past the "
         "largest 64-bit number and look small. Compare the offset with the size, then the count with what is left.")
{
    CHECK(ChooseUploadPath({.hostVisible = true, .bufferSize = 256u, .byteCount = 200u, .offset = 100u, .canTransfer = true}) == UploadPath::Rejected);
    CHECK(ChooseUploadPath({.hostVisible = true, .bufferSize = 256u, .byteCount = 156u, .offset = 100u, .canTransfer = true}) == UploadPath::Direct);
    CHECK_MESSAGE(ChooseUploadPath({.hostVisible = true, .bufferSize = 256u, .byteCount = UINT64_MAX - 8u, .offset = 16u,
                                    .canTransfer = true}) == UploadPath::Rejected,
                  "a write of nearly 2^64 bytes was let through: offset + byteCount wrapped round to 7");
}

FRG_TEST("A write that exactly fills the buffer is allowed",
         "Off-by-one in the other direction. Refusing an exact fit would make "
         "every buffer one byte larger than it needs to be.",
         "The comparison is on the boundary. Decide whether it should be "
         "strict and be able to justify it.")
{
    CHECK(ChooseUploadPath({.hostVisible = true, .bufferSize = 256u, .byteCount = 256u, .offset = 0u, .canTransfer = true}) == UploadPath::Direct);
    CHECK(ChooseUploadPath({.hostVisible = false, .bufferSize = 256u, .byteCount = 256u, .offset = 0u, .canTransfer = true}) == UploadPath::Staging);
}

FRG_TEST("Device-local memory without transfer usage cannot be filled",
         "Staging copies into a buffer with vkCmdCopyBuffer, which requires "
         "the destination to have been created with TRANSFER_DST usage. "
         "Without it there is no route in at all, and the error belongs at the "
         "point of the attempt rather than inside a command buffer.",
         "This is the case people forget, because the buffer creates fine and "
         "only fails later. Check canTransfer on the staging path.")
{
    CHECK(ChooseUploadPath({.hostVisible = false, .bufferSize = 1024u, .byteCount = 256u, .offset = 0u, .canTransfer = false}) == UploadPath::Rejected);
    CHECK(ChooseUploadPath({.hostVisible = true, .bufferSize = 1024u, .byteCount = 256u, .offset = 0u, .canTransfer = false}) == UploadPath::Direct);
}

FRG_TEST("A zero-length write is allowed and needs no work",
         "Uploading an empty span is legal and should not be an error. It is "
         "also not worth a staging buffer and a queue submission.",
         "Decide what an empty write means before writing the condition. "
         "Direct is the reasonable answer: nothing to copy.")
{
    CHECK(ChooseUploadPath({.hostVisible = false, .bufferSize = 1024u, .byteCount = 0u, .offset = 0u, .canTransfer = true}) == UploadPath::Direct);
    CHECK_MESSAGE(ChooseUploadPath({.hostVisible = true, .bufferSize = 256u, .byteCount = 0u, .offset = 300u, .canTransfer = true})
                      == UploadPath::Rejected,
                  "nothing to write, but at an offset past the end, was allowed: the bounds come before the empty case");
}

FRG_TEST("An offset at the very end with nothing to write is allowed",
         "The degenerate case. Writing zero bytes at the end of a buffer is "
         "not an overrun, though a naive comparison says it is.",
         "If this fails while the others pass, your bounds check is strict "
         "where it should not be.")
{
    CHECK(ChooseUploadPath({.hostVisible = true, .bufferSize = 256u, .byteCount = 0u, .offset = 256u, .canTransfer = true}) == UploadPath::Direct);
}

FRG_TEST("A buffer builder fills every field of the description",
         "Size, usage — accumulated, so a vertex buffer can also be a transfer destination — memory, name, "
         "flags, queue families and your structures. Zero bytes, or a family named twice, is a bug.",
         "One field per setter; OR usage and flags; FRG_ASSERT on 0 bytes or a repeated family.")
{
    VkBufferOpaqueCaptureAddressCreateInfo capture{};  capture.sType = VK_STRUCTURE_TYPE_BUFFER_OPAQUE_CAPTURE_ADDRESS_CREATE_INFO;
    const auto b = BufferBuilder().SetSize(65536u).AddUsage(VK_BUFFER_USAGE_VERTEX_BUFFER_BIT).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
        .SetMemory(MemoryUsage::HostVisible).SetDebugName("vertices").AddFlags(VK_BUFFER_CREATE_DEVICE_ADDRESS_CAPTURE_REPLAY_BIT)
        .AddFlags(VK_BUFFER_CREATE_PROTECTED_BIT)
        .AddQueueFamily(0u).AddQueueFamily(2u).AddExtensionStruct(&capture);
    const BufferDesc& d = b.Desc();
    CHECK(d.size == 65536u);
    CHECK(d.usage == (VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT));
    CHECK(d.memory == MemoryUsage::HostVisible);
    CHECK(d.debugName == "vertices");
    CHECK_MESSAGE(d.flags == (VK_BUFFER_CREATE_DEVICE_ADDRESS_CAPTURE_REPLAY_BIT | VK_BUFFER_CREATE_PROTECTED_BIT),
                  "flags are " << d.flags << ": the second AddFlags replaced the first instead of ORing into it");
    CHECK(d.queueFamilies == std::vector<uint32_t>{0u, 2u});
    CHECK(d.extensionStructs.size() == 1u);
    FRG::Test::ExpectAssertions expect;
    const auto bad = BufferBuilder().SetSize(0u).AddQueueFamily(1u).AddQueueFamily(1u);
    CHECK(expect.Count() == 2);
    CHECK(bad.Desc().queueFamilies.size() == 1u);
}

FRG_TEST("The create-info is what the description says",
         "Size, usage and flags land as given; your structures are chained into pNext in order.",
         "Fill VkBufferCreateInfo field by field; pNext = LinkExtensionStructs(desc.extensionStructs).")
{
    VkBufferOpaqueCaptureAddressCreateInfo capture{};  capture.sType = VK_STRUCTURE_TYPE_BUFFER_OPAQUE_CAPTURE_ADDRESS_CREATE_INFO;
    BufferDesc d; d.size = 256u; d.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT; d.flags = VK_BUFFER_CREATE_PROTECTED_BIT; d.extensionStructs = {&capture};
    const VkBufferCreateInfo info = MakeBufferCreateInfo(d);
    CHECK(info.sType == VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO);
    CHECK(info.size == 256u);
    CHECK(info.usage == VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    CHECK(info.flags == VK_BUFFER_CREATE_PROTECTED_BIT);
    CHECK(info.pNext == &capture);
}

FRG_TEST("Two queue families share a buffer concurrently; one or none, exclusively",
         "EXCLUSIVE is faster and needs ownership transfers between families; CONCURRENT needs none but every "
         "family must be listed. One family is not sharing at all.",
         "CONCURRENT with the list when it has two or more; otherwise EXCLUSIVE, count 0, no pointer.")
{
    BufferDesc d; d.size = 64u; d.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    CHECK(MakeBufferCreateInfo(d).sharingMode == VK_SHARING_MODE_EXCLUSIVE);
    d.queueFamilies = {3u};
    const VkBufferCreateInfo one = MakeBufferCreateInfo(d);
    CHECK(one.sharingMode == VK_SHARING_MODE_EXCLUSIVE);
    CHECK(one.queueFamilyIndexCount == 0u);
    CHECK(one.pQueueFamilyIndices == nullptr);
    d.queueFamilies = {0u, 3u};
    const VkBufferCreateInfo two = MakeBufferCreateInfo(d);
    CHECK(two.sharingMode == VK_SHARING_MODE_CONCURRENT);
    CHECK(two.queueFamilyIndexCount == 2u);
    CHECK(two.pQueueFamilyIndices == d.queueFamilies.data());
}

// ------------------------------------------------------------------ fences, commands and buffers, on the GPU

namespace {
// What every GPU test here needs beside the device: an allocator, and a command pool on the graphics queue's family. On
// the heap, and the device in place BEFORE the allocator and pool are made: both keep a pointer to the Device object, so
// moving it afterwards leaves them pointing at an empty shell (measured: vkAllocateCommandBuffers: Invalid device).
struct Kit final
{
    FRG::Test::Gpu                 gpu;
    std::optional<MemoryAllocator> allocator;
    std::optional<CommandPool>     pool;
};
std::unique_ptr<Kit> MakeKit(const std::function<void(DeviceBuilder&)>& tweak = {}, bool deviceAddresses = false)
{
    auto kit = std::make_unique<Kit>(Kit{FRG::Test::MakeGpu(tweak), std::nullopt, std::nullopt});
    auto allocator = AllocatorBuilder().SetDeviceAddresses(deviceAddresses).Build(kit->gpu.device);
    REQUIRE_MESSAGE(allocator, "no allocator: " << (allocator ? "" : allocator.GetError().Detail()));
    kit->allocator.emplace(std::move(allocator).Value());
    CommandPoolDesc desc;
    desc.queueFamily = kit->gpu.device.GraphicsQueue().FamilyIndex();
    auto pool = CommandPool::Create(kit->gpu.device, desc);
    REQUIRE_MESSAGE(pool, "no command pool: " << (pool ? "" : pool.GetError().Detail()));
    kit->pool.emplace(std::move(pool).Value());
    return kit;
}
Buffer MakeBuffer(Kit& kit, VkDeviceSize size, VkBufferUsageFlags usage, MemoryUsage memory)
{
    auto b = BufferBuilder().SetSize(size).AddUsage(usage).SetMemory(memory).Build(kit.gpu.device, *kit.allocator);
    REQUIRE_MESSAGE(b, "no buffer: " << (b ? "" : b.GetError().Detail()));
    return std::move(b).Value();
}
// One memory barrier: the accesses before it, in srcStage, made visible to those after it, in dstStage.
void Barrier(VkCommandBuffer cb, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage,
             VkAccessFlags2 dstAccess)
{
    VkMemoryBarrier2 barrier{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    barrier.srcStageMask = srcStage;
    barrier.srcAccessMask = srcAccess;
    barrier.dstStageMask = dstStage;
    barrier.dstAccessMask = dstAccess;
    VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.memoryBarrierCount = 1u;
    dependency.pMemoryBarriers = &barrier;
    vkCmdPipelineBarrier2(cb, &dependency);
}
// What the GPU finds in a buffer: copied by the GPU into a host-visible buffer, then read. The first barrier orders the
// copy after any copy an earlier submission made into the source (StageUpload's); the second makes the copy's writes
// visible to the CPU's reads, which a fence alone does not (barriers are Lesson 26's).
std::vector<uint32_t> ReadBack(Kit& kit, const Buffer& source, uint32_t words)
{
    Buffer target = MakeBuffer(kit, words * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
    auto ran = ImmediateSubmit(kit.gpu.device, *kit.pool, [&](VkCommandBuffer cb) {
        Barrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        const VkBufferCopy region{0u, 0u, words * 4u};
        vkCmdCopyBuffer(cb, source.Handle(), target.Handle(), 1u, &region);
        Barrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
    });
    REQUIRE_MESSAGE(ran, "the copy back did not run: " << (ran ? "" : ran.GetError().Detail()));
    std::vector<uint32_t> out(words);
    std::memcpy(out.data(), target.MappedData(), words * 4u);
    return out;
}
} // namespace

FRG_TEST("A fence starts as asked, is waited on, and is reset",
         "A fence is how the CPU learns that the GPU has finished: every frame from Lesson 37 waits on one before reusing "
         "its resources.",
         "A fence that starts signalled when not asked (or not when asked) means desc.signalled never reached "
         "VkFenceCreateInfo::flags as VK_FENCE_CREATE_SIGNALED_BIT. IsSignalled is vkGetFenceStatus == VK_SUCCESS; Reset is "
         "vkResetFences.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto gpu = FRG::Test::MakeGpu();
        auto unsignalled = Fence::Create(gpu.device);
        auto signalled = FenceBuilder().SetSignalled(true).Build(gpu.device);
        REQUIRE((unsignalled && signalled));
        CHECK_MESSAGE(!unsignalled->IsSignalled(), "a fence created without SetSignalled starts signalled");
        CHECK_MESSAGE(signalled->IsSignalled(), "a fence created with SetSignalled(true) starts unsignalled");
        // Bounded: a fence that never signals must fail this test, not hang it.
        CHECK_MESSAGE(signalled->Wait(1'000'000'000ull), "waiting a second on a fence created signalled did not return success - was it created signalled?");
        CHECK(signalled->Reset());
        CHECK_MESSAGE(!signalled->IsSignalled(), "the fence is still signalled after Reset");
        Fence moved = std::move(signalled).Value();
        CHECK(moved.Handle() != VK_NULL_HANDLE);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A wait that runs out is a timeout, not an error",
         "Asking \"is it done yet?\" with a short timeout is normal - a frame loop does it constantly. Logging each \"not "
         "yet\" as an error buries the one real error: a lost device.",
         "An Error-level log line here means VK_TIMEOUT was treated like a failure. Map vkWaitForFences' three answers apart: "
         "VK_SUCCESS is success; VK_TIMEOUT returns ErrorCode::Timeout, logged by no one; anything else is a real error.")
{
    FRG_REQUIRE_GPU();
    auto gpu = FRG::Test::MakeGpu();
    auto fence = Fence::Create(gpu.device);
    REQUIRE(fence);
    auto sink = std::make_shared<MemorySink>();
    Log::AddSink(sink);
    const auto waited = fence->Wait(0u);
    Log::ClearSinks();
    REQUIRE_FALSE_MESSAGE(waited, "waiting on a fence nothing will signal succeeded");
    CHECK_MESSAGE(waited.GetError().Code() == ErrorCode::Timeout, "it failed, but not as Timeout: " << waited.GetError().Detail());
    const auto records = sink->Records();
    CHECK_MESSAGE(std::none_of(records.begin(), records.end(), [](const LogRecord& r) { return r.level >= LogLevel::Error; }),
                  "a timeout was logged as an error");
}

FRG_TEST("A queue submits work and signals the fence it was given",
         "Everything ImmediateSubmit hides, done by hand: a command buffer, a submission, a fence. Frame loops do exactly "
         "this, without the waiting.",
         "A fence that never signals means Queue::Submit dropped it: pass it to vkQueueSubmit2 as the fence argument. A "
         "failure here, but not in ImmediateSubmit, points at the queue's own wrapper. If the run then stops in a later "
         "test and never finishes, it is the same mistake: ImmediateSubmit waits for ever on a fence Submit dropped.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeKit();
        Buffer buffer = MakeBuffer(*kit, 16u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
        auto cb = kit->pool->AllocatePrimary();
        auto fence = Fence::Create(kit->gpu.device);
        REQUIRE((cb && fence));
        VkCommandBufferBeginInfo begin{};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        REQUIRE(vkBeginCommandBuffer(*cb, &begin) == VK_SUCCESS);
        vkCmdFillBuffer(*cb, buffer.Handle(), 0u, VK_WHOLE_SIZE, 0x5EED5EEDu);
        REQUIRE(vkEndCommandBuffer(*cb) == VK_SUCCESS);
        VkCommandBufferSubmitInfo cbInfo{};
        cbInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
        cbInfo.commandBuffer = *cb;
        VkSubmitInfo2 submit{};
        submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
        submit.commandBufferInfoCount = 1u;
        submit.pCommandBufferInfos = &cbInfo;
        const auto sent = kit->gpu.device.GraphicsQueue().Submit(submit, fence->Handle());
        REQUIRE_MESSAGE(sent, "Queue::Submit failed: " << (sent ? "" : sent.GetError().Detail()));
        REQUIRE_MESSAGE(fence->Wait(5'000'000'000ull), "the fence given to Submit did not signal within 5 seconds");
        const std::vector<uint32_t> seen = ReadBack(*kit, buffer, 16u);
        CHECK_MESSAGE(std::all_of(seen.begin(), seen.end(), [](uint32_t v) { return v == 0x5EED5EEDu; }), "the submitted fill did not happen");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A command pool hands out primary and secondary command buffers",
         "Every command this course records lives in a command buffer, and every command buffer comes from a pool.",
         "Null handles, or the wrong number, mean vkAllocateCommandBuffers was never called or not checked. A validation "
         "error at vkCmdExecuteCommands means a \"secondary\" is really primary: the level goes in VkCommandBufferAllocateInfo, "
         "one per call, with the pool and the count.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeKit();
        auto one = kit->pool->AllocatePrimary();
        auto three = kit->pool->AllocatePrimary(3u);
        auto two = kit->pool->AllocateSecondary(2u);
        REQUIRE((one && three && two));
        CHECK(*one != VK_NULL_HANDLE);
        REQUIRE_MESSAGE(three->size() == 3u, three->size() << " command buffers, not 3");
        REQUIRE_MESSAGE(two->size() == 2u, two->size() << " secondary command buffers, not 2");
        std::vector<VkCommandBuffer> all = *three;
        all.insert(all.end(), two->begin(), two->end());
        all.push_back(*one);
        std::sort(all.begin(), all.end());
        CHECK_MESSAGE(std::adjacent_find(all.begin(), all.end()) == all.end(), "the same command buffer was handed out twice");
        CHECK_MESSAGE(std::find(all.begin(), all.end(), VkCommandBuffer(VK_NULL_HANDLE)) == all.end(), "a null command buffer was handed out");
        // Use a secondary as only a secondary can be used: recorded on its own, executed from a primary.
        Buffer buffer = MakeBuffer(*kit, 16u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
        const VkCommandBuffer secondary = two->front();
        VkCommandBufferInheritanceInfo inheritance{};
        inheritance.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO;
        VkCommandBufferBeginInfo begin{};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        begin.pInheritanceInfo = &inheritance;
        REQUIRE(vkBeginCommandBuffer(secondary, &begin) == VK_SUCCESS);
        vkCmdFillBuffer(secondary, buffer.Handle(), 0u, VK_WHOLE_SIZE, 0x2ECDu);
        REQUIRE(vkEndCommandBuffer(secondary) == VK_SUCCESS);
        auto ran = ImmediateSubmit(kit->gpu.device, *kit->pool, [&](VkCommandBuffer cb) { vkCmdExecuteCommands(cb, 1u, &secondary); });
        REQUIRE(ran);
        const std::vector<uint32_t> seen = ReadBack(*kit, buffer, 16u);
        CHECK_MESSAGE(std::all_of(seen.begin(), seen.end(), [](uint32_t v) { return v == 0x2ECDu; }), "the secondary command buffer's fill did not happen");
        CHECK(kit->pool->Reset());
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("ImmediateSubmit runs the commands, and returns only once they have run",
         "The first time this course's code makes the GPU do anything. Loading a texture, filling a buffer, changing a "
         "layout once at start-up: all of it goes through here, and all of it assumes the work is finished on return.",
         "Stale data read back means it returned before the GPU finished: wait on a fence the submit signalled. A "
         "validation error at submit means the command buffer was not ended. If the tests stop here and never finish, "
         "the wait is on a fence nothing signals - see the queue test's result above.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeKit();
        Buffer buffer = MakeBuffer(*kit, 64u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
        std::memset(buffer.MappedData(), 0, 64u * 4u);
        for (int round = 0; round < 3; ++round) {
            const uint32_t pattern = 0xC0FFEE00u + uint32_t(round);
            auto ran = ImmediateSubmit(kit->gpu.device, *kit->pool, [&](VkCommandBuffer cb) { vkCmdFillBuffer(cb, buffer.Handle(), 0u, VK_WHOLE_SIZE, pattern); });
            REQUIRE_MESSAGE(ran, "ImmediateSubmit failed: " << (ran ? "" : ran.GetError().Detail()));
            const std::vector<uint32_t> seen = ReadBack(*kit, buffer, 64u);
            CHECK_MESSAGE(std::all_of(seen.begin(), seen.end(), [&](uint32_t v) { return v == pattern; }),
                          "round " << round << ": the GPU's fill was not all there when ImmediateSubmit returned");
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A buffer is made with its memory bound, and Write stays inside it",
         "A buffer without memory is only a promise; one that accepts a write past its end corrupts whatever lies next "
         "in the block - another buffer, silently.",
         "Size() differing from the size asked for means the requirement's size was stored, not the buffer's own. A write "
         "past the end that succeeds means Write trusted its arguments: compare the offset with Size(), then data.size() "
         "with what is left - never offset + data.size(), which can wrap round. A crash here is that wrap: a huge offset "
         "let through. A write of 0 bytes refused means Write asks for the mapping before the empty case: nothing to "
         "write needs no mapping, whatever the memory.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeKit();
        Buffer buffer = MakeBuffer(*kit, 1000u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
        CHECK(buffer.Handle() != VK_NULL_HANDLE);
        CHECK_MESSAGE(buffer.Size() == 1000u, "Size() is " << buffer.Size() << " for a 1000-byte buffer");
        REQUIRE_MESSAGE(buffer.IsHostVisible(), "a buffer asked for as HostVisible is not host visible");
        REQUIRE(buffer.MappedData() != nullptr);
        const std::vector<std::byte> bytes(8, std::byte{0x7F});
        CHECK(buffer.Write(bytes, 992u));
        CHECK(std::memcmp(static_cast<const char*>(buffer.MappedData()) + 992, bytes.data(), 8) == 0);
        CHECK_MESSAGE(!buffer.Write(bytes, 993u), "a write ending one byte past the buffer succeeded");
        CHECK_MESSAGE(!buffer.Write(bytes, UINT64_MAX - 4u), "a write at an offset near 2^64 succeeded: offset + size wrapped round");
        CHECK_MESSAGE(kit->allocator->Stats().liveAllocations == 1u, "the buffer's memory is not one live allocation");
        // Device-local memory: Write must refuse unless this GPU made it host-visible anyway (lavapipe does).
        Buffer local = MakeBuffer(*kit, 64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::DeviceLocal);
        const auto direct = local.Write(bytes);
        CHECK_MESSAGE(bool(direct) == local.IsHostVisible(), (local.IsHostVisible() ? "a write to host-visible memory failed"
                                                                                    : "a write to memory the CPU cannot see succeeded"));
        // A buffer with no mapping at all: lavapipe maps every buffer, so here it is one moved from. Writing nothing to
        // it is still fine, as ChooseUploadPath's Direct for 0 bytes promises whatever the memory.
        Buffer taken = std::move(local);
        CHECK_MESSAGE(local.Write({}), "writing 0 bytes to a buffer with no mapping was refused: nothing to write needs none");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("The GPU sees what Write wrote",
         "The CPU writes through a pointer; the GPU reads from memory. They agree only if the mapping is right - offset "
         "included - and what the CPU wrote is visible without a flush.",
         "Zeros or shifted data mean the mapped pointer does not point at the buffer's own range: it is the block's mapping "
         "plus the allocation's offset.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeKit();
        Buffer padding = MakeBuffer(*kit, 40u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);   // so the next is not at 0
        Buffer buffer = MakeBuffer(*kit, 32u * 4u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
        std::vector<uint32_t> values(32);
        for (uint32_t i = 0; i < 32u; ++i) values[i] = i * 2654435761u;
        REQUIRE(buffer.Write(std::as_bytes(std::span(values))));
        CHECK_MESSAGE(ReadBack(*kit, buffer, 32u) == values, "the GPU copied something other than what Write wrote");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("StageUpload reaches a device-local buffer",
         "Device-local memory is the fastest for the GPU and, on most GPUs, invisible to the CPU: the only way in is a "
         "copy from a buffer the CPU can see. Textures and meshes all arrive this way.",
         "Missing data means the copy was recorded wrongly (source, destination, size): return the staging buffer, so the "
         "caller keeps it alive until the command buffer has executed. An upload larger than the destination that is "
         "staged, not refused, fails the check that it was refused. A staging buffer destroyed inside the callback, before "
         "the command buffer is ended, is reported at vkEndCommandBuffer (VUID-vkEndCommandBuffer-commandBuffer-00059), "
         "and the layer stops that call, so ImmediateSubmit fails. An upload staged into a buffer made without "
         "TRANSFER_DST means StageUpload never asked destination.Usage(): no copy may write such a buffer, and the "
         "validation layer says so too.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeKit();
        Buffer destination = MakeBuffer(*kit, 256u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::DeviceLocal);
        std::vector<uint32_t> values(256);
        for (uint32_t i = 0; i < 256u; ++i) values[i] = 0xA5000000u | i;
        std::optional<Buffer> staging;
        auto ran = ImmediateSubmit(kit->gpu.device, *kit->pool, [&](VkCommandBuffer cb) {
            auto s = StageUpload(kit->gpu.device, *kit->allocator, cb, destination, std::as_bytes(std::span(values)));
            REQUIRE_MESSAGE(s, "StageUpload failed: " << (s ? "" : s.GetError().Detail()));
            staging.emplace(std::move(s).Value());
        });
        REQUIRE(ran);
        CHECK_MESSAGE(ReadBack(*kit, destination, 256u) == values, "the device-local buffer does not hold what was staged");
        std::vector<std::byte> tooMuch(2000u);
        auto refused = ImmediateSubmit(kit->gpu.device, *kit->pool, [&](VkCommandBuffer cb) {
            CHECK_MESSAGE(!StageUpload(kit->gpu.device, *kit->allocator, cb, destination, tooMuch), "an upload larger than the destination was staged");
        });
        CHECK(refused);
        CHECK(destination.Usage() == (VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT));
        Buffer noWayIn = MakeBuffer(*kit, 64u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::DeviceLocal);
        std::optional<Buffer> wronglyStaged;                  // kept alive if it was made, so the run fails here, not later
        auto refusedUsage = ImmediateSubmit(kit->gpu.device, *kit->pool, [&](VkCommandBuffer cb) {
            auto s = StageUpload(kit->gpu.device, *kit->allocator, cb, noWayIn, std::as_bytes(std::span(values).first(16u)));
            CHECK_MESSAGE(!s, "an upload into a buffer made without TRANSFER_DST was staged: no copy may write that buffer");
            if (s) wronglyStaged.emplace(std::move(s).Value());
        });
        CHECK(refusedUsage);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A buffer made for device addresses has one; any other says why not",
         "From Lesson 75 on, shaders can reach buffers by their addresses. Asking for an address the buffer was not made for is "
         "invalid, and what a driver answers then is undefined: lavapipe answers a number when the call reaches it; under "
         "the tests' messenger the layer stops the call and the answer is 0.",
         "An error on the addressed buffer means the device feature, the allocator's flag or the buffer's "
         "SHADER_DEVICE_ADDRESS usage is missing. A validation error (VUID-VkBufferDeviceAddressInfo-buffer-02601) here "
         "means DeviceAddress asked Vulkan without checking the usage.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeKit([](DeviceBuilder& b) { b.SetBufferDeviceAddress(true); }, true);
        Buffer addressed = MakeBuffer(*kit, 256u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, MemoryUsage::DeviceLocal);
        auto address = addressed.DeviceAddress();
        REQUIRE_MESSAGE(address, "no address: " << (address ? "" : address.GetError().Detail()));
        CHECK(*address != 0u);
        Buffer plain = MakeBuffer(*kit, 256u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::DeviceLocal);
        CHECK_MESSAGE(!plain.DeviceAddress(), "a buffer made without SHADER_DEVICE_ADDRESS returned an address");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A moved or assigned buffer keeps its memory, and returns it exactly once",
         "Buffers are returned by value and kept in vectors: they move constantly. A move that copies the allocation "
         "returns it twice - and the second time, it frees memory some other buffer now uses.",
         "Bytes still in use once everything is gone mean a range was returned twice: the moves must take the handle and "
         "the allocation and leave the source with neither, so its destructor returns nothing. Vulkan never notices a "
         "sub-allocation freed twice - only the allocator's arithmetic does. A buffer that ends empty after being "
         "assigned to itself means operator= has no this != &other check.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeKit();
        {
            Buffer first = MakeBuffer(*kit, 512u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
            Buffer second = std::move(first);
            std::vector<Buffer> kept;
            kept.push_back(std::move(second));
            CHECK_MESSAGE(kit->allocator->Stats().liveAllocations == 1u, kit->allocator->Stats().liveAllocations << " live allocations after two moves, not 1");
        }
        CHECK_MESSAGE(kit->allocator->Stats().liveAllocations == 0u, "the buffer's memory was not returned when it was destroyed");
        CHECK_MESSAGE(kit->allocator->Stats().usedBytes == 0u, "with every buffer gone the allocator reports " << kit->allocator->Stats().usedBytes
                      << " bytes in use: a range was given back twice, and its free list no longer adds up");
        {
            Buffer target = MakeBuffer(*kit, 512u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
            Buffer source = MakeBuffer(*kit, 256u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
            const VkBuffer sourceHandle = source.Handle();
            target = std::move(source);                       // the target's own buffer and memory must go now
            CHECK_MESSAGE(kit->allocator->Stats().liveAllocations == 1u, kit->allocator->Stats().liveAllocations
                          << " live allocations after assigning one buffer over another, not 1: the old one was not freed");
            CHECK(target.Handle() == sourceHandle);
            CHECK(target.Size() == 256u);
            Buffer& alias = target;
            target = std::move(alias);                        // assigned to itself: nothing may change
            CHECK_MESSAGE(target.Handle() == sourceHandle, "assigning a buffer to itself lost its handle");
            CHECK_MESSAGE(target.Size() == 256u, "assigning a buffer to itself changed its size to " << target.Size());
            CHECK_MESSAGE(kit->allocator->Stats().liveAllocations == 1u, "assigning a buffer to itself gave its memory back");
        }
        CHECK_MESSAGE(kit->allocator->Stats().usedBytes == 0u, "after an assignment and both destructors the allocator reports "
                      << kit->allocator->Stats().usedBytes << " bytes in use");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ found by the object-layer guard: every public function tested

FRG_TEST("A named buffer is named in the validation layer's reports",
         "A name is what turns \"VkBuffer 0x20000000002\" in a validation message, or in RenderDoc, into \"vertices\": the "
         "difference between a minute and an afternoon.",
         "No name in the report means Buffer::Create never named the handle: call device.SetObjectName(VK_OBJECT_TYPE_BUFFER, "
         "the handle, desc.debugName), and in SetObjectName look up vkSetDebugUtilsObjectNameEXT with vkGetDeviceProcAddr "
         "and call it. A name wiped, or an extra report, means SetObjectName did not return at once for an empty name or a "
         "null handle.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed: there is no message to read");
    auto kit = MakeKit();
    auto named = BufferBuilder().SetSize(64u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostVisible)
                     .SetDebugName("named-probe").Build(kit->gpu.device, *kit->allocator);
    auto plain = BufferBuilder().SetSize(64u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostVisible)
                     .Build(kit->gpu.device, *kit->allocator);
    REQUIRE((named && plain));
    auto cb = kit->pool->AllocatePrimary();
    REQUIRE(cb);
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    REQUIRE(vkBeginCommandBuffer(*cb, &begin) == VK_SUCCESS);
    // A deliberate mistake, so the layer writes a message about each buffer: a fill's offset must be a multiple of 4. The
    // messages go to a sink of the test's own, not the console: they are expected, and would only alarm.
    auto quiet = std::make_shared<MemorySink>();
    Log::AddSink(quiet);
    // The names are read from the report's objects: layer 1.4.357's text for a misaligned fill names no object, so
    // the name is only in the list (Lesson 15's renders/names2.out, case 4).
    const FRG::Test::ReportedNames names(kit->gpu.instance.Handle());
    REQUIRE(names.Ok());
    const FRG::Test::ValidationWatch watch;
    vkCmdFillBuffer(*cb, named->Handle(), 2u, 4u, 0u);
    const std::vector<std::string> aboutNamed = names.Last();
    vkCmdFillBuffer(*cb, plain->Handle(), 2u, 4u, 0u);
    const std::vector<std::string> aboutPlain = names.Last();
    // SetObjectName called directly, as code naming an object made elsewhere calls it. A null handle and an empty name
    // must do nothing: the first is not an object, and the second would wipe a name the object already has.
    const Device& device = kit->gpu.device;
    device.SetObjectName(VK_OBJECT_TYPE_BUFFER, reinterpret_cast<uint64_t>(plain->Handle()), "renamed-probe");
    device.SetObjectName(VK_OBJECT_TYPE_BUFFER, 0u, "no-handle");
    device.SetObjectName(VK_OBJECT_TYPE_BUFFER, reinterpret_cast<uint64_t>(named->Handle()), "");
    vkCmdFillBuffer(*cb, plain->Handle(), 2u, 4u, 0u);
    const std::vector<std::string> aboutRenamed = names.Last();
    vkCmdFillBuffer(*cb, named->Handle(), 2u, 4u, 0u);
    const std::vector<std::string> aboutNamedAgain = names.Last();
    Log::ClearSinks();
    REQUIRE_MESSAGE(watch.New() == 4u, "expected the layer to report each bad fill once, and nothing else; it reported "
                                           << watch.New() << " (a null handle named is a report of its own)");
    auto has = [](const std::vector<std::string>& v, const std::string& n) { for (const auto& x : v) if (x == n) return true; return false; };
    CHECK_MESSAGE(has(aboutNamed, "named-probe"), "the report's objects do not name the buffer: " << LastValidationErrorOnThisThread());
    CHECK_MESSAGE(!aboutPlain.empty(), "the report about the unnamed buffer lists no objects");
    CHECK_MESSAGE(!has(aboutPlain, "named-probe"), "the unnamed buffer has the other one's name in the report");
    CHECK_MESSAGE(has(aboutRenamed, "renamed-probe"), "SetObjectName did not name the buffer it was given");
    CHECK_MESSAGE(has(aboutNamedAgain, "named-probe"), "an empty name replaced the buffer's name: SetObjectName must ignore it");
    REQUIRE(vkEndCommandBuffer(*cb) == VK_SUCCESS);
}

FRG_TEST("FenceBuilder keeps the name and the structures it is given",
         "A named fence is one RenderDoc and the validation layer can name back to you; a structure of yours, such as "
         "VkExportFenceCreateInfo, is how a fence is shared with another API.",
         "An empty name means SetDebugName did not store it in the description; no structure, that AddExtensionStruct "
         "did not append it (AppendExtensionStruct, Lesson 06).")
{
    CHECK(FenceBuilder().SetDebugName("frame fence").Desc().debugName == "frame fence");
    VkExportFenceCreateInfo exportInfo{};
    exportInfo.sType = VK_STRUCTURE_TYPE_EXPORT_FENCE_CREATE_INFO;
    const auto b = FenceBuilder().AddExtensionStruct(&exportInfo);
    REQUIRE(b.Desc().extensionStructs.size() == 1u);
    CHECK(b.Desc().extensionStructs[0] == &exportInfo);
}

FRG_TEST("A command pool reports its handle",
         "Other code - a profiler, a debugger label - needs the VkCommandPool itself.",
         "A null handle means Handle does not return the pool Create made.")
{
    FRG_REQUIRE_GPU();
    auto kit = MakeKit();
    CHECK(kit->pool->Handle() != VK_NULL_HANDLE);
}

FRG_TEST("HostBuffer holds the data it was given, in a buffer of exactly its size",
         "Most small buffers an app makes are a few vertices or a uniform block written once from the CPU: one call "
         "instead of a builder, a size and a Write.",
         "BufferBuilder with the data's size, the usage, MemoryUsage::HostVisible and the name; Build; then Write the "
         "data. The typed overload takes any contiguous container and passes its bytes on.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeKit();
        const std::vector<float> corners{-1.f, -1.f, 0.f, 1.f, -1.f, 0.f};
        auto typed = HostBuffer(kit->gpu.device, *kit->allocator, corners, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "corners");
        REQUIRE_MESSAGE(typed, "HostBuffer failed: " << (typed ? "" : typed.GetError().Detail()));
        CHECK(typed->Size() == corners.size() * sizeof(float));
        CHECK(typed->IsHostVisible());
        CHECK((typed->Usage() & VK_BUFFER_USAGE_VERTEX_BUFFER_BIT) != 0u);
        CHECK(std::memcmp(typed->MappedData(), corners.data(), corners.size() * sizeof(float)) == 0);
        const std::byte raw[3]{std::byte{1}, std::byte{2}, std::byte{3}};
        auto bytes = HostBuffer(kit->gpu.device, *kit->allocator, std::span<const std::byte>(raw), VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
        REQUIRE(bytes);
        CHECK(bytes->Size() == 3u);
        CHECK(std::memcmp(bytes->MappedData(), raw, 3u) == 0);
        // The header's own forms: a span with a fixed extent of non-const elements, and an array.
        std::array<uint16_t, 3> indices{0u, 1u, 2u};
        auto fixed = HostBuffer(kit->gpu.device, *kit->allocator, std::span(indices), VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
        auto whole = HostBuffer(kit->gpu.device, *kit->allocator, indices, VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
        REQUIRE(fixed);
        REQUIRE(whole);
        CHECK(fixed->Size() == 6u);
        CHECK(whole->Size() == 6u);
        CHECK(std::memcmp(whole->MappedData(), indices.data(), 6u) == 0);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("HostBuffer of no data is refused, and logged once",
         "No buffer can have 0 bytes. The data may have come from a file a person chose, so an empty one is a failure "
         "to report, not a bug to stop at.",
         "Check the size before building: Error(InvalidArgument, \"HostBuffer of no data\"), logged under Buffer.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeKit();
        auto sink = std::make_shared<MemorySink>();
        Log::AddSink(sink);
        auto none = HostBuffer(kit->gpu.device, *kit->allocator, std::span<const std::byte>{}, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
        Log::ClearSinks();
        REQUIRE_FALSE(none.HasValue());
        CHECK(none.GetError().Code() == ErrorCode::InvalidArgument);
        CHECK(none.GetError().Detail() == "HostBuffer of no data");
        const auto records = sink->Records();
        REQUIRE(records.size() == 1u);
        CHECK(records[0].level == LogLevel::Error);
        CHECK(records[0].category == "Buffer");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("RecordFillBuffer and RecordUpdateBuffer write a buffer from the command buffer, in 4-byte steps",
         "Given in Commands/Recording.hpp. vkCmdFillBuffer repeats one 4-byte word over a range; vkCmdUpdateBuffer copies up "
         "to 65536 bytes that travel inside the command buffer itself, so no staging buffer is needed for a few bytes.",
         "A whole fill, a fill of words 4 to 11, updates of an array, a 64-bit value, a std::vector's bytes and a span's, and a 65536-"
         "byte update, each read back. Then six broken sizes or offsets: six assertions, nothing recorded.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = MakeKit();
        Buffer buffer = MakeBuffer(*kit, 64u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::DeviceLocal);
        const std::array<uint32_t, 4> four{101u, 102u, 103u, 104u};
        const uint64_t wide = 0x0123456789ABCDEFull;
        const std::array<uint32_t, 2> two{7u, 8u};   // its bytes as a span of fixed size: the bytes go, not the span
        std::vector<std::byte> bytes(16u);
        for (size_t i = 0; i < bytes.size(); ++i) bytes[i] = std::byte(0xC0u + i);
        auto ran = ImmediateSubmit(kit->gpu.device, *kit->pool, [&](VkCommandBuffer cb) {
            const auto After = [&] { Barrier(cb, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_TRANSFER_BIT,
                                             VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT); };
            RecordFillBuffer(cb, buffer.Handle(), 0u, VK_WHOLE_SIZE, 0x11111111u);
            After();
            RecordFillBuffer(cb, buffer.Handle(), 4u * 4u, 8u * 4u, 0x22222222u);
            RecordUpdateBuffer(cb, buffer.Handle(), 20u * 4u, four);
            RecordUpdateBuffer(cb, buffer.Handle(), 30u * 4u, wide);
            RecordUpdateBuffer(cb, buffer.Handle(), 40u * 4u, bytes);
            RecordUpdateBuffer(cb, buffer.Handle(), 44u * 4u, std::as_bytes(std::span(two)));
            After();
        });
        REQUIRE_MESSAGE(ran, "the commands did not run: " << (ran ? "" : ran.GetError().Detail()));
        std::vector<uint32_t> want(64u, 0x11111111u);
        std::fill(want.begin() + 4, want.begin() + 12, 0x22222222u);
        std::copy(four.begin(), four.end(), want.begin() + 20);
        std::memcpy(&want[30], &wide, 8u);
        std::memcpy(&want[40], bytes.data(), 16u);
        want[44] = 7u;
        want[45] = 8u;
        const std::vector<uint32_t> got = ReadBack(*kit, buffer, 64u);
        size_t wrong = 0u;
        for (size_t i = 0; i < 64u; ++i) wrong += got[i] != want[i];
        CHECK_MESSAGE(wrong == 0u, wrong << " of 64 words are not what the fills and updates wrote");

        Buffer large = MakeBuffer(*kit, 65536u, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::DeviceLocal);
        std::vector<uint32_t> words(16384u);
        for (uint32_t i = 0; i < 16384u; ++i) words[i] = i * 2654435761u;
        auto ranLarge = ImmediateSubmit(kit->gpu.device, *kit->pool, [&](VkCommandBuffer cb) {
            RecordUpdateBuffer(cb, large.Handle(), 0u, std::as_bytes(std::span(words)));
            Barrier(cb, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
        });
        REQUIRE(ranLarge);
        CHECK_MESSAGE(ReadBack(*kit, large, 16384u) == words, "the 65536-byte update, the most one command may carry, did not arrive whole");

        {
            FRG::Test::ExpectAssertions expect;
            const std::array<std::byte, 6> six{};
            std::vector<std::byte> tooMany(65540u);
            RecordFillBuffer(VK_NULL_HANDLE, buffer.Handle(), 2u, 8u, 0u);          // offset not a multiple of 4
            RecordFillBuffer(VK_NULL_HANDLE, buffer.Handle(), 0u, 6u, 0u);          // size not a multiple of 4
            RecordFillBuffer(VK_NULL_HANDLE, buffer.Handle(), 0u, 0u, 0u);          // size 0
            RecordUpdateBuffer(VK_NULL_HANDLE, buffer.Handle(), 2u, four);          // offset not a multiple of 4
            RecordUpdateBuffer(VK_NULL_HANDLE, buffer.Handle(), 0u, six);           // 6 bytes
            RecordUpdateBuffer(VK_NULL_HANDLE, buffer.Handle(), 0u, tooMany);       // more than 65536
            CHECK_MESSAGE(expect.Count() == 6u, expect.Count() << " of the 6 broken sizes and offsets were asserted");
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
