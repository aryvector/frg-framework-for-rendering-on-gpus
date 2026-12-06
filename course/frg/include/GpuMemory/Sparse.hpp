/**
 * @file    Sparse.hpp
 * @brief   A sparse image: its full size from the start, memory bound to it one tile at a time.
 * @details Design discussion: lessons/73-sparse-resources.html
 *
 *          A sparse image (VK_IMAGE_CREATE_SPARSE_BINDING_BIT | VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT) is made with no
 *          memory. Its levels are cut into tiles, each of the format's tile size (VkSparseImageFormatProperties::
 *          imageGranularity: 128 x 128 texels for R8G8B8A8_UNORM, 64 KiB, Lesson 73, Step 2), and each tile is bound to
 *          one page of memory, or to none, by vkQueueBindSparse on a queue whose family can bind sparse memory. The
 *          levels smaller than a tile may share one block, the mip tail, which is bound as a whole through an opaque
 *          bind; the course's GPU reports no mip tail (Lesson 73, Step 3), so the tail is checked on numbers only:
 *          IsInMipTail, TilesInLevel, TileCount and MakeMipTailBind on a layout written by hand, and QuerySparseLayout's
 *          handling of a tail not at all.
 *
 *          The rules for a tile's bind are VkSparseImageMemoryBind's: offset a multiple of the tile size (01107, 01109),
 *          extent a multiple of it or reaching the level's edge (01108, 01110), memory and memoryOffset as the image's
 *          memory requirements say (01105: a multiple of their alignment, the page), and, without the
 *          sparseResidencyAliased feature, no overlap with the ranges of memory other resources are bound to (01104).
 *          vkQueueBindSparse adds one: within a batch, a range of a resource is bound once at most. Two tiles of one
 *          image on one page break no VUID, but they are data consistent only with the feature and an image made with
 *          VK_IMAGE_CREATE_SPARSE_ALIASED_BIT; the engine counts them a mistake otherwise. The validation layer 1.4.357
 *          reported only some of these when they were broken (Lesson 73, Step 7): ValidateTileBindings checks the
 *          memory and the tiles of a list of bindings, and MakeTileBind makes the offset and the extent right by
 *          construction.
 */
#pragma once

#include <Devices/Device.hpp>
#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace FRG::GpuMemory
{

/// @brief A tile of a sparse image: its column and row, counted in tiles, in one mip level.
struct TileCoord final
{
    uint32_t x{0u};
    uint32_t y{0u};
    uint32_t level{0u};
};

/// @brief What the device says about one sparse 2D image's tiles and memory (QuerySparseLayout).
struct SparseImageLayout final
{
    VkExtent2D   extent{};               ///< level 0, in texels
    uint32_t     mipLevels{1u};
    VkExtent2D   tile{};                 ///< the tile, in texels: imageGranularity
    VkDeviceSize pageBytes{0u};          ///< one tile's memory, and the alignment of every memoryOffset
    VkDeviceSize totalBytes{0u};         ///< every tile and the mip tail, bound: the memory requirements' size
    uint32_t     memoryTypeBits{0u};
    uint32_t     mipTailFirstLevel{0u};  ///< the first level in the mip tail; mipLevels when there is no tail
    VkDeviceSize mipTailBytes{0u};       ///< 0 when there is no tail
    VkDeviceSize mipTailOffset{0u};      ///< the tail's offset in the image's opaque memory range
};

/**
 * @brief   The layout of @p image, a sparse 2D image of colour of @p extent and @p mipLevels levels, as the device
 *          reports it: vkGetImageMemoryRequirements and vkGetImageSparseMemoryRequirements.
 * @return  FeatureUnsupported when the device reports no sparse requirements for the colour aspect.
 */
[[nodiscard]] Core::Result<SparseImageLayout> QuerySparseLayout(const Devices::Device& device, VkImage image, VkExtent2D extent,
                                                          uint32_t mipLevels);

/// @brief   Whether @p level is in the mip tail: at or past mipTailFirstLevel, and below mipLevels.
[[nodiscard]] bool IsInMipTail(const SparseImageLayout& layout, uint32_t level) noexcept;

/**
 * @brief   How many tiles across and down cover @p level: the level's extent (MipExtent: halved with a floor of 1)
 *          over the tile, each rounded up. {0, 0} for a level in the mip tail, or at or past mipLevels.
 */
[[nodiscard]] VkExtent2D TilesInLevel(const SparseImageLayout& layout, uint32_t level) noexcept;

/// @brief   The tiles of every level outside the mip tail: what totalBytes holds besides the tail, in pages.
[[nodiscard]] uint64_t TileCount(const SparseImageLayout& layout) noexcept;

/**
 * @brief   The bind of tile @p tile to @p memory at @p memoryOffset: its offset is the tile's corner in texels, its
 *          extent a whole tile, cut where the level ends (a 1000-wide level's last tile is 104 wide). VK_NULL_HANDLE
 *          for @p memory unbinds the tile.
 */
[[nodiscard]] VkSparseImageMemoryBind MakeTileBind(const SparseImageLayout& layout, TileCoord tile, VkDeviceMemory memory,
                                                   VkDeviceSize memoryOffset) noexcept;

/// @brief   The bind of the whole mip tail to @p memory at @p memoryOffset, through the image's opaque range.
[[nodiscard]] VkSparseMemoryBind MakeMipTailBind(const SparseImageLayout& layout, VkDeviceMemory memory,
                                                 VkDeviceSize memoryOffset) noexcept;

/// @brief   One tile's binding, in one memory object: the page's offset in it, or nothing to unbind it.
struct TileBinding final
{
    TileCoord                   tile;
    std::optional<VkDeviceSize> memoryOffset;
};

/**
 * @brief   Every way @p bindings, all in one memory object of @p memoryBytes, breaks the rules of a tile's bind; empty
 *          when none. In the order of the bindings, one line each:
 *            * a level at or past mipLevels (VUID-VkSparseImageMemoryBindInfo-subresource-01722);
 *            * a level in the mip tail (it is bound as a whole, with MakeMipTailBind);
 *            * a tile outside its level (x or y at or past TilesInLevel);
 *            * a tile an earlier binding of the list already has: the list is one batch of BindSparse, and a batch
 *              must not bind a range more than once (vkQueueBindSparse);
 *            * a memoryOffset that is not a multiple of pageBytes (01105);
 *            * a page that does not fit in the memory: memoryOffset + pageBytes above memoryBytes;
 *            * unless @p aliasingEnabled (the sparseResidencyAliased feature, and the image made with
 *              VK_IMAGE_CREATE_SPARSE_ALIASED_BIT), a memoryOffset an earlier binding of another tile already has
 *              (01104 forbids that for other resources; for tiles of one image it is the engine's rule).
 *          An unbinding (no memoryOffset) is checked for its tile, and for a tile listed twice.
 */
[[nodiscard]] std::vector<std::string> ValidateTileBindings(const SparseImageLayout& layout,
                                                            std::span<const TileBinding> bindings, VkDeviceSize memoryBytes,
                                                            bool aliasingEnabled);

/**
 * @brief   vkQueueBindSparse of @p tiles and @p mipTail to @p image, on the device's queue, in one batch, and a fence
 *          waited for, so the binds are done when it returns.
 * @return  FeatureUnsupported when the queue's family cannot bind sparse memory (VK_QUEUE_SPARSE_BINDING_BIT);
 *          Timeout when the fence is not signalled after 5 seconds (the queue is then waited for, so the fence is
 *          never destroyed in use); the Vulkan error otherwise. Nothing to bind is no call, and success.
 */
[[nodiscard]] Core::Result<void> BindSparse(const Devices::Device& device, VkImage image, std::span<const VkSparseImageMemoryBind> tiles,
                                      std::span<const VkSparseMemoryBind> mipTail);

} // namespace FRG::GpuMemory