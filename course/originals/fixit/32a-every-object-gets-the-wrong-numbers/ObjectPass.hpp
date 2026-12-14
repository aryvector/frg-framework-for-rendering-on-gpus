// ObjectPass.hpp - a colleague's code. One set for every object: binding 1 is the object's output slice, binding 0 its
// input slice, both dynamic storage buffers in one big buffer each. "The set layout lists the output first, so the
// offsets are given in that order: output, then input."
#pragma once
#include <Descriptors/DescriptorCommands.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <array>
#include <cstdint>

inline FRG::Core::Result<FRG::Descriptors::DescriptorSetLayout> MakeObjectLayout(const FRG::Devices::Device& device)
{
    return FRG::Descriptors::DescriptorSetLayoutBuilder()
        .AddBinding(1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, VK_SHADER_STAGE_COMPUTE_BIT)   // the object's output
        .AddBinding(0u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, VK_SHADER_STAGE_COMPUTE_BIT)   // the object's input
        .SetDebugName("object")
        .Build(device);
}

// The dynamic offsets of object `index`'s two slices, `stride` bytes apart, in the order the set layout lists them.
inline std::array<uint32_t, 2> ObjectOffsets(uint32_t index, uint32_t stride, uint32_t inputBase, uint32_t outputBase)
{
    return {outputBase + index * stride, inputBase + index * stride};
}
