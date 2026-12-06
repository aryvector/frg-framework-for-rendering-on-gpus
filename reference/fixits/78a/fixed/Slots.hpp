// A colleague's table of material slots: four storage buffers, a material's parameters in each, some slots empty.
#pragma once

#include <Descriptors/Robustness.hpp>

#include <vulkan/vulkan.h>

#include <array>
#include <cstddef>

struct Slot
{
    VkBuffer     buffer{VK_NULL_HANDLE};   // VK_NULL_HANDLE: the slot is empty
    VkDeviceSize offset{0u};
    VkDeviceSize range{256u};              // a material's parameters
};

// The descriptor of each slot, for one write of all four.
inline std::array<VkDescriptorBufferInfo, 4> SlotInfos(const std::array<Slot, 4>& slots)
{
    std::array<VkDescriptorBufferInfo, 4> infos{};
    for (size_t k = 0; k < 4u; ++k)
        if (slots[k].buffer == VK_NULL_HANDLE)
            infos[k] = FRG::Descriptors::NullBufferInfo();   // no buffer: offset 0 and VK_WHOLE_SIZE
        else
            infos[k] = {slots[k].buffer, slots[k].offset, slots[k].range};
    return infos;
}
