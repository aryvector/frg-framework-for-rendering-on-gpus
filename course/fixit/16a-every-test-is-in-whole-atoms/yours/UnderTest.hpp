#pragma once
#include <GpuMemory/MemoryAllocator.hpp>
inline VkMappedMemoryRange MakeRange(VkDeviceMemory m, VkDeviceSize ms, VkDeviceSize o, VkDeviceSize s, VkDeviceSize a)
{
    return FRG::GpuMemory::MakeMappedRange(m, ms, o, s, a);
}
