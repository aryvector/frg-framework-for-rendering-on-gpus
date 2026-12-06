#include "Pch.hpp"   // the standard library, for this module (frg/src/GpuMemory/Pch.hpp)
#include <GpuMemory/Sparse.hpp>
#include <Resources/ImageView.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Resources;

namespace FRG::GpuMemory
{
//@@ step 11
namespace
{
std::string Name(const TileCoord& t)
{
    return "tile (" + std::to_string(t.x) + ", " + std::to_string(t.y) + ") of level " + std::to_string(t.level);
}

bool SameTile(const TileCoord& a, const TileCoord& b)
{
    return a.x == b.x && a.y == b.y && a.level == b.level;
}
} // namespace
//@@ end

//@@ step 9
bool IsInMipTail(const SparseImageLayout& layout, uint32_t level) noexcept
{
    return level >= layout.mipTailFirstLevel && level < layout.mipLevels;
}

VkExtent2D TilesInLevel(const SparseImageLayout& layout, uint32_t level) noexcept
{
    if (level >= layout.mipLevels || IsInMipTail(layout, level) || layout.tile.width == 0u || layout.tile.height == 0u)
        return {0u, 0u};
    const VkExtent3D texels = MipExtent({layout.extent.width, layout.extent.height, 1u}, level);   // halved, never below 1
    return {(texels.width + layout.tile.width - 1u) / layout.tile.width,                         // a part tile is a tile
            (texels.height + layout.tile.height - 1u) / layout.tile.height};
}

uint64_t TileCount(const SparseImageLayout& layout) noexcept
{
    uint64_t count = 0u;
    for (uint32_t level = 0; level < layout.mipLevels; ++level)
    {
        const VkExtent2D tiles = TilesInLevel(layout, level);   // {0, 0} in the tail
        count += uint64_t(tiles.width) * tiles.height;
    }
    return count;
}
//@@ end

//@@ step 10
VkSparseImageMemoryBind MakeTileBind(const SparseImageLayout& layout, TileCoord tile, VkDeviceMemory memory,
                                     VkDeviceSize memoryOffset) noexcept
{
    const VkExtent3D level = MipExtent({layout.extent.width, layout.extent.height, 1u}, tile.level);
    const uint32_t x = tile.x * layout.tile.width;
    const uint32_t y = tile.y * layout.tile.height;
    VkSparseImageMemoryBind bind{};
    bind.subresource = {VK_IMAGE_ASPECT_COLOR_BIT, tile.level, 0u};
    bind.offset = {int32_t(x), int32_t(y), 0};
    // A whole tile, or what is left of the level from the tile's corner: the last tile reaches the edge (01108).
    bind.extent = {x < level.width ? std::min(layout.tile.width, level.width - x) : layout.tile.width,
                   y < level.height ? std::min(layout.tile.height, level.height - y) : layout.tile.height, 1u};
    bind.memory = memory;
    bind.memoryOffset = memory == VK_NULL_HANDLE ? 0u : memoryOffset;   // ignored when unbinding
    return bind;
}

VkSparseMemoryBind MakeMipTailBind(const SparseImageLayout& layout, VkDeviceMemory memory, VkDeviceSize memoryOffset) noexcept
{
    VkSparseMemoryBind bind{};
    bind.resourceOffset = layout.mipTailOffset;   // the tail's place in the image's opaque range
    bind.size = layout.mipTailBytes;
    bind.memory = memory;
    bind.memoryOffset = memoryOffset;
    return bind;
}
//@@ end

//@@ step 11
std::vector<std::string> ValidateTileBindings(const SparseImageLayout& layout, std::span<const TileBinding> bindings,
                                              VkDeviceSize memoryBytes, bool aliasingEnabled)
{
    std::vector<std::string> problems;
    for (size_t i = 0; i < bindings.size(); ++i)
    {
        const TileBinding& b = bindings[i];
        if (b.tile.level >= layout.mipLevels)
        {
            problems.push_back(Name(b.tile) + ": the image has " + std::to_string(layout.mipLevels) +
                               " levels (VUID-VkSparseImageMemoryBindInfo-subresource-01722)");
            continue;   // nothing else about it means anything
        }
        if (IsInMipTail(layout, b.tile.level))
        {
            problems.push_back(Name(b.tile) + ": level " + std::to_string(b.tile.level) +
                               " is in the mip tail, which is bound as a whole (MakeMipTailBind)");
            continue;
        }
        const VkExtent2D tiles = TilesInLevel(layout, b.tile.level);
        if (b.tile.x >= tiles.width || b.tile.y >= tiles.height)
            problems.push_back(Name(b.tile) + ": outside the level, which is " + std::to_string(tiles.width) + " x " +
                               std::to_string(tiles.height) + " tiles");
        for (size_t j = 0; j < i; ++j)
            if (SameTile(bindings[j].tile, b.tile))
            {
                problems.push_back(Name(b.tile) + ": listed more than once, and one batch must not bind a range more than "
                                   "once (vkQueueBindSparse)");
                break;   // once is enough to say it
            }
        if (!b.memoryOffset) continue;   // an unbinding takes no memory
        const VkDeviceSize at = *b.memoryOffset;
        if (layout.pageBytes != 0u && at % layout.pageBytes != 0u)
            problems.push_back(Name(b.tile) + ": memoryOffset " + std::to_string(at) + " is not a multiple of the page, " +
                               std::to_string(layout.pageBytes) + " bytes (VUID-VkSparseImageMemoryBind-memory-01105)");
        if (at > memoryBytes || memoryBytes - at < layout.pageBytes)   // never at + pageBytes: it could wrap
            problems.push_back(Name(b.tile) + ": its page, at " + std::to_string(at) + ", does not fit in " +
                               std::to_string(memoryBytes) + " bytes of memory");
        if (aliasingEnabled) continue;
        for (size_t j = 0; j < i; ++j)
        {
            const TileBinding& earlier = bindings[j];
            if (SameTile(earlier.tile, b.tile) || !earlier.memoryOffset || *earlier.memoryOffset != at ||
                earlier.tile.level >= layout.mipLevels || IsInMipTail(layout, earlier.tile.level))
                continue;   // the same tile twice is said above, not as aliasing
            problems.push_back(Name(b.tile) + ": memoryOffset " + std::to_string(at) + " is " + Name(earlier.tile) +
                               "'s too, and aliasing is not enabled: the two are not data consistent");
            break;   // once is enough to say it
        }
    }
    return problems;
}
//@@ end

//@@ step 12
Result<SparseImageLayout> QuerySparseLayout(const Device& device, VkImage image, VkExtent2D extent, uint32_t mipLevels)
{
    VkMemoryRequirements memory{};
    vkGetImageMemoryRequirements(device.Handle(), image, &memory);
    uint32_t count = 0u;
    vkGetImageSparseMemoryRequirements(device.Handle(), image, &count, nullptr);
    std::vector<VkSparseImageMemoryRequirements> all(count);
    vkGetImageSparseMemoryRequirements(device.Handle(), image, &count, all.data());
    for (const VkSparseImageMemoryRequirements& r : all)
    {
        if (!(r.formatProperties.aspectMask & VK_IMAGE_ASPECT_COLOR_BIT)) continue;
        SparseImageLayout layout;
        layout.extent = extent;
        layout.mipLevels = mipLevels;
        layout.tile = {r.formatProperties.imageGranularity.width, r.formatProperties.imageGranularity.height};
        layout.pageBytes = memory.alignment;   // the page: every memoryOffset a multiple of it (01105)
        layout.totalBytes = memory.size;
        layout.memoryTypeBits = memory.memoryTypeBits;
        layout.mipTailFirstLevel = std::min(r.imageMipTailFirstLod, mipLevels);   // the course's GPU: 10 of 10, no tail
        layout.mipTailBytes = layout.mipTailFirstLevel < mipLevels ? r.imageMipTailSize : 0u;
        layout.mipTailOffset = r.imageMipTailOffset;
        return layout;
    }
    return Error(ErrorCode::FeatureUnsupported, "the device reports no sparse memory requirements for the image's colour aspect");
}
//@@ end

//@@ step 13
Result<void> BindSparse(const Device& device, VkImage image, std::span<const VkSparseImageMemoryBind> tiles,
                        std::span<const VkSparseMemoryBind> mipTail)
{
    if (tiles.empty() && mipTail.empty()) return {};
    const uint32_t family = device.GraphicsQueue().FamilyIndex();
    uint32_t count = 0u;
    vkGetPhysicalDeviceQueueFamilyProperties(device.PhysicalHandle(), &count, nullptr);
    std::vector<VkQueueFamilyProperties> families(count);
    vkGetPhysicalDeviceQueueFamilyProperties(device.PhysicalHandle(), &count, families.data());
    if (family >= count || !(families[family].queueFlags & VK_QUEUE_SPARSE_BINDING_BIT))
        return Error(ErrorCode::FeatureUnsupported, "queue family " + std::to_string(family) + " cannot bind sparse memory");
    const VkSparseImageMemoryBindInfo imageBinds{image, uint32_t(tiles.size()), tiles.data()};
    const VkSparseImageOpaqueMemoryBindInfo opaqueBinds{image, uint32_t(mipTail.size()), mipTail.data()};
    VkBindSparseInfo info{};
    info.sType = VK_STRUCTURE_TYPE_BIND_SPARSE_INFO;
    info.imageBindCount = tiles.empty() ? 0u : 1u;
    info.pImageBinds = &imageBinds;
    info.imageOpaqueBindCount = mipTail.empty() ? 0u : 1u;
    info.pImageOpaqueBinds = &opaqueBinds;
    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    VkFence fence = VK_NULL_HANDLE;
    if (const VkResult r = vkCreateFence(device.Handle(), &fenceInfo, nullptr, &fence); r != VK_SUCCESS)
        return Error(ErrorCode::VulkanCallFailed, "vkCreateFence", r);
    const VkResult bound = vkQueueBindSparse(device.GraphicsQueue().Handle(), 1u, &info, fence);
    constexpr uint64_t fiveSeconds = 5'000'000'000ull;   // a bind takes far less; a fence never signalled would wait forever
    const VkResult waited = bound == VK_SUCCESS ? vkWaitForFences(device.Handle(), 1u, &fence, VK_TRUE, fiveSeconds) : VK_SUCCESS;
    if (waited == VK_TIMEOUT) vkQueueWaitIdle(device.GraphicsQueue().Handle());   // the fence may still be in use
    vkDestroyFence(device.Handle(), fence, nullptr);   // after the wait: the binds are done when this returns
    if (bound != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkQueueBindSparse", bound);
    if (waited == VK_TIMEOUT) return Error(ErrorCode::Timeout, "the binds were not done after 5 seconds", waited);
    if (waited != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkWaitForFences", waited);
    return {};
}
//@@ end

} // namespace FRG::GpuMemory
