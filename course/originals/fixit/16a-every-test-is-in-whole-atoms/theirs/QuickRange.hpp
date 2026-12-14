// QuickRange.hpp - a colleague's version of MakeMappedRange from Lesson 16, with the same arguments.
// It passes all of its tests (TheirTests.cpp). It still has a bug.
#pragma once
#include <vulkan/vulkan.h>

inline VkMappedMemoryRange QuickRange(VkDeviceMemory memory, VkDeviceSize memorySize, VkDeviceSize offset,
                                      VkDeviceSize size, VkDeviceSize atomSize)
{
    const VkDeviceSize atom = atomSize > 0u ? atomSize : 1u;
    VkMappedMemoryRange range{VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE};
    range.memory = memory;
    range.offset = offset / atom * atom;                        // down to an atom
    if (offset >= memorySize) { range.size = 0u; return range; }
    if (size == VK_WHOLE_SIZE) { range.size = VK_WHOLE_SIZE; return range; }
    range.size = (size + atom - 1u) / atom * atom;              // up to whole atoms
    if (range.size > memorySize - range.offset)                 // and never past the memory's end
        range.size = memorySize - range.offset;
    return range;
}
