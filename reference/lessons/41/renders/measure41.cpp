// Lesson 41's measurements on the course's GPU, built against the reference engine (make.sh): a slot reused too early,
// shown with a table the GPU reads while frames are in flight; and what deferring the reuse costs in slots.
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include <Descriptors/BindlessIndex.hpp>
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Presentation/FrameRing.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Sync/Sync.hpp>
#include <cstdio>
#include <cstring>
#include <optional>
#include <string>
#include <vector>
using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;
using namespace FRG::Sync;
using namespace FRG::Descriptors;
using namespace FRG::Presentation;

namespace {
// An instance with synchronization validation on, a device with no surface, an allocator.
struct Rig {
    std::optional<Instance> instance;
    std::optional<Device> device;
    std::optional<MemoryAllocator> allocator;
    Rig()
    {
        static VkValidationFeatureEnableEXT kSync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
        static VkValidationFeaturesEXT features{VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT};
        features.enabledValidationFeatureCount = 1u; features.pEnabledValidationFeatures = &kSync;
        auto i = InstanceBuilder().SetApplicationName("measure41").SetValidation(true).AddOptionalExtension("VK_EXT_validation_features")
                     .AddExtensionStruct(&features).Build();
        REQUIRE(i);
        instance.emplace(std::move(i).Value());
        auto d = DeviceBuilder().SetPresentRequired(false).Build(*instance);   // no window: nothing to present to
        REQUIRE(d);
        device.emplace(std::move(d).Value());
        auto a = MemoryAllocator::Create(*device);
        REQUIRE(a);
        allocator.emplace(std::move(a).Value());
    }
    ~Rig() { if (device) (void)device->WaitIdle(); allocator.reset(); device.reset(); instance.reset(); }
};

// GPU work that takes a while: `count` clears of a whole image, moved from UNDEFINED at the start of each frame (the
// image is the slot's own, so the slot's fence orders its reuse), as in Lesson 37's measurements.
void Busy(VkCommandBuffer c, VkImage image, int count)
{
    TransitionImage(c, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    for (int k = 0; k < count; ++k) {
        const VkClearColorValue v{{float(k % 2), 0.f, 0.f, 1.f}};
        vkCmdClearColorImage(c, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &v, 1u, &range);
        if (k + 1 < count) TransitionImage(c, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    }
}
} // namespace

TEST_CASE("Lesson 41 measurements")
{
    FRG_REQUIRE_GPU();
    auto sink = std::make_shared<MemorySink>();   // what the validation layer reports, counted after each run
    Log::AddSink(sink);

    // ---- a slot reused too early. The "table" is a host-visible buffer of uint32: what slot s holds, as a bindless
    // table's descriptor would, is written into entry s by the CPU when a texture is given the slot. Every frame k
    // streams a texture in: it acquires a slot for texture k and writes k into it, records GPU work that takes a while
    // and a copy of the entry into frame k's own result, and submits. Texture k is drawn by frame k only, and released
    // either at the end of frame k, after its draw is submitted ("in the frame that drew it"), or at the start of frame
    // k + 1, before that frame's Acquire ("a frame later"). The loop runs 2 frames in flight (a FrameRing of 2 slots,
    // each frame waiting for its slot's fence first); the allocator defers reuse by 0, 1 or 2; EndFrame ends each frame.
    {
        Rig rig;
        constexpr uint32_t kFrames = 16u, kSlots = 2u, kCapacity = 8u;
        for (const bool later : {false, true})
        for (const uint32_t defer : {0u, 1u, 2u}) {
            auto table = BufferBuilder().SetSize(4u * kCapacity).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT)
                             .SetMemory(MemoryUsage::HostVisible).Build(*rig.device, *rig.allocator);
            REQUIRE(table);
            auto results = BufferBuilder().SetSize(4u * kFrames).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                               .SetMemory(MemoryUsage::HostCached).Build(*rig.device, *rig.allocator);
            REQUIRE(results);
            FrameRing ring(kSlots);
            std::vector<CommandPool> pools;
            std::vector<VkCommandBuffer> buffers;
            std::vector<Fence> fences;
            std::vector<Image> busy;
            for (uint32_t s = 0; s < kSlots; ++s) {
                CommandPoolDesc pd; pd.queueFamily = rig.device->GraphicsQueue().FamilyIndex(); pd.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
                auto pool = CommandPool::Create(*rig.device, pd);
                REQUIRE(pool);
                auto cb = pool->AllocatePrimary();
                REQUIRE(cb);
                FenceDesc fd; fd.signalled = true;
                auto fence = Fence::Create(*rig.device, fd);
                REQUIRE(fence);
                auto im = ImageBuilder().SetExtent(1024u, 1024u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                              .AddUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT).Build(*rig.device, *rig.allocator);
                REQUIRE(im);
                pools.push_back(std::move(pool).Value()); buffers.push_back(*cb); fences.push_back(std::move(fence).Value());
                busy.push_back(std::move(im).Value());
            }
            sink->Clear();
            BindlessIndexAllocator slots{kCapacity, defer};
            std::vector<uint32_t> slotOf(kFrames);
            uint32_t most = 0u;   // the most slots taken at once: in use and pending together
            for (uint32_t k = 0; k < kFrames; ++k) {
                const uint32_t slot = ring.SlotFor(k);
                REQUIRE(fences[slot].Wait());
                REQUIRE(fences[slot].Reset());
                REQUIRE(pools[slot].Reset());
                if (later && k > 0u) REQUIRE(slots.Release(slotOf[k - 1u]));   // texture k - 1 streamed out, a frame later
                const auto got = slots.Acquire();                      // texture k is streamed in
                REQUIRE(got.has_value());
                slotOf[k] = *got;
                most = std::max(most, slots.InUse() + slots.Pending());
                std::memcpy(static_cast<uint8_t*>(table->MappedData()) + 4u * *got, &k, 4u);   // the slot now holds texture k
                REQUIRE(table->Flush());
                VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
                bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
                REQUIRE(vkBeginCommandBuffer(buffers[slot], &bi) == VK_SUCCESS);
                Busy(buffers[slot], busy[slot].Handle(), 12);
                VkBufferCopy region{4u * *got, 4u * k, 4u};            // the draw: read what slot *got holds
                vkCmdCopyBuffer(buffers[slot], table->Handle(), results->Handle(), 1u, &region);
                RecordHostReadBarrier(buffers[slot], VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
                REQUIRE(vkEndCommandBuffer(buffers[slot]) == VK_SUCCESS);
                VkCommandBufferSubmitInfo ci{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO}; ci.commandBuffer = buffers[slot];
                VkSubmitInfo2 si{VK_STRUCTURE_TYPE_SUBMIT_INFO_2}; si.commandBufferInfoCount = 1u; si.pCommandBufferInfos = &ci;
                REQUIRE(rig.device->GraphicsQueue().Submit(si, fences[slot].Handle()));
                if (!later) REQUIRE(slots.Release(*got));             // texture k streamed out in the frame that drew it
                slots.EndFrame();
            }
            REQUIRE(rig.device->WaitIdle());
            REQUIRE(results->Invalidate());
            const auto* read = static_cast<const uint32_t*>(results->MappedData());
            std::string seenSlots, seen;
            uint32_t wrong = 0u;
            for (uint32_t k = 0; k < kFrames; ++k) {
                seenSlots += std::to_string(slotOf[k]) + " ";
                seen += std::to_string(read[k]) + " ";
                wrong += read[k] != k ? 1u : 0u;
            }
            std::printf("== %u frames, 2 in flight; a texture released %s; reuse deferred by %u\n",
                        kFrames, later ? "a frame after its draw" : "in the frame of its draw", defer);
            std::printf("  the slot each frame's texture got: %s\n", seenSlots.c_str());
            std::printf("  what each frame's draw read:       %s\n", seen.c_str());
            std::printf("  frames that drew another frame's texture: %u of %u; most slots taken at once: %u\n", wrong,
                        kFrames, most);
            uint32_t layer = 0u;
            for (const auto& r : sink->Records()) layer += r.category == "Validation" ? 1u : 0u;   // the layer's messages, in any layer's wording
            std::printf("  validation layer messages, synchronization validation on: %u\n", layer);
        }
    }

    // ---- that synchronization validation is on in that rig: two copies into one place, with no barrier between them
    {
        Rig rig;
        sink->Clear();
        auto src = BufferBuilder().SetSize(4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT).SetMemory(MemoryUsage::HostVisible)
                       .Build(*rig.device, *rig.allocator);
        auto dst = BufferBuilder().SetSize(4u).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(MemoryUsage::HostCached)
                       .Build(*rig.device, *rig.allocator);
        REQUIRE((src && dst));
        CommandPoolDesc pd; pd.queueFamily = rig.device->GraphicsQueue().FamilyIndex();
        auto pool = CommandPool::Create(*rig.device, pd);
        REQUIRE(pool);
        auto cb = pool->AllocatePrimary();
        REQUIRE(cb);
        VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        REQUIRE(vkBeginCommandBuffer(*cb, &bi) == VK_SUCCESS);
        const VkBufferCopy region{0u, 0u, 4u};
        vkCmdCopyBuffer(*cb, src->Handle(), dst->Handle(), 1u, &region);
        vkCmdCopyBuffer(*cb, src->Handle(), dst->Handle(), 1u, &region);   // the same bytes again, no barrier: a hazard
        REQUIRE(vkEndCommandBuffer(*cb) == VK_SUCCESS);
        VkCommandBufferSubmitInfo ci{VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO}; ci.commandBuffer = *cb;
        VkSubmitInfo2 si{VK_STRUCTURE_TYPE_SUBMIT_INFO_2}; si.commandBufferInfoCount = 1u; si.pCommandBufferInfos = &ci;
        (void)rig.device->GraphicsQueue().Submit(si, VK_NULL_HANDLE);
        REQUIRE(rig.device->WaitIdle());
        uint32_t hazards = 0u;
        for (const auto& r : sink->Records())   // layer 1.3.275 names it "SYNC-HAZARD-...", layer 1.4.357 "... hazard detected."
            hazards += r.category == "Validation" && (r.message.find("SYNC-HAZARD") != std::string::npos ||
                                                      r.message.find(" hazard detected.") != std::string::npos) ? 1u : 0u;
        std::printf("== the check that synchronization validation is on: two copies into one place, no barrier: %s\n",
                    hazards ? "reported as a hazard" : "NOT reported");
        sink->Clear();
    }

    // ---- what deferring costs: 100 textures live, 5 of them replaced every frame, for 1,000 frames; the table needs
    // as many slots as are ever in use and pending together. No GPU: the allocator alone.
    std::printf("== 100 textures live, 5 replaced each frame, 1,000 frames: the slots the table needs\n");
    for (const uint32_t defer : {0u, 1u, 2u, 3u}) {
        BindlessIndexAllocator slots{1000u, defer};
        std::vector<uint32_t> live;
        for (int t = 0; t < 100; ++t) live.push_back(*slots.Acquire());
        uint32_t most = 100u;
        for (int f = 0; f < 1000; ++f) {
            for (int r = 0; r < 5; ++r) {
                const size_t which = size_t((f * 5 + r) * 37 % 100);   // which of the 100 is replaced: spread round
                REQUIRE(slots.Release(live[which]));
                const auto got = slots.Acquire();
                REQUIRE(got.has_value());
                live[which] = *got;
                most = std::max(most, slots.InUse() + slots.Pending());
            }
            slots.EndFrame();
        }
        std::printf("  reuse deferred by %u frame%s: %u slots (100 in use, %u pending at most)\n", defer, defer == 1u ? "" : "s",
                    most, most - 100u);
    }

    // ---- one slot released twice: the class, and a model of it without the per-slot check (a plain free list,
    // 0 frames in flight so that a release frees at once)
    std::printf("== a slot released twice, then two textures given slots (0 frames in flight)\n");
    {
        BindlessIndexAllocator slots{4u, 0u};
        const uint32_t a = *slots.Acquire();
        const bool first = slots.Release(a), second = slots.Release(a);
        const uint32_t x = *slots.Acquire(), y = *slots.Acquire();
        std::printf("  the class:            Release %s then %s; the two textures get slots %u and %u\n",
                    first ? "true" : "false", second ? "true" : "false", x, y);
    }
    {
        std::vector<uint32_t> freeList;   // the model: Release pushes, Acquire pops, nothing checked
        uint32_t next = 0u;
        auto acquire = [&] { if (!freeList.empty()) { uint32_t i = freeList.back(); freeList.pop_back(); return i; } return next++; };
        const uint32_t a = acquire();
        freeList.push_back(a); freeList.push_back(a);
        const uint32_t x = acquire(), y = acquire();
        std::printf("  without the check:    both releases taken; the two textures get slots %u and %u\n", x, y);
    }

    // ---- which validation layer the runs above loaded (the loader finds it through VK_LAYER_PATH, set by env.sh)
    {
        uint32_t layerCount = 0u;
        vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
        std::vector<VkLayerProperties> found(layerCount);
        vkEnumerateInstanceLayerProperties(&layerCount, found.data());
        for (const VkLayerProperties& l : found)
            if (std::string(l.layerName) == "VK_LAYER_KHRONOS_validation")
                std::printf("== the validation layer: %s %u.%u.%u\n", l.layerName, VK_API_VERSION_MAJOR(l.specVersion),
                            VK_API_VERSION_MINOR(l.specVersion), VK_API_VERSION_PATCH(l.specVersion));
    }
}
