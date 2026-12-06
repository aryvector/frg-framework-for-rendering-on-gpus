#include "Pch.hpp"   // the standard library, for this module (frg/src/Devices/Pch.hpp)
#include <Devices/Queues.hpp>



namespace FRG::Devices
{
//@@ step 11
std::optional<uint32_t> FindGraphicsFamily(const std::vector<QueueFamily>& families) noexcept
{
    for (const QueueFamily& family : families)
        if ((family.flags & VK_QUEUE_GRAPHICS_BIT) && family.supportsPresent)   // one question: both, in one family
            return family.index;
    return std::nullopt;
}

std::optional<uint32_t> FindAsyncComputeFamily(const std::vector<QueueFamily>& families) noexcept
{
    for (const QueueFamily& family : families)                                  // queues of its own, beside the frame's
        if ((family.flags & VK_QUEUE_COMPUTE_BIT) && !(family.flags & VK_QUEUE_GRAPHICS_BIT))
            return family.index;
    for (const QueueFamily& family : families)                                  // then any compute: often the graphics one
        if (family.flags & VK_QUEUE_COMPUTE_BIT)
            return family.index;
    return std::nullopt;
}

std::optional<uint32_t> FindTransferFamily(const std::vector<QueueFamily>& families) noexcept
{
    for (const QueueFamily& family : families)                                  // copies and nothing else
        if ((family.flags & VK_QUEUE_TRANSFER_BIT) && !(family.flags & (VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT)))
            return family.index;
    // Then any family that can transfer: graphics and compute families can, whether or not they report TRANSFER.
    for (const QueueFamily& family : families)
        if (family.flags & (VK_QUEUE_TRANSFER_BIT | VK_QUEUE_GRAPHICS_BIT | VK_QUEUE_COMPUTE_BIT))
            return family.index;
    return std::nullopt;
}
//@@ end
//@@ step 19

std::optional<uint32_t> FindSeparateComputeFamily(const std::vector<QueueFamily>& families, uint32_t graphicsFamily) noexcept
{
    for (const QueueFamily& family : families)                                  // compute alone, and not the device's own
        if (family.index != graphicsFamily && (family.flags & VK_QUEUE_COMPUTE_BIT) && !(family.flags & VK_QUEUE_GRAPHICS_BIT))
            return family.index;
    for (const QueueFamily& family : families)                                  // then any other family with compute
        if (family.index != graphicsFamily && (family.flags & VK_QUEUE_COMPUTE_BIT))
            return family.index;
    return std::nullopt;                                                        // one queue it is
}
//@@ end
} // namespace FRG::Devices
