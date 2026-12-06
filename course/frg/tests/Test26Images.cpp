/**
 * @file    Test26Images.cpp
 * @brief   Lesson 26: images, samplers and layouts. The barrier masks each layout needs, checked exactly, then on the GPU
 *          with synchronization validation on, so that a barrier too narrow is an error and not a race that happens to
 *          work; the read-back barrier; images described, given their memory and views, wrapped and moved; one more
 *          Vulkan 1.0 feature; samplers described, checked against Vulkan's rules and against the device. The tests are
 *          in the order the lesson writes the code.
 */
#include "TestSupport.hpp"
#include "GpuCanvas.hpp"
#include "GpuKit.hpp"
#include "Test26Spirv.hpp"
#include <Commands/Command.hpp>
#include <Sync/Sync.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/DepthTarget.hpp>
#include <Resources/Image.hpp>
#include <Resources/Sampler.hpp>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;

namespace
{
bool Has(const std::vector<std::string>& messages, const char* text)
{
    return std::any_of(messages.begin(), messages.end(), [&](const std::string& m) { return m.find(text) != std::string::npos; });
}

constexpr VkPipelineStageFlags2 kShaders = VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT |
                                           VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
constexpr VkPipelineStageFlags2 kTests = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;

// One row of the barrier table: a layout, and the stage and access the lesson's table gives it.
struct Row
{
    const char* name;
    VkImageLayout layout;
    VkPipelineStageFlags2 stage;
    VkAccessFlags2 access;
};

// A raw image with its memory, made by hand: TransitionImage is tested before the engine's Image exists.
struct RawImage
{
    VkDevice device{VK_NULL_HANDLE};
    MemoryAllocator* allocator{nullptr};
    VkImage image{VK_NULL_HANDLE};
    Allocation memory;
    RawImage() = default;
    RawImage(const RawImage&) = delete;
    RawImage& operator=(const RawImage&) = delete;
    ~RawImage()
    {
        vkDestroyImage(device, image, nullptr);
        if (memory.IsValid()) allocator->Free(memory);
    }
};
void MakeRaw(FRG::Test::Kit& kit, RawImage& out, VkFormat format, VkImageUsageFlags usage, uint32_t side, uint32_t mips = 1u)
{
    out.device = kit.gpu.device.Handle();
    out.allocator = &*kit.allocator;
    VkImageCreateInfo ii{};
    ii.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO; ii.imageType = VK_IMAGE_TYPE_2D; ii.format = format; ii.extent = {side, side, 1u};
    ii.mipLevels = mips; ii.arrayLayers = 1u; ii.samples = VK_SAMPLE_COUNT_1_BIT; ii.tiling = VK_IMAGE_TILING_OPTIMAL; ii.usage = usage;
    REQUIRE(vkCreateImage(out.device, &ii, nullptr, &out.image) == VK_SUCCESS);
    VkMemoryRequirements req{};
    vkGetImageMemoryRequirements(out.device, out.image, &req);
    auto a = kit.allocator->Allocate(req.size, req.alignment, req.memoryTypeBits, MemoryUsage::DeviceLocal);
    REQUIRE(a);
    out.memory = *a;
    REQUIRE(vkBindImageMemory(out.device, out.image, out.memory.memory, out.memory.offset) == VK_SUCCESS);
}
// The read-back barrier, by hand (Step 6): RecordHostReadBarrier comes later in the lesson than TransitionImage's test.
void HostReadBarrierByHand(VkCommandBuffer cb)
{
    VkMemoryBarrier2 m{};
    m.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2;
    m.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT; m.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
    m.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT; m.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
    VkDependencyInfo d{};
    d.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO; d.memoryBarrierCount = 1u; d.pMemoryBarriers = &m;
    vkCmdPipelineBarrier2(cb, &d);
}
VkBufferImageCopy Region(uint32_t side, uint32_t level = 0u, uint32_t layer = 0u, VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT)
{
    VkBufferImageCopy r{};
    r.imageSubresource = {aspect, level, layer, 1u};
    r.imageExtent = {side, side, 1u};
    return r;
}
} // namespace

TEST_SUITE("L26")
{
// ------------------------------------------------------------------ mip chains and aspects

FRG_TEST("A mip chain covers the larger dimension",
         "Mip count is floor(log2(max(w, h))) + 1. Using the smaller dimension stops the chain early and leaves the longer "
         "axis unfiltered, which shows as aliasing along one direction only.",
         "1024 gives 11 levels, not 10. Count the 1 x 1 level.")
{
    CHECK(MipLevelCount(VkExtent2D{1024u, 1024u}) == 11u);
    CHECK(MipLevelCount(VkExtent2D{1024u, 256u}) == 11u);
    CHECK(MipLevelCount(VkExtent2D{256u, 1024u}) == 11u);
    CHECK(MipLevelCount(VkExtent2D{1920u, 1080u}) == 11u);
}

FRG_TEST("Non-power-of-two sizes round down",
         "A 1000-pixel image has the same chain length as a 512-pixel one: 1000, 500, 250, 125, 62, 31, 15, 7, 3, 1, each "
         "level half the one before, rounded down.",
         "floor, not ceil. 1000 gives 10 levels.")
{
    CHECK(MipLevelCount(VkExtent2D{1000u, 1000u}) == 10u);
    CHECK(MipLevelCount(VkExtent2D{1u, 1u}) == 1u);
    CHECK(MipLevelCount(VkExtent2D{2u, 1u}) == 2u);
    CHECK(MipLevelCount(VkExtent2D{3u, 1u}) == 2u);
}

FRG_TEST("The aspect mask follows from the format",
         "A depth format's image is used through its depth aspect, a combined format's through depth and stencil, a "
         "stencil-only one through stencil, any other through colour. The wrong one is reported by the validation layer at "
         "the barrier.",
         "Depth-only formats give DEPTH; D16_UNORM_S8_UINT, D24_UNORM_S8_UINT and D32_SFLOAT_S8_UINT both bits; S8_UINT "
         "STENCIL; everything else COLOR.")
{
    CHECK(AspectFromFormat(VK_FORMAT_R8G8B8A8_UNORM) == VK_IMAGE_ASPECT_COLOR_BIT);
    CHECK(AspectFromFormat(VK_FORMAT_R32_SFLOAT) == VK_IMAGE_ASPECT_COLOR_BIT);
    for (const VkFormat f : {VK_FORMAT_D16_UNORM, VK_FORMAT_X8_D24_UNORM_PACK32, VK_FORMAT_D32_SFLOAT})
        CHECK(AspectFromFormat(f) == VK_IMAGE_ASPECT_DEPTH_BIT);
    for (const VkFormat f : {VK_FORMAT_D16_UNORM_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_D32_SFLOAT_S8_UINT})
        CHECK(AspectFromFormat(f) == (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT));
    CHECK(AspectFromFormat(VK_FORMAT_S8_UINT) == VK_IMAGE_ASPECT_STENCIL_BIT);
}

// ------------------------------------------------------------------ the barrier table

FRG_TEST("The source half of a barrier is what the old layout was last used for",
         "Whatever used the image in its old layout must finish, and its writes be made available, before the layout "
         "changes. A read leaves nothing to make available: its access is NONE, its stage still waited for.",
         "The table in Image.hpp, row for row: stage and access exactly.")
{
    const Row rows[] = {
        {"UNDEFINED", VK_IMAGE_LAYOUT_UNDEFINED, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE},
        {"PREINITIALIZED", VK_IMAGE_LAYOUT_PREINITIALIZED, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE},
        {"COLOR_ATTACHMENT_OPTIMAL", VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT},
        {"DEPTH_ATTACHMENT_OPTIMAL", VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, kTests, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT},
        {"DEPTH_STENCIL_ATTACHMENT_OPTIMAL", VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, kTests, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT},
        {"SHADER_READ_ONLY_OPTIMAL", VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, kShaders, VK_ACCESS_2_NONE},
        {"DEPTH_READ_ONLY_OPTIMAL", VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL, kTests | kShaders, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT},
        {"DEPTH_STENCIL_READ_ONLY_OPTIMAL", VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL, kTests | kShaders, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT},
        {"TRANSFER_SRC_OPTIMAL", VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_NONE},
        {"TRANSFER_DST_OPTIMAL", VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT},
        {"PRESENT_SRC_KHR", VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_NONE},
        {"GENERAL", VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT},
    };
    for (const Row& r : rows)
    {
        const BarrierMasks m = ComputeBarrierMasks(r.layout, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        CHECK_MESSAGE(m.valid, r.name);
        CHECK_MESSAGE(m.srcStage == r.stage, r.name << ": source stage 0x" << std::hex << uint64_t(m.srcStage) << ", the table says 0x" << uint64_t(r.stage));
        CHECK_MESSAGE(m.srcAccess == r.access, r.name << ": source access 0x" << std::hex << uint64_t(m.srcAccess) << ", the table says 0x" << uint64_t(r.access));
    }
}

FRG_TEST("The destination half of a barrier is what the new layout is used for next",
         "Whatever uses the image in its new layout must wait for the transition, and see the writes made before it. A "
         "colour attachment is read as well as written (a load, a blend); presenting waits on a semaphore, not a barrier.",
         "The table in Image.hpp, row for row: stage and access exactly.")
{
    const Row rows[] = {
        {"COLOR_ATTACHMENT_OPTIMAL", VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
         VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT},
        {"DEPTH_ATTACHMENT_OPTIMAL", VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, kTests,
         VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT},
        {"DEPTH_STENCIL_ATTACHMENT_OPTIMAL", VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL, kTests,
         VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT},
        {"SHADER_READ_ONLY_OPTIMAL", VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, kShaders, VK_ACCESS_2_SHADER_READ_BIT},
        {"DEPTH_READ_ONLY_OPTIMAL", VK_IMAGE_LAYOUT_DEPTH_READ_ONLY_OPTIMAL, kTests | kShaders,
         VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_SHADER_READ_BIT},
        {"DEPTH_STENCIL_READ_ONLY_OPTIMAL", VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL, kTests | kShaders,
         VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_SHADER_READ_BIT},
        {"TRANSFER_SRC_OPTIMAL", VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_READ_BIT},
        {"TRANSFER_DST_OPTIMAL", VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT},
        {"PRESENT_SRC_KHR", VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_NONE},
        {"GENERAL", VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT},
    };
    for (const Row& r : rows)
    {
        const BarrierMasks m = ComputeBarrierMasks(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, r.layout);
        CHECK_MESSAGE(m.valid, r.name);
        CHECK_MESSAGE(m.dstStage == r.stage, r.name << ": destination stage 0x" << std::hex << uint64_t(m.dstStage) << ", the table says 0x" << uint64_t(r.stage));
        CHECK_MESSAGE(m.dstAccess == r.access, r.name << ": destination access 0x" << std::hex << uint64_t(m.dstAccess) << ", the table says 0x" << uint64_t(r.access));
    }
}

FRG_TEST("A new layout of UNDEFINED or PREINITIALIZED is refused",
         "UNDEFINED means \"the contents may be thrown away\": a place to start from, never one to go to. PREINITIALIZED is "
         "where a linear image the CPU filled starts; a layout transition into either is invalid "
         "(VUID-VkImageMemoryBarrier2-newLayout-01198), and UNDEFINED to UNDEFINED does nothing.",
         "valid false, and every mask left NONE: do not guess.")
{
    for (const VkImageLayout to : {VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_PREINITIALIZED})
    {
        const BarrierMasks m = ComputeBarrierMasks(VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, to);
        CHECK_FALSE(m.valid);
        CHECK((m.srcStage == VK_PIPELINE_STAGE_2_NONE && m.dstStage == VK_PIPELINE_STAGE_2_NONE && m.srcAccess == VK_ACCESS_2_NONE &&
               m.dstAccess == VK_ACCESS_2_NONE));
    }
}

FRG_TEST("A transition to the same layout is still valid",
         "With no layout change it is still a memory dependency: a compute pass's writes to a GENERAL image, made visible "
         "to the next pass's reads.",
         "Do not special-case it: the masks still matter.")
{
    const BarrierMasks m = ComputeBarrierMasks(VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_GENERAL);
    CHECK(m.valid);
    CHECK(m.srcAccess == VK_ACCESS_2_MEMORY_WRITE_BIT);
    CHECK(m.dstAccess == (VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT));
}

// ------------------------------------------------------------------ the barrier itself

FRG_TEST("MakeImageBarrier covers the whole image, with the table's masks",
         "Every mip level and array layer, through the aspect given, no queue-family transfer: a level left out stays in "
         "its old layout, and the first command that touches it is an error far from the barrier that forgot it.",
         "sType IMAGE_MEMORY_BARRIER_2; the masks from ComputeBarrierMasks; both families VK_QUEUE_FAMILY_IGNORED; "
         "{aspect, 0, VK_REMAINING_MIP_LEVELS, 0, VK_REMAINING_ARRAY_LAYERS}.")
{
    const auto image = reinterpret_cast<VkImage>(uintptr_t{0x42});
    const VkImageMemoryBarrier2 b = MakeImageBarrier(image, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                                                     VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    const BarrierMasks m = ComputeBarrierMasks(VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    CHECK(b.sType == VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2);
    CHECK(b.pNext == nullptr);
    CHECK((b.srcStageMask == m.srcStage && b.srcAccessMask == m.srcAccess && b.dstStageMask == m.dstStage && b.dstAccessMask == m.dstAccess));
    CHECK(b.oldLayout == VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
    CHECK(b.newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    CHECK(b.srcQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED);
    CHECK(b.dstQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED);
    CHECK(b.image == image);
    CHECK(b.subresourceRange.aspectMask == VK_IMAGE_ASPECT_DEPTH_BIT);
    CHECK(b.subresourceRange.baseMipLevel == 0u);
    CHECK(b.subresourceRange.levelCount == VK_REMAINING_MIP_LEVELS);
    CHECK(b.subresourceRange.baseArrayLayer == 0u);
    CHECK(b.subresourceRange.layerCount == VK_REMAINING_ARRAY_LAYERS);
    const VkImageMemoryBarrier2 refused = MakeImageBarrier(image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_UNDEFINED);
    CHECK((refused.srcStageMask == VK_PIPELINE_STAGE_2_NONE && refused.dstStageMask == VK_PIPELINE_STAGE_2_NONE &&
           refused.srcAccessMask == VK_ACCESS_2_NONE && refused.dstAccessMask == VK_ACCESS_2_NONE));
}

FRG_TEST("TransitionImage changes an image's layout as the GPU sees it, with no hazard under synchronization validation",
         "An upload's path: into TRANSFER_DST, a copy in, into TRANSFER_SRC, a copy out; a depth image cleared and used as "
         "an attachment; every level of a mip chain cleared. With synchronization validation on, a barrier that leaves "
         "out a stage or a write is a SYNC-HAZARD error, not a race that happens to work. A move to UNDEFINED records "
         "nothing.",
         "SYNC-HAZARD-WRITE-AFTER-WRITE: a source half missing the copy's stage or its write. READ-AFTER-WRITE: a destination "
         "half missing a read. A layout error naming a mip level: the range does not cover every level. An aspect error: "
         "the aspect given was not passed through.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed, and synchronization validation is part of it");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit({}, false, true);
        RawImage image;
        MakeRaw(*kit, image, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, 8u);
        std::vector<uint32_t> pixels(64u);
        for (uint32_t i = 0; i < 64u; ++i) pixels[i] = 0xFF000000u | (i * 0x030201u);
        Buffer up = FRG::Test::MakeBuffer(*kit, 256u, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::HostVisible);
        REQUIRE(up.Write(std::as_bytes(std::span(pixels))));
        const Buffer down = FRG::Test::MakeBuffer(*kit, 256u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        for (int round = 0; round < 2; ++round)                  // the second time from TRANSFER_SRC, as an image is reused
            FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
                TransitionImage(cb, image.image, VK_IMAGE_ASPECT_COLOR_BIT, round ? VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL : VK_IMAGE_LAYOUT_UNDEFINED,
                                VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                const VkBufferImageCopy r = Region(8u);
                vkCmdCopyBufferToImage(cb, up.Handle(), image.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &r);
                TransitionImage(cb, image.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
                vkCmdCopyImageToBuffer(cb, image.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, down.Handle(), 1u, &r);
                HostReadBarrierByHand(cb);
            });
        CHECK(FRG::Test::Words(down, 64u) == pixels);
        // A depth image, through the depth aspect: cleared, then loaded as an attachment.
        auto format = kit->gpu.device.FindSupportedDepthFormat();
        REQUIRE(format);
        RawImage depth;
        MakeRaw(*kit, depth, *format, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, 8u);
        VkImageViewCreateInfo vi{};
        vi.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO; vi.image = depth.image; vi.viewType = VK_IMAGE_VIEW_TYPE_2D; vi.format = *format;
        vi.subresourceRange = {VK_IMAGE_ASPECT_DEPTH_BIT, 0u, 1u, 0u, 1u};
        VkImageView view = VK_NULL_HANDLE;
        REQUIRE(vkCreateImageView(kit->gpu.device.Handle(), &vi, nullptr, &view) == VK_SUCCESS);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            TransitionImage(cb, depth.image, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            const VkClearDepthStencilValue one{1.f, 0u};
            const VkImageSubresourceRange range{VK_IMAGE_ASPECT_DEPTH_BIT, 0u, 1u, 0u, 1u};
            vkCmdClearDepthStencilImage(cb, depth.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &one, 1u, &range);
            TransitionImage(cb, depth.image, VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
            VkRenderingAttachmentInfo da{};
            da.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; da.imageView = view; da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
            da.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; da.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo ri{};
            ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = {{0, 0}, {8u, 8u}}; ri.layerCount = 1u; ri.pDepthAttachment = &da;
            vkCmdBeginRendering(cb, &ri);
            vkCmdEndRendering(cb);
        });
        vkDestroyImageView(kit->gpu.device.Handle(), view, nullptr);
        // Every level of a mip chain: 16, 8, 4, 2, 1. Clearing them all needs all of them in TRANSFER_DST.
        RawImage mips;
        MakeRaw(*kit, mips, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, 16u, 5u);
        const Buffer one = FRG::Test::MakeBuffer(*kit, 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            TransitionImage(cb, mips.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            const VkClearColorValue blue{{0.f, 0.f, 1.f, 1.f}};
            const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 5u, 0u, 1u};
            vkCmdClearColorImage(cb, mips.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &blue, 1u, &all);
            TransitionImage(cb, mips.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            const VkBufferImageCopy r = Region(1u, 4u);
            vkCmdCopyImageToBuffer(cb, mips.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, one.Handle(), 1u, &r);
            HostReadBarrierByHand(cb);
        });
        CHECK_MESSAGE(FRG::Test::Words(one, 1u)[0] == 0xFFFF0000u, "the 1 x 1 level does not hold the blue it was cleared to");
        // A move to UNDEFINED is a bug: asserted, and nothing recorded (a recorded one is a validation error).
        {
            FRG::Test::ExpectAssertions expect;
            FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
                TransitionImage(cb, image.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_UNDEFINED);
            });
            CHECK_MESSAGE(expect.Count() == 1, "a move to UNDEFINED was not asserted");
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A barrier on part of an image moves only the levels and layers it names",
         "A mip chain is made level by level: each level moves to TRANSFER_SRC once it is written, to be read from, while "
         "the next is still TRANSFER_DST. A barrier that moved the whole image instead would leave the layout of every other "
         "level wrong, and the next command on one of them an error.",
         "The range form takes the range as given, every field; the whole-image forms call it with {aspect, 0, "
         "VK_REMAINING_MIP_LEVELS, 0, VK_REMAINING_ARRAY_LAYERS}. A layout error naming level 0: the range was not used.")
{
    const auto handle = reinterpret_cast<VkImage>(uintptr_t{0x42});
    const VkImageSubresourceRange part{VK_IMAGE_ASPECT_COLOR_BIT, 2u, 1u, 3u, 2u};
    const VkImageMemoryBarrier2 b = MakeImageBarrier(handle, part, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    const BarrierMasks m = ComputeBarrierMasks(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    CHECK(b.sType == VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2);
    CHECK((b.srcStageMask == m.srcStage && b.srcAccessMask == m.srcAccess && b.dstStageMask == m.dstStage && b.dstAccessMask == m.dstAccess));
    CHECK(b.image == handle);
    CHECK((b.srcQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED && b.dstQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED));
    CHECK(b.subresourceRange.aspectMask == VK_IMAGE_ASPECT_COLOR_BIT);
    CHECK(b.subresourceRange.baseMipLevel == 2u);
    CHECK(b.subresourceRange.levelCount == 1u);
    CHECK(b.subresourceRange.baseArrayLayer == 3u);
    CHECK(b.subresourceRange.layerCount == 2u);
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed, and it is what sees a level in the wrong layout");
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit({}, false, true);
        // 16, 8, 4, 2, 1: levels 1 to 4 cleared, level 2 moved to TRANSFER_SRC alone; level 0, still in TRANSFER_DST, is
        // cleared after it.
        RawImage mips;
        MakeRaw(*kit, mips, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, 16u, 5u);
        const Buffer two = FRG::Test::MakeBuffer(*kit, 64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        const Buffer zero = FRG::Test::MakeBuffer(*kit, 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            TransitionImage(cb, mips.image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            const VkClearColorValue blue{{0.f, 0.f, 1.f, 1.f}};
            const VkImageSubresourceRange smaller{VK_IMAGE_ASPECT_COLOR_BIT, 1u, 4u, 0u, 1u};   // levels 1 to 4
            vkCmdClearColorImage(cb, mips.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &blue, 1u, &smaller);
            TransitionImage(cb, mips.image, VkImageSubresourceRange{VK_IMAGE_ASPECT_COLOR_BIT, 2u, 1u, 0u, 1u},
                            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            const VkBufferImageCopy r2 = Region(4u, 2u);
            vkCmdCopyImageToBuffer(cb, mips.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, two.Handle(), 1u, &r2);
            const VkClearColorValue green{{0.f, 1.f, 0.f, 1.f}};
            const VkImageSubresourceRange level0{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
            vkCmdClearColorImage(cb, mips.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &green, 1u, &level0);
            TransitionImage(cb, mips.image, level0, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            const VkBufferImageCopy r0 = Region(1u, 0u);
            vkCmdCopyImageToBuffer(cb, mips.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, zero.Handle(), 1u, &r0);
            HostReadBarrierByHand(cb);
        });
        CHECK_MESSAGE(FRG::Test::Words(two, 16u) == std::vector<uint32_t>(16u, 0xFFFF0000u), "level 2 does not hold its blue");
        CHECK_MESSAGE(FRG::Test::Words(zero, 1u)[0] == 0xFF00FF00u, "level 0 does not hold the green it was cleared to");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ reading back

FRG_TEST("MakeHostReadBarrier makes the GPU's writes available to the CPU",
         "A fence says the work has run, not that its writes have left the GPU's caches: a memory barrier to the HOST stage, "
         "with HOST_READ, does that (Lesson 16). It names the writes it is for.",
         "sType MEMORY_BARRIER_2; source the stage and access given; destination VK_PIPELINE_STAGE_2_HOST_BIT and "
         "VK_ACCESS_2_HOST_READ_BIT.")
{
    const VkMemoryBarrier2 b = MakeHostReadBarrier(VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    CHECK(b.sType == VK_STRUCTURE_TYPE_MEMORY_BARRIER_2);
    CHECK(b.pNext == nullptr);
    CHECK(b.srcStageMask == VK_PIPELINE_STAGE_2_TRANSFER_BIT);
    CHECK(b.srcAccessMask == VK_ACCESS_2_TRANSFER_WRITE_BIT);
    CHECK(b.dstStageMask == VK_PIPELINE_STAGE_2_HOST_BIT);
    CHECK(b.dstAccessMask == VK_ACCESS_2_HOST_READ_BIT);
    const VkMemoryBarrier2 c = MakeHostReadBarrier(VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    CHECK((c.srcStageMask == VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT && c.srcAccessMask == VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT));
}

FRG_TEST("A copy read back after RecordHostReadBarrier holds what the GPU wrote",
         "The whole round trip of a read-back: fill, barrier, fence, read. The course's GPU keeps its writes where the CPU "
         "sees them anyway, so this checks that the barrier is recorded validly and the bytes arrive; whether a GPU with "
         "caches of its own needs it cannot be measured here.",
         "A validation error at the barrier: its stages or accesses are not ones vkCmdPipelineBarrier2 takes.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit({}, false, true);
        const Buffer b = FRG::Test::MakeBuffer(*kit, 64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            vkCmdFillBuffer(cb, b.Handle(), 0u, 64u, 0x12345678u);
            RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        });
        const auto words = FRG::Test::Words(b, 16u);
        CHECK(std::all_of(words.begin(), words.end(), [](uint32_t w) { return w == 0x12345678u; }));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ describing an image and its view

FRG_TEST("Every image setter lands in the create-info; the format chooses the aspect",
         "Type, extent and depth, format, usage, mips, layers, samples, tiling, flags, initial layout, your structures - and "
         "a depth format gives a depth view without being told.",
         "One field per setter; SetFormat also sets aspect = AspectFromFormat(format).")
{
    VkImageFormatListCreateInfo formats{};
    formats.sType = VK_STRUCTURE_TYPE_IMAGE_FORMAT_LIST_CREATE_INFO;
    const auto b = ImageBuilder().SetType(VK_IMAGE_TYPE_3D).SetExtent(64u, 32u, 16u).SetFormat(VK_FORMAT_R16G16B16A16_SFLOAT)
        .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT).AddUsage(VK_IMAGE_USAGE_STORAGE_BIT).SetMipLevels(4u).SetArrayLayers(1u).SetSamples(VK_SAMPLE_COUNT_1_BIT)
        .SetTiling(VK_IMAGE_TILING_LINEAR).AddFlags(VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT).SetInitialLayout(VK_IMAGE_LAYOUT_PREINITIALIZED)
        .SetMemory(MemoryUsage::HostVisible).SetDebugName("volume").AddExtensionStruct(&formats);
    const VkImageCreateInfo i = MakeImageCreateInfo(b.Desc());
    CHECK(i.sType == VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO);
    CHECK(i.imageType == VK_IMAGE_TYPE_3D);
    CHECK((i.extent.width == 64u && i.extent.height == 32u && i.extent.depth == 16u));
    CHECK(i.format == VK_FORMAT_R16G16B16A16_SFLOAT);
    CHECK(i.usage == (VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT));
    CHECK(i.mipLevels == 4u);
    CHECK(i.arrayLayers == 1u);
    CHECK(i.samples == VK_SAMPLE_COUNT_1_BIT);
    CHECK(i.tiling == VK_IMAGE_TILING_LINEAR);
    CHECK(i.flags == VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT);
    CHECK(i.initialLayout == VK_IMAGE_LAYOUT_PREINITIALIZED);
    CHECK(i.pNext == &formats);
    CHECK(b.Desc().memory == MemoryUsage::HostVisible);
    CHECK(b.Desc().debugName == "volume");
    CHECK(MakeImageCreateInfo(ImageBuilder().SetArrayLayers(6u).SetSamples(VK_SAMPLE_COUNT_4_BIT).Desc()).arrayLayers == 6u);
    CHECK(MakeImageCreateInfo(ImageBuilder().SetSamples(VK_SAMPLE_COUNT_4_BIT).Desc()).samples == VK_SAMPLE_COUNT_4_BIT);
    CHECK(ImageBuilder().SetFormat(VK_FORMAT_D32_SFLOAT).Desc().aspect == VK_IMAGE_ASPECT_DEPTH_BIT);
    CHECK(ImageBuilder().SetFormat(VK_FORMAT_D32_SFLOAT).SetAspect(VK_IMAGE_ASPECT_COLOR_BIT).Desc().aspect == VK_IMAGE_ASPECT_COLOR_BIT);
    CHECK(ImageBuilder().SetExtent(1024u, 256u).SetFullMipChain().Desc().mipLevels == 11u);
    CHECK(ImageBuilder().AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT).AddFlags(VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT).AddFlags(VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT)
              .Desc().flags == (VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT | VK_IMAGE_CREATE_MUTABLE_FORMAT_BIT));
}

FRG_TEST("Images share across queue families as buffers do; zero sizes are bugs",
         "Two or more families: CONCURRENT with the list. An extent, mip count or layer count of 0, or a family named twice, "
         "is the program's mistake.",
         "As MakeBufferCreateInfo; FRG_ASSERT in the setters, keeping what was there: an 8 x 8 extent stays 8 x 8.")
{
    const ImageDesc two = ImageBuilder().SetExtent(8u, 8u).AddQueueFamily(0u).AddQueueFamily(1u).Desc();   // kept: the info points into it
    const auto shared = MakeImageCreateInfo(two);
    CHECK(shared.sharingMode == VK_SHARING_MODE_CONCURRENT);
    CHECK(shared.queueFamilyIndexCount == 2u);
    CHECK((shared.pQueueFamilyIndices != nullptr && shared.pQueueFamilyIndices[1] == 1u));
    const auto single = MakeImageCreateInfo(ImageBuilder().SetExtent(8u, 8u).AddQueueFamily(1u).Desc());
    CHECK(single.sharingMode == VK_SHARING_MODE_EXCLUSIVE);
    CHECK(single.queueFamilyIndexCount == 0u);
    FRG::Test::ExpectAssertions expect;
    const auto bad = ImageBuilder().SetExtent(8u, 8u).SetExtent(0u, 8u).SetExtent(8u, 8u, 0u).SetMipLevels(0u).SetArrayLayers(0u)
                         .AddQueueFamily(2u).AddQueueFamily(2u);
    CHECK(expect.Count() == 5);
    CHECK_MESSAGE((bad.Desc().extent.width == 8u && bad.Desc().extent.height == 8u), "SetExtent(0, 8) did not keep the 8 x 8 set before it");
    CHECK_MESSAGE(bad.Desc().depth == 1u, "SetExtent(8, 8, 0) did not keep the depth of 1 set before it");
    CHECK(bad.Desc().mipLevels == 1u);
    CHECK(bad.Desc().arrayLayers == 1u);
    CHECK(bad.Desc().queueFamilies.size() == 1u);
}

FRG_TEST("The view's type follows from the image unless you name one",
         "A 2D image with layers is viewed as an array; one that is cube-compatible with six layers as a cube, twelve as a "
         "cube array; a 3D image as 3D; a 1D image as 1D, or a 1D array. Asking for a type yourself wins.",
         "Check the explicit type first, then 3D, 1D, cube, array, 2D.")
{
    ImageDesc d;
    CHECK(ViewTypeFor(d) == VK_IMAGE_VIEW_TYPE_2D);
    d.arrayLayers = 4u;
    CHECK(ViewTypeFor(d) == VK_IMAGE_VIEW_TYPE_2D_ARRAY);
    d.arrayLayers = 6u;
    CHECK(ViewTypeFor(d) == VK_IMAGE_VIEW_TYPE_2D_ARRAY);              // six layers, not cube-compatible: an array
    d.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
    CHECK(ViewTypeFor(d) == VK_IMAGE_VIEW_TYPE_CUBE);
    d.arrayLayers = 12u;
    CHECK(ViewTypeFor(d) == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY);
    d.arrayLayers = 7u;
    CHECK(ViewTypeFor(d) == VK_IMAGE_VIEW_TYPE_2D_ARRAY);              // not a whole number of cubes
    d.arrayLayers = 6u;                                                 // a whole cube, viewed as an array on purpose
    d.viewType = VK_IMAGE_VIEW_TYPE_2D_ARRAY;
    CHECK(ViewTypeFor(d) == VK_IMAGE_VIEW_TYPE_2D_ARRAY);
    ImageDesc volume;
    volume.type = VK_IMAGE_TYPE_3D;
    CHECK(ViewTypeFor(volume) == VK_IMAGE_VIEW_TYPE_3D);
    ImageDesc line;
    line.type = VK_IMAGE_TYPE_1D;
    CHECK(ViewTypeFor(line) == VK_IMAGE_VIEW_TYPE_1D);
    line.arrayLayers = 3u;
    CHECK(ViewTypeFor(line) == VK_IMAGE_VIEW_TYPE_1D_ARRAY);
}

FRG_TEST("The view covers every mip level and array layer, with the aspect and components",
         "The view Image::Create makes sees the whole image, read through the swizzle you gave.",
         "subresourceRange = {aspect, 0, mipLevels, 0, arrayLayers}; viewType from ViewTypeFor.")
{
    const auto image = reinterpret_cast<VkImage>(uintptr_t{0x42});
    const VkComponentMapping swizzle{VK_COMPONENT_SWIZZLE_B, VK_COMPONENT_SWIZZLE_G, VK_COMPONENT_SWIZZLE_R, VK_COMPONENT_SWIZZLE_ONE};
    const auto b = ImageBuilder().SetExtent(512u, 512u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM).SetFullMipChain().SetArrayLayers(3u).SetComponents(swizzle);
    const VkImageViewCreateInfo v = MakeImageViewCreateInfo(b.Desc(), image);
    CHECK(v.sType == VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO);
    CHECK(v.image == image);
    CHECK(v.viewType == VK_IMAGE_VIEW_TYPE_2D_ARRAY);
    CHECK(v.format == VK_FORMAT_R8G8B8A8_UNORM);
    CHECK(v.subresourceRange.aspectMask == VK_IMAGE_ASPECT_COLOR_BIT);
    CHECK(v.subresourceRange.baseMipLevel == 0u);
    CHECK(v.subresourceRange.levelCount == 10u);
    CHECK(v.subresourceRange.baseArrayLayer == 0u);
    CHECK(v.subresourceRange.layerCount == 3u);
    CHECK((v.components.r == VK_COMPONENT_SWIZZLE_B && v.components.g == VK_COMPONENT_SWIZZLE_G && v.components.b == VK_COMPONENT_SWIZZLE_R &&
           v.components.a == VK_COMPONENT_SWIZZLE_ONE));
    CHECK(MakeImageViewCreateInfo(ImageBuilder().SetFormat(VK_FORMAT_D32_SFLOAT).Desc(), image).subresourceRange.aspectMask == VK_IMAGE_ASPECT_DEPTH_BIT);
}

// ------------------------------------------------------------------ an image's memory

FRG_TEST("An optimal image gets whole bufferImageGranularity pages; a linear one its own requirements",
         "A buffer and an optimal-tiled image in one block of memory must not share a page of bufferImageGranularity bytes. "
         "Aligned to the page and rounded up to whole pages, an image can share none, whatever sits beside it.",
         "Optimal: alignment max(requirement, granularity), size rounded up to a multiple of the granularity. Linear: as "
         "the requirements are.")
{
    const VkMemoryRequirements small{256u, 64u, 0xFFu};                // what the course's GPU asks for a 1 x 1 R8_UNORM image
    const MemoryShape a = ImageMemoryShape(small, 1024u, VK_IMAGE_TILING_OPTIMAL);
    CHECK((a.size == 1024u && a.alignment == 1024u));
    const VkMemoryRequirements mips{2304u, 64u, 0xFFu};                // a 16 x 16 RGBA8 image with 5 mip levels
    const MemoryShape b = ImageMemoryShape(mips, 1024u, VK_IMAGE_TILING_OPTIMAL);
    CHECK((b.size == 3072u && b.alignment == 1024u));
    const MemoryShape c = ImageMemoryShape(mips, 64u, VK_IMAGE_TILING_OPTIMAL);
    CHECK((c.size == 2304u && c.alignment == 64u));                    // already whole pages of 64
    const VkMemoryRequirements wide{4096u, 4096u, 0xFFu};
    const MemoryShape d = ImageMemoryShape(wide, 1024u, VK_IMAGE_TILING_OPTIMAL);
    CHECK((d.size == 4096u && d.alignment == 4096u));                  // a larger alignment of the image's own is kept
    const MemoryShape e = ImageMemoryShape(mips, 1024u, VK_IMAGE_TILING_LINEAR);
    CHECK((e.size == 2304u && e.alignment == 64u));                    // linear, like a buffer: no gap needed
    const MemoryShape f = ImageMemoryShape(VkMemoryRequirements{1000u, 16u, 0xFFu}, 1u, VK_IMAGE_TILING_OPTIMAL);
    CHECK((f.size == 1000u && f.alignment == 16u));
}

// ------------------------------------------------------------------ images on the GPU

namespace {
Image MakeImage(FRG::Test::Kit& kit, uint32_t side, VkFormat format, VkImageUsageFlags usage, bool mips = false)
{
    ImageBuilder b;
    b.SetExtent(side, side).SetFormat(format).AddUsage(usage);
    if (mips) b.SetFullMipChain();
    auto image = b.Build(kit.gpu.device, *kit.allocator);
    REQUIRE_MESSAGE(image, "no image: " << (image ? "" : image.GetError().Detail()));
    return std::move(image).Value();
}
// Clears the given mip level to a colour and copies it into `into`.
void ClearAndRead(FRG::Test::Kit& kit, const Image& image, uint32_t level, uint32_t side, const Buffer& into, VkClearColorValue colour, uint32_t levels = 1u)
{
    FRG::Test::Run(kit, [&](VkCommandBuffer cb) {
        TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, levels, 0u, 1u};
        vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &colour, 1u, &all);
        TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        const VkBufferImageCopy region = Region(side, level);
        vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, into.Handle(), 1u, &region);
        RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    });
}
} // namespace

FRG_TEST("An image is made with its memory and its view, and the GPU writes it",
         "Textures, render targets, depth buffers: every image from here on is made this way, and the view is how shaders "
         "and attachments see it. An image made only for copies has no view: one would be invalid "
         "(VUID-VkImageViewCreateInfo-image-04441).",
         "A validation error at vkBindImageMemory: the allocation broke the image's requirements. At the view: its format, "
         "type or aspect disagrees with the image, or the usage allows no view. Extent, Format, Usage or Samples "
         "differing: the description was not kept.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const Image image = MakeImage(*kit, 8u, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
        CHECK(image.Handle() != VK_NULL_HANDLE);
        CHECK_MESSAGE(image.View() != VK_NULL_HANDLE, "the image has no view");
        CHECK(image.Format() == VK_FORMAT_R8G8B8A8_UNORM);
        CHECK_MESSAGE((image.Extent().width == 8u && image.Extent().height == 8u), "Extent() is " << image.Extent().width << " x " << image.Extent().height);
        CHECK_FALSE(image.IsBorrowed());
        CHECK(image.Usage() == (VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_SAMPLED_BIT));
        CHECK(image.Samples() == VK_SAMPLE_COUNT_1_BIT);
        auto multisampled = ImageBuilder().SetExtent(8u, 8u).SetSamples(VK_SAMPLE_COUNT_4_BIT)
                                .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT).Build(kit->gpu.device, *kit->allocator);
        REQUIRE_MESSAGE(multisampled, "no 4-sample image: " << (multisampled ? "" : multisampled.GetError().Detail()));
        CHECK(multisampled->Samples() == VK_SAMPLE_COUNT_4_BIT);
        CHECK(multisampled->Usage() == VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
        const Buffer readback = FRG::Test::MakeBuffer(*kit, 8u * 8u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        ClearAndRead(*kit, image, 0u, 8u, readback, {{1.f, 0.f, 0.f, 1.f}});
        const auto px = FRG::Test::Words(readback, 64u);
        CHECK_MESSAGE(std::all_of(px.begin(), px.end(), [](uint32_t v) { return v == 0xFF0000FFu; }), "the image does not hold the red it was cleared to");
        const Image copyOnly = MakeImage(*kit, 8u, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
        CHECK_MESSAGE(copyOnly.View() == VK_NULL_HANDLE, "an image made only for copies has a view - invalid Vulkan (VUID-VkImageViewCreateInfo-image-04441)");
        ClearAndRead(*kit, copyOnly, 0u, 8u, readback, {{0.f, 1.f, 0.f, 1.f}});
        CHECK(FRG::Test::Words(readback, 1u)[0] == 0xFF00FF00u);
        const Image input = MakeImage(*kit, 8u, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT);
        CHECK_MESSAGE(input.View() != VK_NULL_HANDLE, "an input attachment has no view: UsageAllowsView must count INPUT_ATTACHMENT");
        const Image storage = MakeImage(*kit, 8u, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_STORAGE_BIT);
        CHECK_MESSAGE(storage.View() != VK_NULL_HANDLE, "a storage image has no view: UsageAllowsView must count STORAGE");
        const auto depthFormat = kit->gpu.device.FindSupportedDepthFormat();
        REQUIRE(depthFormat);
        const Image depth = MakeImage(*kit, 8u, *depthFormat, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
        CHECK_MESSAGE(depth.View() != VK_NULL_HANDLE, "a depth buffer has no view: UsageAllowsView must count DEPTH_STENCIL_ATTACHMENT");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A full mip chain is made, and every level can be written",
         "A texture seen from far away samples its small mip levels; missing or unwritable levels show as black or noise "
         "exactly where the scene is distant.",
         "Fewer levels than expected: SetFullMipChain's count was not MipLevelCount of the extent. A validation error for a "
         "level above 0: the view or the transition covers level 0 only.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const Image image = MakeImage(*kit, 16u, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, true);
        const Buffer readback = FRG::Test::MakeBuffer(*kit, 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        ClearAndRead(*kit, image, 4u, 1u, readback, {{0.f, 0.f, 1.f, 1.f}}, 5u);   // 16, 8, 4, 2, 1: the 1 x 1 level is level 4
        CHECK_MESSAGE(FRG::Test::Words(readback, 1u)[0] == 0xFFFF0000u, "the 1 x 1 level does not hold the blue it was cleared to");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("An image with two array layers is drawn into layer by layer: gl_Layer picks the layer",
         "An image with several array layers holds several pictures of one size; its view is a 2D array, and rendering "
         "into it with layerCount 2 lets a vertex shader send each primitive to a layer by writing gl_Layer (Lesson 18). "
         "The triangle with gl_Layer = 1 is in layer 1, and layer 0 is clear.",
         "Layer 0 drawn: the view or the copy is of layer 0 only. A validation error at the view: ViewTypeFor gave 2D for an "
         "image with two layers, or the range does not cover both.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.SetViewportIndexFromVertex(true); });
        auto layers = ImageBuilder().SetExtent(16u, 16u).SetArrayLayers(2u).AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                          .Build(kit->gpu.device, *kit->allocator);
        REQUIRE_MESSAGE(layers, "no image: " << (layers ? "" : layers.GetError().Detail()));
        GraphicsPipelineBuilder pb;
        pb.AddShader(std::span<const uint32_t>(test26::k_layer_vert), ShaderStage::Vertex)
          .AddShader(std::span<const uint32_t>(test26::k_white_frag), ShaderStage::Fragment)
          .AddVertexBinding(0u, 16u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32A32_SFLOAT, 0u).SetCullMode(CullMode::None)
          .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM);
        auto pipeline = pb.Build(kit->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        Buffer vertices = FRG::Test::MakeBuffer(*kit, 48u, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, MemoryUsage::HostVisible);
        const std::vector<float> tri{-1, -1, 0.5f, 1, 0, -1, 0.5f, 1, -1, 0, 0.5f, 1};   // the top-left quarter
        REQUIRE(vertices.Write(std::as_bytes(std::span(tri))));
        const Buffer readback = FRG::Test::MakeBuffer(*kit, 2048u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            TransitionImage(cb, layers->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            VkRenderingAttachmentInfo ca{};
            ca.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; ca.imageView = layers->View(); ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE; ca.clearValue.color = {{0.f, 0.f, 0.f, 1.f}};
            VkRenderingInfo ri{};
            ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = {{0, 0}, {16u, 16u}}; ri.layerCount = 2u; ri.colorAttachmentCount = 1u;
            ri.pColorAttachments = &ca;
            vkCmdBeginRendering(cb, &ri);
            pipeline->Bind(cb);
            const VkViewport vp{0.f, 0.f, 16.f, 16.f, 0.f, 1.f};
            const VkRect2D sc{{0, 0}, {16u, 16u}};
            vkCmdSetViewport(cb, 0u, 1u, &vp);
            vkCmdSetScissor(cb, 0u, 1u, &sc);
            const VkBuffer vb = vertices.Handle(); const VkDeviceSize zero = 0u;
            vkCmdBindVertexBuffers(cb, 0u, 1u, &vb, &zero);
            vkCmdDraw(cb, 3u, 1u, 0u, 0u);
            vkCmdEndRendering(cb);
            TransitionImage(cb, layers->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            VkBufferImageCopy r[2] = {Region(16u, 0u, 0u), Region(16u, 0u, 1u)};
            r[1].bufferOffset = 1024u;
            vkCmdCopyImageToBuffer(cb, layers->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 2u, r);
            RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        });
        const auto px = FRG::Test::Words(readback, 512u);
        CHECK_MESSAGE((px[0] & 0xFFu) == 0u, "layer 0 was drawn into");
        CHECK_MESSAGE((px[256u] & 0xFFu) == 0xFFu, "layer 1, where gl_Layer sent the triangle, is not lit at pixel (0, 0)");
        CHECK_MESSAGE((px[256u + 15u * 16u + 15u] & 0xFFu) == 0u, "layer 1 is lit outside the triangle");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A wrapped image is used, and never destroyed",
         "Swapchain images belong to the swapchain (Lesson 36): the engine must use them as images, and must never destroy "
         "them. Destroying one it does not own is invalid, and the swapchain then hands out a dead image.",
         "A validation error when the wrapper goes, or when the image is used after, means Wrap's image was treated as "
         "owned: record it as borrowed, destroy its view, never the image, and free no memory.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        const Image owner = MakeImage(*kit, 8u, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
        ImageDesc desc;
        desc.extent = {8u, 8u};
        desc.format = VK_FORMAT_R8G8B8A8_UNORM;
        desc.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;   // as a swapchain image's
        const auto before = kit->allocator->Stats().liveAllocations;
        {
            auto wrapped = Image::Wrap(kit->gpu.device, owner.Handle(), desc);
            REQUIRE_MESSAGE(wrapped, "Wrap failed: " << (wrapped ? "" : wrapped.GetError().Detail()));
            CHECK(wrapped->IsBorrowed());
            CHECK(wrapped->Handle() == owner.Handle());
            CHECK_MESSAGE(wrapped->View() != VK_NULL_HANDLE, "the wrapped image has no view");
            CHECK(wrapped->Format() == VK_FORMAT_R8G8B8A8_UNORM);
            CHECK(wrapped->Usage() == desc.usage);
            CHECK(wrapped->Samples() == VK_SAMPLE_COUNT_1_BIT);
            CHECK_MESSAGE(kit->allocator->Stats().liveAllocations == before, "Wrap allocated memory for an image it does not own");
        }
        const Buffer readback = FRG::Test::MakeBuffer(*kit, 8u * 8u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        ClearAndRead(*kit, owner, 0u, 8u, readback, {{1.f, 1.f, 0.f, 1.f}});   // still alive after its wrapper is gone
        CHECK(FRG::Test::Words(readback, 1u)[0] == 0xFF00FFFFu);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A moved image keeps its memory, and returns it exactly once",
         "Images move as buffers do, and a copied allocation returned twice corrupts the allocator without a sound.",
         "Bytes still in use once every image is gone mean a range was never returned; a count below 0 or a crash, returned "
         "twice: the moves take the image, the view and the allocation, and leave the source owning nothing.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        {
            // 4 samples, a colour attachment: the moves must carry the usage and the sample count too.
            auto made = ImageBuilder().SetExtent(8u, 8u).SetSamples(VK_SAMPLE_COUNT_4_BIT)
                            .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT).Build(kit->gpu.device, *kit->allocator);
            REQUIRE_MESSAGE(made, "no image: " << (made ? "" : made.GetError().Detail()));
            Image first = std::move(made).Value();
            Image second = std::move(first);
            CHECK(second.View() != VK_NULL_HANDLE);
            CHECK((second.Samples() == VK_SAMPLE_COUNT_4_BIT && second.Usage() == VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT));
            Image third = MakeImage(*kit, 4u, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT);
            third = std::move(second);                                // the 4 x 4 image is destroyed, the 8 x 8 kept
            CHECK(third.Extent().width == 8u);
            CHECK((third.Samples() == VK_SAMPLE_COUNT_4_BIT && third.Usage() == VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT));
            std::vector<Image> kept;
            kept.push_back(std::move(third));
            CHECK(kit->allocator->Stats().liveAllocations == 1u);
        }
        CHECK_MESSAGE(kit->allocator->Stats().usedBytes == 0u, kit->allocator->Stats().usedBytes << " bytes in use with every image gone");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ one more feature

FRG_TEST("The device builder records samplerAnisotropy and imageCubeArray",
         "Both are Vulkan 1.0 features like Lessons 23 to 25's: off unless asked for.",
         "A setter each, and a row each in Lesson 23's table of Vulkan 1.0 features.")
{
    CHECK_FALSE(DeviceBuilder().Desc().features.samplerAnisotropy);
    CHECK(DeviceBuilder().SetSamplerAnisotropy(true).Desc().features.samplerAnisotropy);
    CHECK_FALSE(DeviceBuilder().Desc().features.imageCubeArray);
    CHECK(DeviceBuilder().SetImageCubeArray(true).Desc().features.imageCubeArray);
}

FRG_TEST("A cube-array view is refused without imageCubeArray, and made with it",
         "Twelve cube-compatible layers are two cubes, viewed as CUBE_ARRAY (Step 17), and that view type needs the "
         "imageCubeArray feature (VUID-VkImageViewCreateInfo-viewType-01004). Build refuses it on a device without, "
         "naming the setter, rather than leaving a validation error for later.",
         "Made on a device without the feature: Build does not check ViewTypeFor(desc) == CUBE_ARRAY against "
         "EnabledFeatures().imageCubeArray. Refused with it: the row is missing from the table, so the feature was never "
         "enabled.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    const auto cubes = [] {
        return ImageBuilder().SetExtent(16u, 16u).SetArrayLayers(12u).AddFlags(VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT)
            .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT);
    };
    {
        auto kit = FRG::Test::MakeKit();
        auto refused = cubes().Build(kit->gpu.device, *kit->allocator);
        REQUIRE_MESSAGE(!refused, "Build made a CUBE_ARRAY view on a device without imageCubeArray");
        CHECK(refused.GetError().Code() == ErrorCode::FeatureUnsupported);
        CHECK(refused.GetError().Detail().find("SetImageCubeArray") != std::string::npos);
    }
    {
        auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.SetImageCubeArray(true); });
        CHECK(kit->gpu.device.EnabledFeatures().imageCubeArray);
        auto made = cubes().Build(kit->gpu.device, *kit->allocator);
        REQUIRE_MESSAGE(made, "no image: " << (made ? "" : made.GetError().Detail()));
        CHECK(made->View() != VK_NULL_HANDLE);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ samplers

FRG_TEST("Every sampler setter lands in the create-info; anisotropy follows its value",
         "Filters, mipmapping, addressing, LOD bias and range, comparison, border colour, flags and your structures. "
         "SetAnisotropy(8) turns anisotropic filtering on; 1 leaves it off.",
         "Map each enum to Vulkan's; anisotropyEnable = maxAnisotropy > 1.")
{
    VkSamplerReductionModeCreateInfo reduction{};
    reduction.sType = VK_STRUCTURE_TYPE_SAMPLER_REDUCTION_MODE_CREATE_INFO;
    const auto b = SamplerBuilder().SetMagFilter(Filter::Nearest).SetMinFilter(Filter::Linear).SetMipmapMode(MipmapMode::Nearest)
        .SetAddressModes(AddressMode::ClampToBorder, AddressMode::MirroredRepeat, AddressMode::ClampToEdge).SetAnisotropy(8.0f)
        .SetLodBias(-0.5f).SetLodRange(1.0f, 4.0f).SetCompare(true, VK_COMPARE_OP_GREATER_OR_EQUAL)
        .SetBorderColor(VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE).SetDebugName("shadow").AddExtensionStruct(&reduction);
    const VkSamplerCreateInfo i = MakeSamplerCreateInfo(b.Desc());
    CHECK(i.sType == VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO);
    CHECK(i.magFilter == VK_FILTER_NEAREST);
    CHECK(i.minFilter == VK_FILTER_LINEAR);
    CHECK(i.mipmapMode == VK_SAMPLER_MIPMAP_MODE_NEAREST);
    CHECK(i.addressModeU == VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER);
    CHECK(i.addressModeV == VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT);
    CHECK(i.addressModeW == VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);
    CHECK(i.anisotropyEnable == VK_TRUE);
    CHECK(i.maxAnisotropy == 8.0f);
    CHECK(i.mipLodBias == -0.5f);
    CHECK(i.minLod == 1.0f);
    CHECK(i.maxLod == 4.0f);
    CHECK(i.compareEnable == VK_TRUE);
    CHECK(i.compareOp == VK_COMPARE_OP_GREATER_OR_EQUAL);
    CHECK(i.borderColor == VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE);
    CHECK(i.unnormalizedCoordinates == VK_FALSE);
    CHECK(i.pNext == &reduction);
    CHECK(b.Desc().debugName == "shadow");
    CHECK(MakeSamplerCreateInfo(SamplerBuilder().SetAnisotropy(1.0f).Desc()).anisotropyEnable == VK_FALSE);
    const VkSamplerCreateInfo d = MakeSamplerCreateInfo(SamplerBuilder().SetFilter(Filter::Nearest).SetAddressMode(AddressMode::Repeat)
                                                            .SetUnnormalizedCoordinates(true).Desc());
    CHECK((d.magFilter == VK_FILTER_NEAREST && d.minFilter == VK_FILTER_NEAREST));
    CHECK((d.addressModeU == VK_SAMPLER_ADDRESS_MODE_REPEAT && d.addressModeV == VK_SAMPLER_ADDRESS_MODE_REPEAT && d.addressModeW == VK_SAMPLER_ADDRESS_MODE_REPEAT));
    CHECK(d.unnormalizedCoordinates == VK_TRUE);
}

FRG_TEST("Unnormalised coordinates are checked against each of Vulkan's rules",
         "Texel coordinates come with six conditions. Each one broken is named on its own, with its VUID, not one vague "
         "\"invalid sampler\".",
         "One message per rule; nothing to say when the coordinates are normalised. W may do anything: the rule is for U "
         "and V.")
{
    CHECK(ValidateSampler(SamplerDesc{}).empty());
    const auto ok = SamplerBuilder().SetUnnormalizedCoordinates(true).SetFilter(Filter::Nearest).SetMipmapMode(MipmapMode::Nearest)
        .SetLodRange(0.0f, 0.0f).SetAddressModes(AddressMode::ClampToEdge, AddressMode::ClampToBorder, AddressMode::Repeat);
    CHECK(ValidateSampler(ok.Desc()).empty());
    const auto one = [&](auto change, const char* vuid) {
        SamplerDesc d = ok.Desc();
        change(d);
        const auto problems = ValidateSampler(d);
        CHECK_MESSAGE(problems.size() == 1u, vuid << ": " << problems.size() << " messages");
        CHECK_MESSAGE(Has(problems, vuid), "no message naming " << vuid);
    };
    one([](SamplerDesc& d) { d.magFilter = Filter::Linear; }, "01072");
    one([](SamplerDesc& d) { d.mipmapMode = MipmapMode::Linear; }, "01073");
    one([](SamplerDesc& d) { d.maxLod = 2.0f; }, "01074");
    one([](SamplerDesc& d) { d.minLod = 1.0f; d.maxLod = 1.0f; }, "01074");
    one([](SamplerDesc& d) { d.addressU = AddressMode::Repeat; }, "01075");
    one([](SamplerDesc& d) { d.addressV = AddressMode::MirroredRepeat; }, "01075");
    one([](SamplerDesc& d) { d.maxAnisotropy = 4.0f; }, "01076");
    one([](SamplerDesc& d) { d.compareEnable = true; }, "01077");
    SamplerDesc bad = ok.Desc();
    bad.magFilter = Filter::Linear; bad.mipmapMode = MipmapMode::Linear; bad.maxLod = 2.0f; bad.addressU = AddressMode::Repeat;
    bad.maxAnisotropy = 4.0f; bad.compareEnable = true;
    CHECK(ValidateSampler(bad).size() == 6u);
}

FRG_TEST("A sampler's impossible settings are bugs",
         "An anisotropy below 1, or a LOD range whose minimum is above its maximum, cannot be meant.",
         "FRG_ASSERT, and keep what was there.")
{
    FRG::Test::ExpectAssertions expect;
    const auto b = SamplerBuilder().SetAnisotropy(0.5f).SetLodRange(3.0f, 1.0f);
    CHECK(expect.Count() == 2);
    CHECK(b.Desc().maxAnisotropy == 1.0f);
    CHECK(b.Desc().minLod == 0.0f);
    CHECK(b.Desc().maxLod == VK_LOD_CLAMP_NONE);
}

FRG_TEST("MissingSamplerSupport names what anisotropy needs of the device",
         "Anisotropy above 1 needs the samplerAnisotropy feature (VUID-VkSamplerCreateInfo-anisotropyEnable-01070) and must "
         "not be above maxSamplerAnisotropy (01071). Layer 1.4.357 reports both; under the tests' call-stopping messenger "
         "the call is then skipped and no sampler is made (VK_ERROR_VALIDATION_FAILED_EXT), and without that messenger the "
         "course's GPU makes the sampler anyway.",
         "Nothing to say for anisotropy 1. Otherwise one message for the feature, naming SetSamplerAnisotropy, and one for "
         "the limit.")
{
    VkPhysicalDeviceLimits limits{};
    limits.maxSamplerAnisotropy = 16.0f;
    DeviceFeatures none, with;
    with.samplerAnisotropy = true;
    CHECK(MissingSamplerSupport(SamplerDesc{}, none, limits).empty());
    const auto eight = MissingSamplerSupport(SamplerBuilder().SetAnisotropy(8.0f).Desc(), none, limits);
    CHECK(eight.size() == 1u);
    CHECK(Has(eight, "samplerAnisotropy"));
    CHECK(Has(eight, "SetSamplerAnisotropy"));
    CHECK(Has(eight, "01070"));
    CHECK(MissingSamplerSupport(SamplerBuilder().SetAnisotropy(8.0f).Desc(), with, limits).empty());
    CHECK(MissingSamplerSupport(SamplerBuilder().SetAnisotropy(16.0f).Desc(), with, limits).empty());   // the limit itself is allowed
    const auto above = MissingSamplerSupport(SamplerBuilder().SetAnisotropy(17.0f).Desc(), with, limits);
    CHECK(above.size() == 1u);
    CHECK(Has(above, "01071"));
    CHECK(MissingSamplerSupport(SamplerBuilder().SetAnisotropy(17.0f).Desc(), none, limits).size() == 2u);
}

FRG_TEST("Samplers are made as described; Build refuses what the device cannot do",
         "A plain sampler and an anisotropic one on a device with samplerAnisotropy, with no validation error; on a device "
         "without it, Build refuses the anisotropic one with the setter in the message, before Vulkan is asked.",
         "A validation error at vkCreateSampler: the create-info disagrees with the device. A sampler built where it should "
         "be refused: Build does not call MissingSamplerSupport with the device's EnabledFeatures and limits.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit([](DeviceBuilder& b) { b.SetSamplerAnisotropy(true); });
        auto plain = SamplerBuilder().SetFilter(Filter::Linear).SetMipmapMode(MipmapMode::Linear).SetAddressMode(AddressMode::Repeat).Build(kit->gpu.device);
        REQUIRE_MESSAGE(plain, "no sampler: " << (plain ? "" : plain.GetError().Detail()));
        CHECK(plain->Handle() != VK_NULL_HANDLE);
        const float limit = kit->gpu.device.Properties().limits.maxSamplerAnisotropy;
        auto sharp = SamplerBuilder().SetFilter(Filter::Linear).SetAnisotropy(std::min(8.f, limit)).Build(kit->gpu.device);
        CHECK_MESSAGE(sharp, "an anisotropic sampler failed: " << (sharp ? "" : sharp.GetError().Detail()));
        auto bare = FRG::Test::MakeKit();
        auto refused = SamplerBuilder().SetAnisotropy(std::min(8.f, limit)).Build(bare->gpu.device);
        REQUIRE_MESSAGE(!refused, "Build made an anisotropic sampler on a device without samplerAnisotropy");
        CHECK(refused.GetError().Code() == ErrorCode::FeatureUnsupported);
        CHECK(refused.GetError().Detail().find("SetSamplerAnisotropy") != std::string::npos);
        auto texel = SamplerBuilder().SetUnnormalizedCoordinates(true).Build(bare->gpu.device);
        REQUIRE_MESSAGE(!texel, "Build made a sampler that breaks the rules for unnormalised coordinates");
        CHECK(texel.GetError().Code() == ErrorCode::InvalidArgument);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("The remaining image and sampler setters land in the description",
         "A cube map is an image with a cube view; a sampler's flags change how it may be used. Neither shows until it matters.",
         "A default where the value was set means the setter did not store it.")
{
    CHECK(ImageBuilder().SetViewType(VK_IMAGE_VIEW_TYPE_CUBE).Desc().viewType == VK_IMAGE_VIEW_TYPE_CUBE);
    CHECK(SamplerBuilder().AddFlags(VK_SAMPLER_CREATE_SUBSAMPLED_BIT_EXT).Desc().flags == VK_SAMPLER_CREATE_SUBSAMPLED_BIT_EXT);
    VkSamplerReductionModeCreateInfo reduction{};
    reduction.sType = VK_STRUCTURE_TYPE_SAMPLER_REDUCTION_MODE_CREATE_INFO;
    CHECK(SamplerBuilder().AddExtensionStruct(&reduction).Desc().extensionStructs.size() == 1u);
    CHECK(SamplerBuilder().SetDebugName("linear").Desc().debugName == "linear");
}
FRG_TEST("RecordMemoryBarrier orders a copy after the fill it reads",
         "A buffer written by one command and read by the next needs a barrier between them, or the read may see the "
         "old bytes; synchronization validation reports the hazard when it is missing or too narrow.",
         "One VkMemoryBarrier2 with the four masks, in a VkDependencyInfo, to vkCmdPipelineBarrier2.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit({}, false, true);
        const Buffer a = FRG::Test::MakeBuffer(*kit, 64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::DeviceLocal);
        const Buffer b = FRG::Test::MakeBuffer(*kit, 64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            vkCmdFillBuffer(cb, a.Handle(), 0u, 64u, 0xCAFEF00Du);
            FRG::Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                                           VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
            const VkBufferCopy all{0u, 0u, 64u};
            vkCmdCopyBuffer(cb, a.Handle(), b.Handle(), 1u, &all);
            RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        });
        const auto words = FRG::Test::Words(b, 16u);
        CHECK(std::all_of(words.begin(), words.end(), [](uint32_t w) { return w == 0xCAFEF00Du; }));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("RecordBufferBarrier orders a copy after the fill of the bytes it names",
         "A pass that writes part of a buffer and the next one that reads it need the order only on those bytes: a "
         "buffer barrier names the buffer and the range. Synchronization validation reports the hazard when the range "
         "misses the bytes the copy reads.",
         "MakeBufferBarrier: sType BUFFER_MEMORY_BARRIER_2, the four masks, the buffer, offset and size as given, both "
         "families VK_QUEUE_FAMILY_IGNORED. RecordBufferBarrier: that one barrier in a VkDependencyInfo, to "
         "vkCmdPipelineBarrier2.")
{
    const VkBuffer fake = reinterpret_cast<VkBuffer>(uintptr_t(0x42));
    const VkBufferMemoryBarrier2 f = FRG::Sync::MakeBufferBarrier(fake, 16u, 32u, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                                                VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT,
                                                                VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT);
    CHECK(f.sType == VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2);
    CHECK(f.pNext == nullptr);
    CHECK((f.buffer == fake && f.offset == 16u && f.size == 32u));
    CHECK((f.srcStageMask == VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT && f.srcAccessMask == VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT));
    CHECK((f.dstStageMask == VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT && f.dstAccessMask == VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT));
    CHECK((f.srcQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED && f.dstQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED));

    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit({}, false, true);
        const Buffer a = FRG::Test::MakeBuffer(*kit, 64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, MemoryUsage::DeviceLocal);
        const Buffer b = FRG::Test::MakeBuffer(*kit, 32u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            vkCmdFillBuffer(cb, a.Handle(), 16u, 32u, 0x5EEDu);       // bytes 16 to 48 only
            FRG::Sync::RecordBufferBarrier(cb, a.Handle(), 16u, 32u, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                                           VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT);
            const VkBufferCopy part{16u, 0u, 32u};
            vkCmdCopyBuffer(cb, a.Handle(), b.Handle(), 1u, &part);
            RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        });
        const auto words = FRG::Test::Words(b, 8u);
        CHECK(std::all_of(words.begin(), words.end(), [](uint32_t w) { return w == 0x5EEDu; }));
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("ReadBack returns an image's texels, and leaves the image in its layout",
         "Checking what the GPU drew means reading an image back: from wherever it is, to the CPU, and back to where it "
         "was, so the next frame or the next check finds it as it left it.",
         "One ImmediateSubmit: the image to TRANSFER_SRC_OPTIMAL (unless it is there), the copy into a HostCached "
         "buffer, the image back, the host-read barrier; then Invalidate and copy the bytes out.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit({}, false, true);
        const Image image = MakeImage(*kit, 4u, VK_FORMAT_R8G8B8A8_UNORM,
                                      VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            const VkClearColorValue blue{{0.f, 0.f, 1.f, 1.f}};
            const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
            vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &blue, 1u, &all);
            TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
        for (int twice = 0; twice < 2; ++twice) {   // the second read finds the image where the first left it
            auto bytes = ReadBack(kit->gpu.device, *kit->allocator, *kit->pool, image.Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, {4u, 4u});
            REQUIRE_MESSAGE(bytes, "ReadBack failed: " << (bytes ? "" : bytes.GetError().Detail()));
            REQUIRE(bytes->size() == 4u * 4u * 4u);
            bool allBlue = true;
            for (size_t i = 0; i < bytes->size(); i += 4u)
                allBlue = allBlue && (*bytes)[i] == std::byte{0} && (*bytes)[i + 1] == std::byte{0} && (*bytes)[i + 2] == std::byte{255} && (*bytes)[i + 3] == std::byte{255};
            CHECK_MESSAGE(allBlue, "read " << twice + 1 << ": the texels are not the blue the image was cleared to");
        }
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("MakeDepthTarget makes a depth image with a depth-only view, already in its depth layout",
         "Every app that tests depth needs the same image: the device's depth format, a view it can draw into and sample, "
         "and a first layout. Made in one call, the image is in DepthTarget::layout, which a frame may start from. The "
         "view is written into a sampled-image descriptor, which the validation layer refuses for a view of both "
         "aspects (VUID-VkDescriptorImageInfo-imageView-01976).",
         "Given in Resources/DepthTarget.hpp: FindSupportedDepthFormat, an ImageBuilder with SetAspect(DEPTH) after "
         "SetFormat, and one ImmediateSubmit moving it from UNDEFINED. It needs your ImageBuilder, AspectFromFormat, "
         "TransitionImage and ImmediateSubmit.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit({}, false, true);
        const VkImageUsageFlags copies = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        // The device's own format, then each format with stencil that it supports: their layout and their view differ.
        std::vector<VkFormat> formats;
        const auto chosen = kit->gpu.device.FindSupportedDepthFormat();
        REQUIRE(chosen);
        constexpr VkFormatFeatureFlags kNeeded = VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_FORMAT_FEATURE_TRANSFER_SRC_BIT |
                                                 VK_FORMAT_FEATURE_TRANSFER_DST_BIT;
        auto supports = [&](VkFormat f, VkFormatFeatureFlags features) {
            return kit->gpu.device.FindSupportedFormat({f}, VK_IMAGE_TILING_OPTIMAL, features).HasValue();
        };
        formats.push_back(*chosen);
        for (const VkFormat f : {VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT})
            if (f != *chosen && supports(f, kNeeded))
                formats.push_back(f);
        MESSAGE("formats tried: " << formats.size());
        // A sampled-image descriptor to write each view into: the layer checks the view's aspect there (01976).
        const VkDevice vk = kit->gpu.device.Handle();
        VkDescriptorSetLayoutBinding binding{0u, VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1u, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr};
        VkDescriptorSetLayoutCreateInfo layoutInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        layoutInfo.bindingCount = 1u; layoutInfo.pBindings = &binding;
        struct Descriptors   // destroyed on every way out of this test, a failed REQUIRE in the loop included
        {
            VkDevice vk; VkDescriptorSetLayout setLayout = VK_NULL_HANDLE; VkDescriptorPool pool = VK_NULL_HANDLE;
            ~Descriptors() { vkDestroyDescriptorPool(vk, pool, nullptr); vkDestroyDescriptorSetLayout(vk, setLayout, nullptr); }
        } owned{vk};
        VkDescriptorSetLayout& setLayout = owned.setLayout;
        REQUIRE(vkCreateDescriptorSetLayout(vk, &layoutInfo, nullptr, &setLayout) == VK_SUCCESS);
        const VkDescriptorPoolSize poolSize{VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 3u};
        VkDescriptorPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        poolInfo.maxSets = 3u; poolInfo.poolSizeCount = 1u; poolInfo.pPoolSizes = &poolSize;
        VkDescriptorPool& descriptorPool = owned.pool;
        REQUIRE(vkCreateDescriptorPool(vk, &poolInfo, nullptr, &descriptorPool) == VK_SUCCESS);
        int sampledViews = 0;
        for (const VkFormat format : formats)
        {
            const bool sampled = supports(format, kNeeded | VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT);
            const VkImageUsageFlags extra = copies | (sampled ? VkImageUsageFlags{VK_IMAGE_USAGE_SAMPLED_BIT} : 0u);
            auto made = format == *chosen
                            ? MakeDepthTarget(kit->gpu.device, *kit->allocator, *kit->pool, {8u, 4u}, VK_SAMPLE_COUNT_1_BIT, extra)
                            : MakeDepthTarget(kit->gpu.device, *kit->allocator, *kit->pool, format, {8u, 4u}, VK_SAMPLE_COUNT_1_BIT, extra);
            REQUIRE_MESSAGE(made, NameOf(format) << ": " << (made ? "" : made.GetError().Detail()));
            const DepthTarget& target = *made;
            CHECK(target.image.Format() == format);
            CHECK(target.image.Usage() == (VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | extra));
            if (sampled)
            {
                VkDescriptorSetAllocateInfo allocInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
                allocInfo.descriptorPool = descriptorPool; allocInfo.descriptorSetCount = 1u; allocInfo.pSetLayouts = &setLayout;
                VkDescriptorSet set = VK_NULL_HANDLE;
                REQUIRE(vkAllocateDescriptorSets(vk, &allocInfo, &set) == VK_SUCCESS);
                const VkDescriptorImageInfo imageInfo{VK_NULL_HANDLE, target.image.View(), VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL};
                VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
                write.dstSet = set; write.descriptorCount = 1u; write.descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
                write.pImageInfo = &imageInfo;
                vkUpdateDescriptorSets(vk, 1u, &write, 0u, nullptr);   // a view of both aspects: the layer's 01976
                ++sampledViews;
            }
            CHECK((target.image.Extent().width == 8u && target.image.Extent().height == 4u));
            CHECK_MESSAGE(target.image.View() != VK_NULL_HANDLE, NameOf(format) << ": no view");
            const bool stencil = (AspectFromFormat(format) & VK_IMAGE_ASPECT_STENCIL_BIT) != 0u;
            CHECK(target.layout == (stencil ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL : VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL));
            CHECK(DepthTargetLayout(format) == target.layout);
            // Moved from target.layout as if it were there: the layer checks at the submit that it is. Then a clear
            // and a copy of the depth aspect back.
            const Buffer readback = FRG::Test::MakeBuffer(*kit, 8u * 4u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
            const VkImage image = target.image.Handle();
            FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
                TransitionImage(cb, image, AspectFromFormat(format), target.layout, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                const VkClearDepthStencilValue value{0.25f, 0u};
                const VkImageSubresourceRange range{VK_IMAGE_ASPECT_DEPTH_BIT, 0u, 1u, 0u, 1u};
                vkCmdClearDepthStencilImage(cb, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &value, 1u, &range);
                TransitionImage(cb, image, AspectFromFormat(format), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
                VkBufferImageCopy region{};
                region.imageSubresource = {VK_IMAGE_ASPECT_DEPTH_BIT, 0u, 0u, 1u};
                region.imageExtent = {8u, 4u, 1u};
                vkCmdCopyImageToBuffer(cb, image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1u, &region);
                RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
            });
            REQUIRE(readback.Invalidate());
            uint32_t first = 0u;
            std::memcpy(&first, readback.MappedData(), 4u);
            if (format == VK_FORMAT_D24_UNORM_S8_UINT)
            {   // 0.25 of 2^24 - 1 is 4194303.75: the conversion may round either way (the top 8 bits are undefined)
                const uint32_t d24 = first & 0x00ffffffu;
                CHECK_MESSAGE((d24 == 0x3fffffu || d24 == 0x400000u), NameOf(format) << " read " << d24);
            }
            else
            {
                float depth = 0.f;
                std::memcpy(&depth, &first, 4u);
                CHECK_MESSAGE(depth == 0.25f, NameOf(format) << " read " << depth);
            }
        }
        MESSAGE("views written into a descriptor: " << sampledViews);
        auto refused = MakeDepthTarget(kit->gpu.device, *kit->allocator, *kit->pool, VK_FORMAT_R8G8B8A8_UNORM, {8u, 4u});
        REQUIRE_FALSE(refused);
        CHECK(refused.GetError().Code() == ErrorCode::InvalidArgument);
        CHECK(refused.GetError().Detail() == "MakeDepthTarget: VK_FORMAT_R8G8B8A8_UNORM has no depth aspect");
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
