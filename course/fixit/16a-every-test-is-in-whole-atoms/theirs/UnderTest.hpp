#pragma once
#include "QuickRange.hpp"
inline VkMappedMemoryRange MakeRange(VkDeviceMemory m, VkDeviceSize ms, VkDeviceSize o, VkDeviceSize s, VkDeviceSize a)
{
    return QuickRange(m, ms, o, s, a);
}
