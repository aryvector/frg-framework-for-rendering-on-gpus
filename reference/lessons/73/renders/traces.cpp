// Lesson 73's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 73 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py, each one
// change to the lesson's answer file (answer/src/GpuMemory/Sparse.cpp), which is linked first, so the answer's
// definitions are what runs.
// Steps 9 to 11 are arithmetic on layouts written by hand: no GPU. Steps 12 and 13 run on this machine's lavapipe
// (llvmpipe (LLVM 21.1.7, 256 bits)) with validation layer 1.4.357, through the engine's own Instance, Device and
// allocator. This GPU cannot bind sparse memory (renders/make.out), so those traces show the answers it gives: an
// ordinary image's sparse requirements, and a bind refused before any Vulkan call. One more messenger keeps the id of
// each error the layer reports and answers VK_TRUE, as the tests' StopReportedCalls (GpuDevice.hpp) does: a reported
// call stops and never reaches the driver. So every GPU trace here runs "in the tests".
#include <Core/Result.hpp>
#include <Devices/Device.hpp>
#include <Devices/Instance.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <GpuMemory/Sparse.hpp>
#include <Resources/Image.hpp>
#include <vulkan/vulkan.h>
#include "trace_support.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;

// ---- the layer's reports: the message id of each error, kept
static std::vector<std::string> g_reports;
static VKAPI_ATTR VkBool32 VKAPI_CALL Keep(VkDebugUtilsMessageSeverityFlagBitsEXT severity, VkDebugUtilsMessageTypeFlagsEXT,
                                           const VkDebugUtilsMessengerCallbackDataEXT* data, void*)
{
    if (!(severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)) return VK_FALSE;
    g_reports.push_back(std::string(data->pMessageIdName ? data->pMessageIdName : "") + " | " +
                        (data->pMessage ? data->pMessage : ""));
    std::printf("  report: %.900s\n", g_reports.back().c_str());
    return VK_TRUE;   // the tests' messenger: a reported call is stopped
}
static bool Reported(const std::string& part)
{
    return std::any_of(g_reports.begin(), g_reports.end(), [&](const std::string& r) { return r.find(part) != std::string::npos; });
}

struct Kit
{
    Instance instance;   // first: destroyed last
    Device   device;
    std::optional<MemoryAllocator> allocator;
    VkDebugUtilsMessengerEXT       keep{VK_NULL_HANDLE};
    ~Kit()
    {
        (void)device.WaitIdle();
        allocator.reset();
        const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance.Handle(), "vkDestroyDebugUtilsMessengerEXT"));
        if (keep && destroy) destroy(instance.Handle(), keep, nullptr);
    }
};
static std::unique_ptr<Kit> MakeKit()
{
    auto instance = InstanceBuilder().SetApplicationName("lesson 73 traces").SetValidation(true).Build();
    if (!instance) { std::printf("no instance: %s\n", instance.GetError().Detail().c_str()); std::exit(2); }
    auto device = DeviceBuilder().SetPresentRequired(false).Build(*instance);
    if (!device) { std::printf("no device: %s\n", device.GetError().Detail().c_str()); std::exit(2); }
    std::unique_ptr<Kit> kit(new Kit{std::move(instance).Value(), std::move(device).Value(), std::nullopt});
    kit->allocator.emplace(MemoryAllocator::Create(kit->device).Value());
    VkDebugUtilsMessengerCreateInfoEXT mi{};
    mi.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    mi.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    mi.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    mi.pfnUserCallback = Keep;
    const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
        vkGetInstanceProcAddr(kit->instance.Handle(), "vkCreateDebugUtilsMessengerEXT"));
    if (create) create(kit->instance.Handle(), &mi, nullptr, &kit->keep);
    g_reports.clear();
    return kit;
}

static bool Is(VkExtent2D e, uint32_t w, uint32_t h) { return e.width == w && e.height == h; }

// Step 9's image: 1000 x 600, 10 levels, tiles of 128 x 128, pages of 64 KiB, no tail.
static SparseImageLayout Image1000()
{
    SparseImageLayout l;
    l.extent = {1000u, 600u};
    l.mipLevels = 10u;
    l.tile = {128u, 128u};
    l.pageBytes = 65536u;
    l.mipTailFirstLevel = 10u;
    return l;
}
// The same image as a GPU with a mip tail might report it (the tests' Tailed()): levels 3 to 9 in a tail of two
// pages, at 56 pages into the image's opaque range.
static SparseImageLayout Tailed()
{
    SparseImageLayout l = Image1000();
    l.mipTailFirstLevel = 3u;
    l.mipTailBytes = 2u * 65536u;
    l.mipTailOffset = 56u * 65536u;
    return l;
}

// =====================================================================================================================
// Step 3: the tiles of each level of the 1000 x 600 image, by arithmetic (the page's table)
TRACE(byhand_step3)
{
    const SparseImageLayout image = Image1000();
    CHECK(Is(TilesInLevel(image, 0u), 8u, 5u));
    CHECK(Is(TilesInLevel(image, 1u), 4u, 3u));
    CHECK(Is(TilesInLevel(image, 2u), 2u, 2u));
    for (uint32_t level = 3u; level < 10u; ++level) CHECK(Is(TilesInLevel(image, level), 1u, 1u));
    CHECK(1000u - 7u * 128u == 104u && 600u - 4u * 128u == 88u);   // the last column and row
    CHECK(TileCount(image) == 63u);
    CHECK(63u * 65536u == 4128768u);
    CHECK(128u * 128u * 4u == 65536u && 256u * 256u * 1u == 65536u && 64u * 64u * 16u == 65536u);   // 64 KiB a tile
    CHECK(128u * 64u * 8u == 65536u && 256u * 128u * 2u == 65536u);
    CHECK(1000u % 128u != 0u);   // the width is not a multiple of the tile
    CHECK(16384ull * 16384ull * 4ull == 1024ull * 1024ull * 1024ull);   // Step 1: 1 GiB
    CHECK(1000u + 24u == 8u * 128u);   // Step 7: a whole tile at column 7 runs 24 texels past 1000
    CHECK(16384ull * 16384ull * 4ull / 65536ull == 16384ull);   // At work: 1 GiB is 16384 tiles of 64 KiB
}

// =====================================================================================================================
// Step 9: the tiles of each level
TRACE(step9)
{
    SparseImageLayout image;
    image.extent = {1000u, 600u};    // level 0, in texels
    image.mipLevels = 10u;
    image.tile = {128u, 128u};       // R8G8B8A8_UNORM's tile on the course's GPU (Step 2)
    image.pageBytes = 65536u;        // one tile's memory: 64 KiB
    image.mipTailFirstLevel = 10u;   // no mip tail: it would start past the last level
    VkExtent2D top = TilesInLevel(image, 0u);    // 8 x 5: 1000 x 600 texels, a part tile counted whole
    CHECK(Is(top, 8u, 5u));
    WRONG("rounded_down", Is(top, 7u, 4u));
    VkExtent2D next = TilesInLevel(image, 1u);   // 4 x 3: 500 x 300 texels
    CHECK(Is(next, 4u, 3u));
    VkExtent2D last = TilesInLevel(image, 9u);   // 1 x 1: 1 x 1 texel
    CHECK(Is(last, 1u, 1u));
    bool tail = IsInMipTail(image, 9u);          // false: this image has no tail
    CHECK(!tail);
    uint64_t pages = TileCount(image);           // 63: 40 + 12 + 4, and 1 for each of levels 3 to 9
    CHECK(pages == 63u && 40u + 12u + 4u + 7u == 63u);
}

// Step 9's table of further cases (the tests' Tailed and Thin layouts) and its By-hand answers
TRACE(byhand_step9)
{
    const SparseImageLayout tailed = Tailed();
    const bool t2 = IsInMipTail(tailed, 2u), t3 = IsInMipTail(tailed, 3u), t9 = IsInMipTail(tailed, 9u),
               t10 = IsInMipTail(tailed, 10u);
    CHECK(!t2 && t3 && t9 && !t10);
    WRONG("tail_first_level_not_counted", !t3);
    WRONG("tail_past_last_counted", t10);
    const VkExtent2D inTail = TilesInLevel(tailed, 3u);
    CHECK(Is(inTail, 0u, 0u));
    const uint64_t tailedPages = TileCount(tailed);
    CHECK(tailedPages == 56u);
    WRONG("tail_levels_counted", tailedPages == 63u);
    const VkExtent2D past = TilesInLevel(Image1000(), 10u);
    CHECK(Is(past, 0u, 0u));
    SparseImageLayout thin = Image1000();
    thin.extent = {1024u, 16u};
    thin.mipLevels = 11u;
    thin.mipTailFirstLevel = 11u;
    const VkExtent2D thin5 = TilesInLevel(thin, 5u), thin10 = TilesInLevel(thin, 10u);
    CHECK(Is(thin5, 1u, 1u) && Is(thin10, 1u, 1u));
    WRONG("no_floor", Is(thin5, 1u, 0u));
    // halving level 0's 5 rows, rounded down, gives 2; level 1 has 3
    CHECK(5u / 2u == 2u && TilesInLevel(Image1000(), 1u).height == 3u);
    // halved and rounded up, each level's counts are right for this image
    for (uint32_t level = 1u; level < 10u; ++level)
        CHECK((TilesInLevel(Image1000(), level - 1u).width + 1u) / 2u == TilesInLevel(Image1000(), level).width &&
              (TilesInLevel(Image1000(), level - 1u).height + 1u) / 2u == TilesInLevel(Image1000(), level).height);
    // a 257-wide level is 3 tiles; the next, 128 wide, is 1; 3 halved and rounded up is 2
    SparseImageLayout odd = Image1000();
    odd.extent = {257u, 128u};
    odd.mipLevels = 2u;
    odd.mipTailFirstLevel = 2u;
    CHECK(TilesInLevel(odd, 0u).width == 3u && TilesInLevel(odd, 1u).width == 1u && (3u + 1u) / 2u == 2u);
    SparseImageLayout flat = Image1000();
    flat.tile = {0u, 128u};
    CHECK(Is(TilesInLevel(flat, 0u), 0u, 0u));   // a tile of no width: {0, 0}, no division
}

// =====================================================================================================================
// Step 10: the binds
TRACE(step10)
{
    const SparseImageLayout image = Image1000();   //~
    VkDeviceMemory memory = reinterpret_cast<VkDeviceMemory>(uintptr_t(0x1234));   // made up: only copied
    VkSparseImageMemoryBind inner = MakeTileBind(image, {1u, 2u, 0u}, memory, 131072u);
        // subresource {COLOR, level 0, layer 0}; offset (128, 256, 0); extent 128 x 128 x 1;
        // memory, memoryOffset 131072
    CHECK(inner.subresource.aspectMask == VK_IMAGE_ASPECT_COLOR_BIT && inner.subresource.mipLevel == 0u &&
          inner.subresource.arrayLayer == 0u);
    CHECK(inner.offset.x == 128 && inner.offset.y == 256 && inner.offset.z == 0);
    CHECK(inner.extent.width == 128u && inner.extent.height == 128u && inner.extent.depth == 1u);
    CHECK(inner.memory == memory && inner.memoryOffset == 131072u);
    WRONG("offset_in_tiles", inner.offset.x == 1 && inner.offset.y == 2);
    VkSparseImageMemoryBind edge = MakeTileBind(image, {7u, 4u, 0u}, memory, 65536u);
        // offset (896, 512, 0); extent 104 x 88 x 1: what is left of the level from the corner
    CHECK(edge.offset.x == 896 && edge.offset.y == 512 && edge.offset.z == 0);
    CHECK(edge.extent.width == 104u && edge.extent.height == 88u && edge.extent.depth == 1u);
    CHECK(edge.memory == memory && edge.memoryOffset == 65536u);
    WRONG("edge_not_cut", edge.extent.width == 128u && edge.extent.height == 128u);
    VkSparseImageMemoryBind off = MakeTileBind(image, {0u, 0u, 0u}, VK_NULL_HANDLE, 65536u);
        // memory VK_NULL_HANDLE, memoryOffset 0: the bind that unbinds tile (0, 0)
    CHECK(off.memory == VK_NULL_HANDLE && off.memoryOffset == 0u);
    CHECK(off.offset.x == 0 && off.offset.y == 0 && off.extent.width == 128u && off.extent.height == 128u);
    WRONG("offset_kept_when_unbinding", off.memoryOffset == 65536u);
}

// Step 10's further cases (from the tests) and its By-hand answers
TRACE(byhand_step10)
{
    const SparseImageLayout image = Image1000();
    VkDeviceMemory memory = reinterpret_cast<VkDeviceMemory>(uintptr_t(0x1234));
    SparseImageLayout wide = Image1000();
    wide.tile = {128u, 64u};
    const VkSparseImageMemoryBind w = MakeTileBind(wide, {1u, 2u, 0u}, memory, 0u);
    CHECK(w.offset.x == 128 && w.offset.y == 128 && w.extent.width == 128u && w.extent.height == 64u);
    WRONG("y_from_width", w.offset.y == 256);
    const VkSparseImageMemoryBind small = MakeTileBind(image, {3u, 2u, 1u}, memory, 0u);
    CHECK(small.subresource.mipLevel == 1u && small.offset.x == 384 && small.offset.y == 256);
    CHECK(small.extent.width == 116u && small.extent.height == 44u);
    WRONG("edge_cut_by_level0", small.extent.width == 128u && small.extent.height == 128u);
    const VkSparseImageMemoryBind outside = MakeTileBind(image, {8u, 0u, 0u}, memory, 0u);
    CHECK(outside.offset.x == 1024 && outside.extent.width == 128u && outside.extent.height == 128u);
    WRONG("past_edge_no_extent", outside.extent.width == 0u);
    const VkSparseMemoryBind tail = MakeMipTailBind(Tailed(), memory, 196608u);
    CHECK(tail.resourceOffset == 3670016u && tail.resourceOffset == 56u * 65536u);
    CHECK(tail.size == 131072u && tail.memory == memory && tail.memoryOffset == 196608u && tail.flags == 0u);
    WRONG("tail_offset_0", tail.resourceOffset == 0u);
}

// =====================================================================================================================
// Step 11: the rules, checked before the bind
TRACE(step11)
{
    const SparseImageLayout image = Image1000();   //~
    std::vector<TileBinding> plan = {
        {{0u, 0u, 0u}, 0u},              // tile (0, 0) of level 0, on page 0
        {{8u, 0u, 0u}, 65536u},          // column 8: level 0 has columns 0 to 7
        {{2u, 0u, 0u}, 0u},              // page 0 again
        {{0u, 0u, 0u}, std::nullopt},    // tile (0, 0) again, to unbind it
    };
    std::vector<std::string> problems = ValidateTileBindings(image, plan, 2u * 65536u, false);
        // {"tile (8, 0) of level 0: outside the level, which is 8 x 5 tiles",
        //  "tile (2, 0) of level 0: memoryOffset 0 is tile (0, 0) of level 0's too, and aliasing is not
        //   enabled: the two are not data consistent",
        //  "tile (0, 0) of level 0: listed more than once, and one batch must not bind a range more than
        //   once (vkQueueBindSparse)"}
    CHECK(problems.size() == 3u);
    CHECK(problems.size() == 3u && problems[0] == "tile (8, 0) of level 0: outside the level, which is 8 x 5 tiles");
    CHECK(problems.size() == 3u && problems[1] == "tile (2, 0) of level 0: memoryOffset 0 is tile (0, 0) of level 0's too, "
                                                  "and aliasing is not enabled: the two are not data consistent");
    CHECK(problems.size() == 3u && problems[2] == "tile (0, 0) of level 0: listed more than once, and one batch must not "
                                                  "bind a range more than once (vkQueueBindSparse)");
    WRONG("unbinding_as_page0", problems.size() == 4u &&
          problems[3] == "tile (0, 0) of level 0: memoryOffset 0 is tile (2, 0) of level 0's too, and aliasing is not "
                         "enabled: the two are not data consistent");
    WRONG("aliasing_later_too", problems.size() == 4u &&
          problems[0] == "tile (0, 0) of level 0: memoryOffset 0 is tile (2, 0) of level 0's too, and aliasing is not "
                         "enabled: the two are not data consistent");
}

// Step 11's further cases (from the tests), its contract's words, and its By-hand answers
TRACE(byhand_step11)
{
    const SparseImageLayout image = Image1000();
    const auto V = [](const SparseImageLayout& l, std::vector<TileBinding> b, VkDeviceSize bytes, bool aliasing) {
        return ValidateTileBindings(l, b, bytes, aliasing);
    };
    // the level past the last, and a tail level: one line each, nothing more
    const std::vector<std::string> levels = V(Tailed(), {{{0u, 0u, 3u}, 0u}, {{0u, 0u, 10u}, 65536u}}, 4u * 65536u, false);
    CHECK(levels.size() == 2u);
    CHECK(levels.size() == 2u && levels[0] == "tile (0, 0) of level 3: level 3 is in the mip tail, which is bound as a whole "
                                              "(MakeMipTailBind)");
    CHECK(levels.size() == 2u && levels[1] == "tile (0, 0) of level 10: the image has 10 levels "
                                              "(VUID-VkSparseImageMemoryBindInfo-subresource-01722)");
    // an offset off the page
    const std::vector<std::string> odd = V(image, {{{0u, 0u, 0u}, 4096u}}, 4u * 65536u, false);
    CHECK(odd.size() == 1u && odd[0] == "tile (0, 0) of level 0: memoryOffset 4096 is not a multiple of the page, 65536 "
                                        "bytes (VUID-VkSparseImageMemoryBind-memory-01105)");
    // pages that fit and that do not
    CHECK(V(image, {{{0u, 0u, 0u}, 65536u}}, 131072u, false).empty());
    const std::vector<std::string> past = V(image, {{{0u, 0u, 0u}, 131072u}}, 131072u, false);
    CHECK(past.size() == 1u && past[0] == "tile (0, 0) of level 0: its page, at 131072, does not fit in 131072 bytes of memory");
    const std::vector<std::string> shortOne = V(image, {{{0u, 0u, 0u}, 65536u}}, 131071u, false);
    CHECK(shortOne.size() == 1u && shortOne[0].find("does not fit") != std::string::npos);
    const std::vector<std::string> far = V(image, {{{0u, 0u, 0u}, 0xFFFFFFFFFFFF0000ull}}, 131072u, false);
    CHECK(far.size() == 1u && far[0].find("does not fit") != std::string::npos);
    CHECK(0xFFFFFFFFFFFF0000ull + 65536ull == 0ull);   // the sum wraps to 0
    WRONG("sum_wraps", far.empty());
    // aliasing enabled: no line for two tiles on one page
    CHECK(V(image, {{{1u, 0u, 0u}, 0u}, {{2u, 0u, 0u}, 0u}}, 65536u, true).empty());
    // a tile twice at one offset: one line, the tile listed twice, not aliasing
    const std::vector<std::string> twice = V(image, {{{0u, 0u, 0u}, 0u}, {{0u, 0u, 0u}, 0u}}, 131072u, false);
    CHECK(twice.size() == 1u && twice[0].find("tile (0, 0) of level 0: listed more than once") == 0u);
    WRONG("tile_twice_as_aliasing", twice.size() == 2u);
    // a tile at two offsets, aliasing enabled: still listed more than once
    const std::vector<std::string> rebound = V(image, {{{0u, 0u, 0u}, 0u}, {{0u, 0u, 0u}, 65536u}}, 131072u, true);
    CHECK(rebound.size() == 1u && rebound[0].find("tile (0, 0) of level 0: listed more than once") == 0u);
    // tile (0, 0) of levels 0 and 1: two tiles
    CHECK(V(image, {{{0u, 0u, 0u}, 0u}, {{0u, 0u, 1u}, 65536u}}, 131072u, false).empty());
    // the tests' correct plan: an unbinding, distinct pages, the edge tile, a tile of level 1
    CHECK(V(image, {{{1u, 0u, 0u}, std::nullopt}, {{0u, 0u, 0u}, 0u}, {{7u, 4u, 0u}, 65536u}, {{3u, 2u, 1u}, 131072u}},
            3u * 65536u, false).empty());
}

// =====================================================================================================================
// Step 12: the device's layout. This GPU makes no sparse image, so the trace asks about an ordinary one.
TRACE(step12)
{
    auto kit = MakeKit();                                          //~
    [[maybe_unused]] const Device& device = kit->device;           //~
    [[maybe_unused]] MemoryAllocator& allocator = *kit->allocator; //~
    Result<Image> plain = ImageBuilder().SetExtent(1000u, 600u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                              .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT).SetMipLevels(10u).Build(device, allocator);
        // an ordinary image of 10 levels, with its memory: no sparse flags
    CHECK(plain.HasValue());
    Result<SparseImageLayout> layout = QuerySparseLayout(device, plain->Handle(), {1000u, 600u}, 10u);
        // an error: FeatureUnsupported, "the device reports no sparse memory requirements for the image's
        // colour aspect"
    CHECK(!layout.HasValue() && layout.GetError().Code() == ErrorCode::FeatureUnsupported &&
          layout.GetError().Detail() == "the device reports no sparse memory requirements for the image's colour aspect");
    CHECK(g_reports.empty());
    WRONG("any_aspect", !layout.HasValue() && layout.GetError().Code() == ErrorCode::FeatureUnsupported);
    WRONG("no_colour_other_code", !layout.HasValue() && layout.GetError().Code() == ErrorCode::InvalidArgument);
    uint32_t n = 7u;   //~
    vkGetImageSparseMemoryRequirements(device.Handle(), plain->Handle(), &n, nullptr);   //~
    CHECK(n == 0u);
}

// =====================================================================================================================
// Step 13: the bind. This GPU's queue family cannot bind sparse memory.
TRACE(step13)
{
    auto kit = MakeKit();                                          //~
    [[maybe_unused]] const Device& device = kit->device;           //~
    const SparseImageLayout image = Image1000();                   //~
    Result<void> nothing = BindSparse(device, VK_NULL_HANDLE, {}, {});   // success: nothing to bind
    CHECK(nothing.HasValue() && g_reports.empty());
    VkSparseImageMemoryBind tile = MakeTileBind(image, {0u, 0u, 0u}, VK_NULL_HANDLE, 0u);
    Result<void> refused = BindSparse(device, VK_NULL_HANDLE, std::span(&tile, 1u), {});
        // an error: FeatureUnsupported, "queue family 0 cannot bind sparse memory"
    CHECK(!refused.HasValue() && refused.GetError().Code() == ErrorCode::FeatureUnsupported &&
          refused.GetError().Detail() == "queue family 0 cannot bind sparse memory");
    CHECK(g_reports.empty());
    WRONG("family_not_asked", !refused.HasValue() && refused.GetError().Code() == ErrorCode::VulkanCallFailed &&
          refused.GetError().Detail().find("vkQueueBindSparse") != std::string::npos &&
          Reported("UNASSIGNED-GeneralParameterError-RequiredHandle | vkQueueBindSparse(): pBindInfo[0].pImageBinds[0].image is VK_NULL_HANDLE."));
    WRONG("nothing_still_binds", !nothing.HasValue() && nothing.GetError().Code() == ErrorCode::FeatureUnsupported &&
          nothing.GetError().Detail() == "queue family 0 cannot bind sparse memory");
}
