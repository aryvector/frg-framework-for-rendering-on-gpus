// fixit 41a - the colleague's texture streamer: textures come and go, each given a slot of one table that draws read.
#pragma once
#include <Descriptors/BindlessIndex.hpp>
#include <Resources/Buffer.hpp>
#include <Presentation/FrameRing.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <cstring>
#include <optional>

// The table (a stand-in for Lesson 42's: slot s holds the number of the texture in it) and the slots handed out.
struct Streamer {
    FRG::Descriptors::BindlessIndexAllocator slots;
    FRG::Resources::Buffer table;

    // Gives `texture` a slot and writes it into the table; nothing when the table is full.
    std::optional<uint32_t> Load(uint32_t texture)
    {
        const auto slot = slots.Acquire();
        if (!slot) return std::nullopt;
        std::memcpy(static_cast<uint8_t*>(table.MappedData()) + 4u * *slot, &texture, 4u);
        if (!table.Flush()) return std::nullopt;
        return slot;
    }
    // Gives a texture's slot back; false if it was not in use.
    bool Unload(uint32_t slot) { return slots.Release(slot); }
    // Once a frame, after the frame's last Unload.
    void EndFrame() { slots.EndFrame(); }
};

// A streamer for `capacity` textures, for a program that runs `ring` frame slots.
inline FRG::Core::Result<Streamer> MakeStreamer(const FRG::Devices::Device& device, FRG::GpuMemory::MemoryAllocator& allocator, FRG::Presentation::FrameRing ring,
                                          uint32_t capacity)
{
    (void)ring;
    // "A texture is given back after its draw is submitted, so one frame of waiting is plenty."
    FRG::Descriptors::BindlessIndexAllocator slots{capacity, 1u};
    auto table = FRG::Resources::BufferBuilder().SetSize(4u * capacity).AddUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT)
                     .SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(device, allocator);
    if (!table) return table.GetError();
    return Streamer{std::move(slots), std::move(table).Value()};
}
