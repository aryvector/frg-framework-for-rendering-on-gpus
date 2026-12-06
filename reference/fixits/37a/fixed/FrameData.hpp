// fixit 37a - the colleague's per-frame data: the CPU's copy of what each frame reads, one buffer per copy.
#pragma once
#include <Resources/Buffer.hpp>
#include <Presentation/FrameRing.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <vector>

// The buffers frames write their data into, and the ring of frame slots the program runs.
struct FrameData {
    FRG::Presentation::FrameRing ring;
    std::vector<FRG::Resources::Buffer> buffers;

    // The buffer frame `frame` writes its data into, after waiting for its slot's fence: the slot's own.
    FRG::Resources::Buffer& For(uint64_t frame) { return buffers[ring.SlotFor(frame)]; }
};

// One copy of `bytes` per frame slot, host-visible: as many copies as frames in flight.
inline FRG::Core::Result<FrameData> MakeFrameData(const FRG::Devices::Device& device, FRG::GpuMemory::MemoryAllocator& allocator, FRG::Presentation::FrameRing ring,
                                            VkDeviceSize bytes)
{
    FrameData data;
    data.ring = ring;
    for (uint32_t copy = 0; copy < ring.Slots(); ++copy) {
        auto buffer = FRG::Resources::BufferBuilder().SetSize(bytes).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT)
                          .SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(device, allocator);
        if (!buffer) return buffer.GetError();
        data.buffers.push_back(std::move(buffer).Value());
    }
    return data;
}
