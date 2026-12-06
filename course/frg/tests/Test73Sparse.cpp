/**
 * @file    Test73Sparse.cpp
 * @brief   Lesson 73. A sparse image's tiles, their binds, the rules of a bind, and binds on the GPU.
 */
#include "GpuKit.hpp"
#include "RawCompute.hpp"
#include "Test73Spirv.hpp"
#include "TestSupport.hpp"
#include <Resources/Image.hpp>
#include <Resources/ImageView.hpp>
#include <GpuMemory/Sparse.hpp>

#include <algorithm>
#include <cstring>
#include <span>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;

TEST_SUITE("L73")
{

namespace
{
/// The course's GPU's 1000 x 600 R8G8B8A8_UNORM image of 10 levels (Lesson 73, Step 3): 128 x 128 tiles of 64 KiB,
/// no mip tail, 63 tiles.
SparseImageLayout Measured()
{
    SparseImageLayout l;
    l.extent = {1000u, 600u};
    l.mipLevels = 10u;
    l.tile = {128u, 128u};
    l.pageBytes = 65536u;
    l.totalBytes = 63u * 65536u;
    l.mipTailFirstLevel = 10u;
    return l;
}

/// The same image as a GPU with a mip tail might report it: levels 3 to 9 in one tail of two pages, after the tiles.
SparseImageLayout Tailed()
{
    SparseImageLayout l = Measured();
    l.mipTailFirstLevel = 3u;
    l.mipTailBytes = 2u * 65536u;
    l.mipTailOffset = 56u * 65536u;
    l.totalBytes = 58u * 65536u;
    return l;
}

/// A thin image, 1024 x 16 of 11 levels, no tail: its height reaches 1 at level 4, its width only at level 10.
SparseImageLayout Thin()
{
    SparseImageLayout l = Measured();
    l.extent = {1024u, 16u};
    l.mipLevels = 11u;
    l.mipTailFirstLevel = 11u;
    return l;
}

/// The 1000 x 600 image in a format of 8 bytes a texel: tiles of 128 x 64 (Lesson 73, Step 2), not square.
SparseImageLayout Wide()
{
    SparseImageLayout l = Measured();
    l.tile = {128u, 64u};
    return l;
}

bool Is(VkExtent2D e, uint32_t w, uint32_t h) { return e.width == w && e.height == h; }

bool Mentions(const std::vector<std::string>& messages, const std::string& words)
{
    for (const std::string& m : messages)
        if (m.find(words) != std::string::npos) return true;
    return false;
}

/// The device features a sparse image needs, chained by the kit's tweak; static, so it outlives the build.
void SparseFeatures(DeviceBuilder& b)
{
    static VkPhysicalDeviceFeatures2 f{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
    f.features.sparseBinding = VK_TRUE;
    f.features.sparseResidencyImage2D = VK_TRUE;
    b.AddExtensionStruct(&f);
}

/// Whether this GPU can make the sparse image of these tests and bind it on queue family 0.
bool CanBindSparse()
{
    FRG::Test::Gpu gpu = FRG::Test::MakeGpu();
    VkPhysicalDeviceFeatures f;
    vkGetPhysicalDeviceFeatures(gpu.device.PhysicalHandle(), &f);
    uint32_t n = 0u;
    vkGetPhysicalDeviceQueueFamilyProperties(gpu.device.PhysicalHandle(), &n, nullptr);
    std::vector<VkQueueFamilyProperties> families(n);
    vkGetPhysicalDeviceQueueFamilyProperties(gpu.device.PhysicalHandle(), &n, families.data());
    const uint32_t family = gpu.device.GraphicsQueue().FamilyIndex();
    return f.sparseBinding && f.sparseResidencyImage2D && family < n && (families[family].queueFlags & VK_QUEUE_SPARSE_BINDING_BIT);
}

/// A sparse 1000 x 600 image of 10 levels, sampled and copied to and from.
VkImage MakeSparseImage(const Device& device, VkFormat format = VK_FORMAT_R8G8B8A8_UNORM)
{
    VkImageCreateInfo ci{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    ci.flags = VK_IMAGE_CREATE_SPARSE_BINDING_BIT | VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT;
    ci.imageType = VK_IMAGE_TYPE_2D;
    ci.format = format;
    ci.extent = {1000u, 600u, 1u};
    ci.mipLevels = 10u;
    ci.arrayLayers = 1u;
    ci.samples = VK_SAMPLE_COUNT_1_BIT;
    ci.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    VkImage image = VK_NULL_HANDLE;
    REQUIRE(vkCreateImage(device.Handle(), &ci, nullptr, &image) == VK_SUCCESS);
    return image;
}

/// The first level of @p image's mip tail, as the device reports it for the colour aspect: asked here, not through
/// QuerySparseLayout, so that the code under test does not decide whether a test runs. 0 when the device reports none.
uint32_t DeviceTailFirstLevel(const Device& device, VkImage image)
{
    uint32_t n = 0u;
    vkGetImageSparseMemoryRequirements(device.Handle(), image, &n, nullptr);
    std::vector<VkSparseImageMemoryRequirements> all(n);
    vkGetImageSparseMemoryRequirements(device.Handle(), image, &n, all.data());
    for (const VkSparseImageMemoryRequirements& r : all)
        if (r.formatProperties.aspectMask & VK_IMAGE_ASPECT_COLOR_BIT) return r.imageMipTailFirstLod;
    return 0u;
}
} // namespace

FRG_TEST("Level 0 of 1000 x 600 is 8 x 5 tiles, each level from its own extent",
         "A tile that is not counted is never bound, and its part of the image reads as whatever the GPU gives: 1000 "
         "over 128 is 7.8, so the last column of tiles is part full and still a tile.",
         "MipExtent of the level, then each side over the tile, rounded up.")
{
    CHECK(Is(TilesInLevel(Measured(), 0u), 8u, 5u));
    CHECK(Is(TilesInLevel(Measured(), 1u), 4u, 3u));   // 500 x 300
    CHECK(Is(TilesInLevel(Measured(), 2u), 2u, 2u));   // 250 x 150
}

FRG_TEST("A level smaller than a tile is still one tile",
         "With no mip tail, as on the course's GPU, every level down to 1 x 1 has a tile of its own, a page each; a thin "
         "image's short side stops at 1 texel, not 0.",
         "Rounding up never gives 0 for a level that exists, and MipExtent never halves below 1.")
{
    CHECK(Is(TilesInLevel(Measured(), 3u), 1u, 1u));   // 125 x 75
    CHECK(Is(TilesInLevel(Measured(), 9u), 1u, 1u));   // 1 x 1
    CHECK(Is(TilesInLevel(Thin(), 5u), 1u, 1u));       // 32 x 1, not 32 x 0
    CHECK(Is(TilesInLevel(Thin(), 10u), 1u, 1u));      // 1 x 1
}

FRG_TEST("A level in the mip tail, or past the last, has no tiles of its own",
         "The tail is bound as one block through the opaque range; counting its levels as tiles binds memory where the "
         "device expects none.",
         "IsInMipTail: at or past mipTailFirstLevel and below mipLevels. TilesInLevel gives {0, 0} for those, and for a "
         "level that does not exist.")
{
    CHECK_FALSE(IsInMipTail(Tailed(), 2u));
    CHECK(IsInMipTail(Tailed(), 3u));
    CHECK(IsInMipTail(Tailed(), 9u));
    CHECK_FALSE(IsInMipTail(Tailed(), 10u));
    CHECK_FALSE(IsInMipTail(Measured(), 9u));
    CHECK(Is(TilesInLevel(Tailed(), 3u), 0u, 0u));
    CHECK(Is(TilesInLevel(Measured(), 10u), 0u, 0u));
}

FRG_TEST("TileCount counts the tiles of every level outside the tail",
         "Lesson 73 measured 63 tiles of 64 KiB, 4128768 bytes, for the whole image on the course's GPU: what binding "
         "all of it would cost.",
         "TilesInLevel of each level, across times down, added.")
{
    CHECK(TileCount(Measured()) == 63u);
    CHECK(TileCount(Tailed()) == 56u);   // 40 + 12 + 4
}

FRG_TEST("A tile's bind starts at its corner and covers a whole tile",
         "The offset is in texels, not tiles: tile (1, 2) starts at texel (128, 256). An offset that is not a tile's "
         "corner is VUID-VkSparseImageMemoryBind-offset-01107.",
         "Offset: x and y times the tile. Extent: the tile. The subresource: colour, the level, layer 0.")
{
    VkDeviceMemory memory = reinterpret_cast<VkDeviceMemory>(uintptr_t(0x1234));
    const VkSparseImageMemoryBind b = MakeTileBind(Measured(), {1u, 2u, 0u}, memory, 131072u);
    CHECK(b.offset.x == 128);
    CHECK(b.offset.y == 256);
    CHECK(b.offset.z == 0);
    CHECK(b.extent.width == 128u);
    CHECK(b.extent.height == 128u);
    CHECK(b.extent.depth == 1u);
    CHECK(b.subresource.aspectMask == VK_IMAGE_ASPECT_COLOR_BIT);
    CHECK(b.subresource.mipLevel == 0u);
    CHECK(b.subresource.arrayLayer == 0u);
    CHECK(b.memory == memory);
    CHECK(b.memoryOffset == 131072u);
    const VkSparseImageMemoryBind w = MakeTileBind(Wide(), {1u, 2u, 0u}, memory, 0u);   // tiles of 128 x 64
    CHECK(w.offset.x == 128);
    CHECK(w.offset.y == 128);
    CHECK(w.extent.height == 64u);
}

FRG_TEST("The last tile of a level is cut where the level ends",
         "Tile (7, 4) of a 1000 x 600 level covers 104 x 88 texels: an extent that reaches the level's edge, which "
         "VUID-VkSparseImageMemoryBind-extent-01108 allows; cut, so that the same region also serves as a copy, which "
         "must stay inside the image (VUID-vkCmdCopyBufferToImage-imageSubresource-07971).",
         "The extent is the tile, or what is left of the level from the tile's corner, whichever is smaller.")
{
    const VkSparseImageMemoryBind edge = MakeTileBind(Measured(), {7u, 4u, 0u}, VK_NULL_HANDLE, 0u);
    CHECK(edge.extent.width == 104u);
    CHECK(edge.extent.height == 88u);
    const VkSparseImageMemoryBind small = MakeTileBind(Measured(), {3u, 2u, 1u}, VK_NULL_HANDLE, 0u);   // level 1: 500 x 300
    CHECK(small.offset.x == 384);
    CHECK(small.extent.width == 116u);
    CHECK(small.extent.height == 44u);
    CHECK(small.subresource.mipLevel == 1u);
}

FRG_TEST("Binding to no memory unbinds the tile",
         "The specification: if memory is VK_NULL_HANDLE, the sparse image blocks are unbound, and memoryOffset is "
         "ignored. Lesson 73 measured a tile bound, then unbound, read as not resident.",
         "VK_NULL_HANDLE in, VK_NULL_HANDLE out, and a memoryOffset of 0.")
{
    const VkSparseImageMemoryBind b = MakeTileBind(Measured(), {0u, 0u, 0u}, VK_NULL_HANDLE, 65536u);
    CHECK(b.memory == VK_NULL_HANDLE);
    CHECK(b.memoryOffset == 0u);
}

FRG_TEST("The mip tail is bound whole, at its own offset",
         "The tail's levels share one block of the image's opaque range: one bind of mipTailBytes at mipTailOffset, or "
         "none of them is there.",
         "resourceOffset mipTailOffset, size mipTailBytes, the memory and its offset.")
{
    VkDeviceMemory memory = reinterpret_cast<VkDeviceMemory>(uintptr_t(0x1234));
    const VkSparseMemoryBind b = MakeMipTailBind(Tailed(), memory, 196608u);
    CHECK(b.resourceOffset == 56u * 65536u);
    CHECK(b.size == 2u * 65536u);
    CHECK(b.memory == memory);
    CHECK(b.memoryOffset == 196608u);
}

FRG_TEST("Correct bindings have no problem",
         "A check that complains about correct binds is turned off, and then it checks nothing.",
         "Distinct pages, inside the memory, tiles inside their levels, and an unbinding.")
{
    const std::vector<TileBinding> bindings = {
        {{1u, 0u, 0u}, std::nullopt}, {{0u, 0u, 0u}, 0u}, {{7u, 4u, 0u}, 65536u}, {{3u, 2u, 1u}, 131072u}};
    const std::vector<std::string> problems = ValidateTileBindings(Measured(), bindings, 3u * 65536u, false);
    CHECK_MESSAGE(problems.empty(), (problems.empty() ? "" : problems.front()));
}

FRG_TEST("A tile outside its level is reported",
         "Lesson 73 measured the validation layer 1.4.357 say nothing of tile (8, 0) of an 8-tile-wide level: the bind "
         "went through (VK_SUCCESS); what it covers was not measured.",
         "x or y at or past TilesInLevel of the tile's level; an unbinding is checked for its tile too.")
{
    const std::vector<TileBinding> bindings = {{{8u, 0u, 0u}, 0u}, {{0u, 3u, 1u}, 65536u}, {{0u, 5u, 0u}, std::nullopt}};
    const std::vector<std::string> problems = ValidateTileBindings(Measured(), bindings, 4u * 65536u, false);
    REQUIRE(problems.size() == 3u);
    CHECK(Mentions({problems[0]}, "tile (8, 0) of level 0"));
    CHECK(Mentions({problems[1]}, "tile (0, 3) of level 1"));
    CHECK(Mentions({problems[2]}, "tile (0, 5) of level 0"));
    CHECK(Mentions(problems, "outside the level"));
}

FRG_TEST("A level in the mip tail, or past the last level, is reported",
         "A tail level bound tile by tile is bound where the device expects the tail's block; a level past the last does "
         "not exist.",
         "Check the level first: then nothing else about that binding.")
{
    const std::vector<TileBinding> bindings = {{{0u, 0u, 3u}, 0u}, {{0u, 0u, 10u}, 65536u}};
    const std::vector<std::string> problems = ValidateTileBindings(Tailed(), bindings, 4u * 65536u, false);
    REQUIRE(problems.size() == 2u);
    CHECK(Mentions({problems[0]}, "mip tail"));
    CHECK(Mentions({problems[1]}, "10 levels"));
    CHECK(Mentions({problems[1]}, "01722"));
}

FRG_TEST("A memoryOffset that is not a multiple of the page is reported",
         "VUID-VkSparseImageMemoryBind-memory-01105 asks for the image's memory requirements, whose alignment is the "
         "page. Lesson 73 measured the validation layer 1.4.357 report an offset of 4096 (01105), but only when the bind is "
         "called and only where the layer is installed; this check comes before the bind, and names the tile.",
         "memoryOffset % pageBytes.")
{
    const std::vector<TileBinding> bindings = {{{0u, 0u, 0u}, 4096u}};
    const std::vector<std::string> problems = ValidateTileBindings(Measured(), bindings, 4u * 65536u, false);
    REQUIRE(problems.size() == 1u);
    CHECK(Mentions(problems, "01105"));
}

FRG_TEST("A page that does not fit in the memory is reported",
         "A page that starts inside the memory and runs past its end binds the tile to bytes that are not there; the "
         "validation layer reported only a page that starts at the end (VkSparseMemoryBind's 01101, which it applied "
         "to a tile's bind).",
         "memoryOffset + pageBytes must not be above the memory's size; mind the subtraction that could wrap.")
{
    const VkDeviceSize memory = 2u * 65536u;
    const std::vector<TileBinding> fits = {{{0u, 0u, 0u}, 65536u}};
    CHECK(ValidateTileBindings(Measured(), fits, memory, false).empty());
    const std::vector<TileBinding> past = {{{0u, 0u, 0u}, 131072u}};
    CHECK(Mentions(ValidateTileBindings(Measured(), past, memory, false), "does not fit"));
    const std::vector<TileBinding> short1 = {{{0u, 0u, 0u}, 65536u}};
    CHECK(Mentions(ValidateTileBindings(Measured(), short1, memory - 1u, false), "does not fit"));
    const std::vector<TileBinding> far = {{{0u, 0u, 0u}, 0xFFFFFFFFFFFF0000ull}};   // plus a page wraps to 0
    CHECK(Mentions(ValidateTileBindings(Measured(), far, memory, false), "does not fit"));
}

FRG_TEST("Two tiles on one page are reported, unless aliasing is enabled",
         "Two tiles of one image on one page are data consistent only with the sparseResidencyAliased feature and an "
         "image made with VK_IMAGE_CREATE_SPARSE_ALIASED_BIT; the engine counts them a mistake otherwise (for other "
         "resources, VUID-VkSparseImageMemoryBind-memory-01104 forbids it without the feature). Lesson 73 measured the "
         "validation layer 1.4.357 say nothing, and the two tiles read the same texels: a write to one shows in the other.",
         "Each binding against the earlier ones of other tiles in the list, by memoryOffset, when aliasingEnabled is "
         "false.")
{
    const std::vector<TileBinding> bindings = {{{1u, 0u, 0u}, 0u}, {{2u, 0u, 0u}, 0u}};
    const std::vector<std::string> problems = ValidateTileBindings(Measured(), bindings, 65536u, false);
    REQUIRE(problems.size() == 1u);
    CHECK(Mentions(problems, "tile (2, 0) of level 0"));
    CHECK(Mentions(problems, "tile (1, 0) of level 0's too"));
    CHECK(ValidateTileBindings(Measured(), bindings, 65536u, true).empty());
}

FRG_TEST("A tile listed twice in one batch is reported",
         "BindSparse binds the whole list in one batch, and vkQueueBindSparse's specification says that within a batch, "
         "a given range of a resource must not be bound more than once. Lesson 73 measured a tile bound twice in one "
         "batch: the validation layer 1.4.357 said nothing.",
         "Each binding against the earlier ones of the list, by tile, unbindings too, aliasing or not. The same tile "
         "twice is that mistake, not two tiles on one page.")
{
    const std::vector<TileBinding> twice = {{{0u, 0u, 0u}, 0u}, {{0u, 0u, 0u}, 0u}};
    const std::vector<std::string> same = ValidateTileBindings(Measured(), twice, 2u * 65536u, false);
    REQUIRE_MESSAGE(same.size() == 1u, (same.empty() ? "no problem reported" : same.back()));
    CHECK(Mentions(same, "tile (0, 0) of level 0: listed more than once"));
    const std::vector<TileBinding> rebound = {{{0u, 0u, 0u}, 0u}, {{0u, 0u, 0u}, 65536u}};
    CHECK(Mentions(ValidateTileBindings(Measured(), rebound, 2u * 65536u, true), "more than once"));
    const std::vector<TileBinding> unbound = {{{0u, 0u, 0u}, 0u}, {{0u, 0u, 0u}, std::nullopt}};
    CHECK(Mentions(ValidateTileBindings(Measured(), unbound, 2u * 65536u, false), "more than once"));
    const std::vector<TileBinding> levels = {{{0u, 0u, 0u}, 0u}, {{0u, 0u, 1u}, 65536u}};   // two tiles: two levels
    CHECK(ValidateTileBindings(Measured(), levels, 2u * 65536u, false).empty());
}

FRG_TEST("QuerySparseLayout reports the device's tiles and memory",
         "Every number of the tiles comes from the device: a layout made up by hand is right on one GPU at most.",
         "vkGetImageMemoryRequirements for the page and the size; vkGetImageSparseMemoryRequirements, the colour aspect, "
         "for the tile and the tail.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(CanBindSparse(), "the GPU cannot bind sparse 2D images on its queue");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit(SparseFeatures);
        const VkImage image = MakeSparseImage(kit->gpu.device);
        Result<SparseImageLayout> l = QuerySparseLayout(kit->gpu.device, image, {1000u, 600u}, 10u);
        REQUIRE_MESSAGE(l, (l ? "" : l.GetError().Detail()));
        CHECK(Is(l->extent, 1000u, 600u));
        CHECK(l->mipLevels == 10u);
        CHECK(l->tile.width > 0u);
        CHECK(l->tile.height > 0u);
        CHECK(l->pageBytes > 0u);
        CHECK(l->memoryTypeBits != 0u);
        CHECK(l->mipTailFirstLevel <= 10u);
        CHECK(l->totalBytes >= TileCount(*l) * l->pageBytes + l->mipTailBytes);
        // A format whose tile is not square, where available: the tile is the device's granularity, width first.
        uint32_t n = 0u;
        vkGetPhysicalDeviceSparseImageFormatProperties(kit->gpu.device.PhysicalHandle(), VK_FORMAT_R16G16B16A16_SFLOAT, VK_IMAGE_TYPE_2D,
                                                       VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_TILING_OPTIMAL, &n, nullptr);
        if (n > 0u)
        {
            std::vector<VkSparseImageFormatProperties> props(n);
            vkGetPhysicalDeviceSparseImageFormatProperties(kit->gpu.device.PhysicalHandle(), VK_FORMAT_R16G16B16A16_SFLOAT, VK_IMAGE_TYPE_2D,
                                                           VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_USAGE_SAMPLED_BIT, VK_IMAGE_TILING_OPTIMAL, &n, props.data());
            const VkImage wide = MakeSparseImage(kit->gpu.device, VK_FORMAT_R16G16B16A16_SFLOAT);
            Result<SparseImageLayout> w = QuerySparseLayout(kit->gpu.device, wide, {1000u, 600u}, 10u);
            REQUIRE_MESSAGE(w, (w ? "" : w.GetError().Detail()));
            CHECK(w->tile.width == props[0].imageGranularity.width);
            CHECK(w->tile.height == props[0].imageGranularity.height);
            vkDestroyImage(kit->gpu.device.Handle(), wide, nullptr);
        }
        MESSAGE("tile " << l->tile.width << " x " << l->tile.height << ", page " << l->pageBytes << " bytes, " << TileCount(*l)
                        << " tiles, mip tail from level " << l->mipTailFirstLevel);
        vkDestroyImage(kit->gpu.device.Handle(), image, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Bound tiles hold what is copied into them, the cut edge tile too",
         "The binds are what makes the texels real: two tiles bound, filled by a copy, and copied out again, with the "
         "validation layer watching.",
         "QuerySparseLayout; memory of two pages; MakeTileBind of (0, 0) and of the last tile; ValidateTileBindings; "
         "BindSparse; then copies in and out of those two tiles only.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(CanBindSparse(), "the GPU cannot bind sparse 2D images on its queue");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit(SparseFeatures);
        const VkDevice d = kit->gpu.device.Handle();
        const VkImage image = MakeSparseImage(kit->gpu.device);
        const bool levelZeroTiled = DeviceTailFirstLevel(kit->gpu.device, image) >= 1u;
        if (!levelZeroTiled) vkDestroyImage(d, image, nullptr);
        FRG_REQUIRE_GPU_SUPPORT(levelZeroTiled, "the GPU puts level 0 of this image in the mip tail: it has no tile to bind");
        Result<SparseImageLayout> l = QuerySparseLayout(kit->gpu.device, image, {1000u, 600u}, 10u);
        REQUIRE_MESSAGE(l, (l ? "" : l.GetError().Detail()));
        const VkExtent2D tiles = TilesInLevel(*l, 0u);
        REQUIRE_MESSAGE((tiles.width > 0u && tiles.height > 0u), "TilesInLevel gives level 0 no tiles");
        const TileCoord first{0u, 0u, 0u}, last{tiles.width - 1u, tiles.height - 1u, 0u};
        uint32_t type = 0u;
        while (type < 32u && !((l->memoryTypeBits >> type) & 1u)) ++type;
        REQUIRE_MESSAGE(type < 32u, "QuerySparseLayout's memoryTypeBits allows no memory type");
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = 2u * l->pageBytes;
        ai.memoryTypeIndex = type;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        REQUIRE(vkAllocateMemory(d, &ai, nullptr, &memory) == VK_SUCCESS);
        const std::vector<TileBinding> plan = {{first, 0u}, {last, l->pageBytes}};
        const std::vector<std::string> problems = ValidateTileBindings(*l, plan, ai.allocationSize, false);
        CHECK_MESSAGE(problems.empty(), (problems.empty() ? "" : problems.front()));
        const VkSparseImageMemoryBind binds[2] = {MakeTileBind(*l, first, memory, 0u), MakeTileBind(*l, last, memory, l->pageBytes)};
        Result<void> bound = BindSparse(kit->gpu.device, image, binds, {});
        REQUIRE_MESSAGE(bound, (bound ? "" : bound.GetError().Detail()));
        VkDeviceSize bytes = 0u;
        for (const VkSparseImageMemoryBind& b : binds) bytes += VkDeviceSize(b.extent.width) * b.extent.height * 4u;
        Buffer in = FRG::Test::MakeBuffer(*kit, bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
        Buffer out = FRG::Test::MakeBuffer(*kit, bytes, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        std::vector<uint32_t> words(bytes / 4u);
        for (size_t i = 0; i < words.size(); ++i) words[i] = uint32_t(i * 2654435761u);
        std::memcpy(in.MappedData(), words.data(), bytes);
        std::memset(out.MappedData(), 0, bytes);
        std::vector<VkBufferImageCopy> regions;
        VkDeviceSize at = 0u;
        for (const VkSparseImageMemoryBind& b : binds)
        {
            VkBufferImageCopy c{};
            c.bufferOffset = at;
            c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
            c.imageOffset = b.offset;
            c.imageExtent = b.extent;
            regions.push_back(c);
            at += VkDeviceSize(b.extent.width) * b.extent.height * 4u;
        }
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(cb, in.Handle(), image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, uint32_t(regions.size()), regions.data());
            TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            vkCmdCopyImageToBuffer(cb, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.Handle(), uint32_t(regions.size()), regions.data());
            RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        });
        CHECK_MESSAGE(std::memcmp(out.MappedData(), words.data(), bytes) == 0, "the two bound tiles did not give back what was copied in");
        vkDeviceWaitIdle(d);
        vkDestroyImage(d, image, nullptr);
        vkFreeMemory(d, memory, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A shader finds the bound tiles resident, and the rest not, until they are unbound",
         "Copies cannot tell a bound tile from one that is not: Lesson 73 measured a copy into a tile with no memory "
         "come back. The shader's residency code can, so it is what shows which tiles the binds really bound.",
         "Bind tile (0, 0) and the last tile of level 0, (7, 4) on the course's GPU, and tile (1, 1) of level 1; a "
         "shader reads each tile's centre with sparseTexelFetchARB; then unbind tile (0, 0) and read again.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(CanBindSparse(), "the GPU cannot bind sparse 2D images on its queue");
    {
        FRG::Test::Gpu probe = FRG::Test::MakeGpu();
        VkPhysicalDeviceFeatures f;
        vkGetPhysicalDeviceFeatures(probe.device.PhysicalHandle(), &f);
        FRG_REQUIRE_GPU_SUPPORT(f.shaderResourceResidency, "the GPU lacks shaderResourceResidency: no shader can ask");
    }
    const FRG::Test::ValidationWatch watch;
    {
        static VkPhysicalDeviceFeatures2 features{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        features.features.sparseBinding = VK_TRUE;
        features.features.sparseResidencyImage2D = VK_TRUE;
        features.features.shaderResourceResidency = VK_TRUE;
        auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.AddExtensionStruct(&features); });
        const VkDevice d = kit->gpu.device.Handle();
        const VkImage image = MakeSparseImage(kit->gpu.device);
        const bool levelsTiled = DeviceTailFirstLevel(kit->gpu.device, image) >= 2u;
        if (!levelsTiled) vkDestroyImage(d, image, nullptr);
        FRG_REQUIRE_GPU_SUPPORT(levelsTiled, "the GPU puts level 0 or 1 of this image in the mip tail: this test binds tiles of both");
        Result<SparseImageLayout> l = QuerySparseLayout(kit->gpu.device, image, {1000u, 600u}, 10u);
        REQUIRE_MESSAGE(l, (l ? "" : l.GetError().Detail()));
        uint32_t type = 0u;
        while (type < 32u && !((l->memoryTypeBits >> type) & 1u)) ++type;
        REQUIRE_MESSAGE(type < 32u, "QuerySparseLayout's memoryTypeBits allows no memory type");
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        ai.allocationSize = 3u * l->pageBytes;
        ai.memoryTypeIndex = type;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        REQUIRE(vkAllocateMemory(d, &ai, nullptr, &memory) == VK_SUCCESS);
        const VkExtent2D t0 = TilesInLevel(*l, 0u), t1 = TilesInLevel(*l, 1u);
        REQUIRE_MESSAGE((t0.width > 0u && t0.height > 0u && t1.width > 0u && t1.height > 0u), "TilesInLevel gives level 0 or 1 no tiles");
        // Tile (0, 0) and the last tile of level 0, (7, 4) on the course's GPU, and tile (1, 1) of level 1.
        const TileCoord bound[3] = {{0u, 0u, 0u}, {t0.width - 1u, t0.height - 1u, 0u}, {std::min(1u, t1.width - 1u), std::min(1u, t1.height - 1u), 1u}};
        const VkSparseImageMemoryBind binds[3] = {MakeTileBind(*l, bound[0], memory, 0u), MakeTileBind(*l, bound[1], memory, l->pageBytes),
                                                  MakeTileBind(*l, bound[2], memory, 2u * l->pageBytes)};
        Result<void> b1 = BindSparse(kit->gpu.device, image, binds, {});
        REQUIRE_MESSAGE(b1, (b1 ? "" : b1.GetError().Detail()));
        // Every tile of level 0 and of level 1, each probed at its centre (clamped into the level).
        std::vector<int32_t> at;
        std::vector<TileCoord> probed;
        for (uint32_t level = 0; level < 2u; ++level)
        {
            const VkExtent2D t = TilesInLevel(*l, level);
            const VkExtent3D e = MipExtent({1000u, 600u, 1u}, level);
            for (uint32_t y = 0; y < t.height; ++y)
                for (uint32_t x = 0; x < t.width; ++x)
                {
                    at.insert(at.end(), {int32_t(std::min(x * l->tile.width + l->tile.width / 2u, e.width - 1u)),
                                         int32_t(std::min(y * l->tile.height + l->tile.height / 2u, e.height - 1u)), int32_t(level), 0});
                    probed.push_back({x, y, level});
                }
        }
        auto IndexOf = [&](const TileCoord& t) {
            for (size_t k = 0; k < probed.size(); ++k)
                if (probed[k].x == t.x && probed[k].y == t.y && probed[k].level == t.level) return k;
            return probed.size();
        };
        const size_t firstAt = IndexOf(bound[0]), lastAt = IndexOf(bound[1]);
        REQUIRE_MESSAGE((firstAt < probed.size() && lastAt < probed.size()), "TilesInLevel does not cover the bound tiles of level 0");
        Buffer probes = FRG::Test::MakeBuffer(*kit, at.size() * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostVisible);
        Buffer out = FRG::Test::MakeBuffer(*kit, probed.size() * 4u, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, MemoryUsage::HostCached);
        std::memcpy(probes.MappedData(), at.data(), at.size() * 4u);
        VkImageViewCreateInfo vi{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        vi.image = image;
        vi.viewType = VK_IMAGE_VIEW_TYPE_2D;
        vi.format = VK_FORMAT_R8G8B8A8_UNORM;
        vi.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 10u, 0u, 1u};
        VkImageView view = VK_NULL_HANDLE;
        REQUIRE(vkCreateImageView(d, &vi, nullptr, &view) == VK_SUCCESS);
        VkSamplerCreateInfo si{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        si.maxLod = 10.0f;
        VkSampler sampler = VK_NULL_HANDLE;
        REQUIRE(vkCreateSampler(d, &si, nullptr, &sampler) == VK_SUCCESS);
        const VkDescriptorSetLayoutBinding bindings[3] = {
            {0u, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
            {1u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
            {2u, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
        VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        li.bindingCount = 3u;
        li.pBindings = bindings;
        VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
        REQUIRE(vkCreateDescriptorSetLayout(d, &li, nullptr, &setLayout) == VK_SUCCESS);
        const VkDescriptorPoolSize sizes[2] = {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1u}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2u}};
        VkDescriptorPoolCreateInfo pi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        pi.maxSets = 1u;
        pi.poolSizeCount = 2u;
        pi.pPoolSizes = sizes;
        VkDescriptorPool pool = VK_NULL_HANDLE;
        REQUIRE(vkCreateDescriptorPool(d, &pi, nullptr, &pool) == VK_SUCCESS);
        VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        dai.descriptorPool = pool;
        dai.descriptorSetCount = 1u;
        dai.pSetLayouts = &setLayout;
        VkDescriptorSet set = VK_NULL_HANDLE;
        REQUIRE(vkAllocateDescriptorSets(d, &dai, &set) == VK_SUCCESS);
        const VkDescriptorImageInfo ii{sampler, view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.dstSet = set;
        w.dstBinding = 0u;
        w.descriptorCount = 1u;
        w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        w.pImageInfo = &ii;
        vkUpdateDescriptorSets(d, 1u, &w, 0u, nullptr);
        FRG::Test::RawWriteBuffer(d, set, 1u, out.Handle());
        FRG::Test::RawWriteBuffer(d, set, 2u, probes.Handle());
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
        const FRG::Test::RawCompute probe(d, test73::k_resident_comp, setLayout);
        auto Resident = [&]() {
            std::memset(out.MappedData(), 0xFF, probed.size() * 4u);
            probe.Dispatch(*kit, set, uint32_t(probed.size()));
            std::vector<uint32_t> r(probed.size());
            std::memcpy(r.data(), out.MappedData(), r.size() * 4u);
            return r;
        };
        auto IsBound = [&](const TileCoord& t, size_t count) {
            for (size_t k = 0; k < count; ++k)
                if (bound[k].x == t.x && bound[k].y == t.y && bound[k].level == t.level) return true;
            return false;
        };
        const std::vector<uint32_t> first = Resident();
        uint32_t wrong = 0u;
        for (size_t k = 0; k < probed.size(); ++k) wrong += (first[k] == 1u) != IsBound(probed[k], 3u) ? 1u : 0u;
        CHECK_MESSAGE(wrong == 0u, wrong << " of " << probed.size() << " tiles of levels 0 and 1 were resident where not bound, or not where bound");
        const VkSparseImageMemoryBind unbind = MakeTileBind(*l, bound[0], VK_NULL_HANDLE, 0u);
        Result<void> b2 = BindSparse(kit->gpu.device, image, std::span(&unbind, 1u), {});
        REQUIRE_MESSAGE(b2, (b2 ? "" : b2.GetError().Detail()));
        const std::vector<uint32_t> second = Resident();
        CHECK_MESSAGE(second[firstAt] == 0u, "tile (0, 0), unbound, is still resident");
        CHECK_MESSAGE(second[lastAt] == 1u, "the last tile of level 0, still bound, is not resident");
        vkDeviceWaitIdle(d);
        vkDestroyDescriptorPool(d, pool, nullptr);
        vkDestroyDescriptorSetLayout(d, setLayout, nullptr);
        vkDestroySampler(d, sampler, nullptr);
        vkDestroyImageView(d, view, nullptr);
        vkDestroyImage(d, image, nullptr);
        vkFreeMemory(d, memory, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("BindSparse with nothing to bind does nothing, and succeeds",
         "A frame that changes no tile still calls it: no vkQueueBindSparse, and no error.",
         "Both lists empty: return success before anything else.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        CHECK(BindSparse(kit->gpu.device, VK_NULL_HANDLE, {}, {}));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
