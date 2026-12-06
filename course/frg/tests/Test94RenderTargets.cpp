/**
 * @file    Test94RenderTargets.cpp
 * @brief   Lesson 94. Sizing, usage, memory sharing and resizing for render targets.
 */
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include <FrameGraph/RenderTargets.hpp>

#include <cstring>
#include <string>
#include <vector>

using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::FrameGraph;
using Mode = TargetSize::Mode;
using Rounding = TargetSize::Rounding;

TEST_SUITE("L94")
{

namespace
{
TargetSize Half(Rounding r)
{
    TargetSize s;
    s.scale = 0.5f;
    s.rounding = r;
    return s;
}
TargetLifetime Life(uint32_t first, uint32_t last, VkDeviceSize bytes, bool loads = false)
{
    TargetLifetime t;
    t.firstPass = first;
    t.lastPass = last;
    t.bytes = bytes;
    t.loadsPreviousContents = loads;
    return t;
}
// Lesson 94, Step 4: a deferred frame's targets at 1920 x 1080, their bytes as the course's GPU asked for them.
std::vector<TargetLifetime> Deferred()
{
    return {Life(0u, 1u, 8294400u),  Life(0u, 1u, 16588800u), Life(0u, 3u, 8294400u),
            Life(1u, 2u, 518400u),   Life(2u, 3u, 16588800u), Life(3u, 3u, 16588800u, true)};
}
using Lines = std::vector<std::string>;
} // namespace

FRG_TEST("Half of an odd size rounds the way it is asked",
         "Lesson 94, Step 2: 127 at half is 63.5. Down gives 63, and the reading pass's last column asked for texel 63, "
         "past the end: 253 black pixels on the course's GPU. Up gives 64. At 128 both give 64. And a quarter of 125 is "
         "31.25: Up still gives 32, the next whole number, not the nearest.",
         "Each axis of the output times the scale, then ceil for Up and floor for Down.")
{
    CHECK(ResolveExtent(Half(Rounding::Down), {127u, 127u}).width == 63u);
    CHECK(ResolveExtent(Half(Rounding::Up), {127u, 127u}).width == 64u);
    CHECK(ResolveExtent(Half(Rounding::Up), {128u, 128u}).width == 64u);
    CHECK(ResolveExtent(Half(Rounding::Down), {128u, 128u}).width == 64u);
    const VkExtent2D e = ResolveExtent(Half(Rounding::Up), {127u, 40u});
    CHECK((e.width == 64u && e.height == 20u));
    TargetSize quarter = Half(Rounding::Up);   // a quarter of 125 is 31.25: a fraction below one half
    quarter.scale = 0.25f;
    CHECK(ResolveExtent(quarter, {125u, 125u}).width == 32u);
    quarter.rounding = Rounding::Down;
    CHECK(ResolveExtent(quarter, {125u, 125u}).width == 31u);
}

FRG_TEST("A scale not exact in binary still gives the size it means",
         "0.1f is a little more than a tenth. 1920 times it, worked in double, is 192.0000029, and rounding up gives 193. "
         "In float, the scale's own type, the product is 192.",
         "The product in float, as the scale is, before rounding.")
{
    TargetSize tenth;
    tenth.scale = 0.1f;
    tenth.rounding = Rounding::Up;
    CHECK(ResolveExtent(tenth, {1920u, 1080u}).width == 192u);
    CHECK(ResolveExtent(tenth, {1920u, 1080u}).height == 108u);
    TargetSize third;
    third.scale = 1.0f / 3.0f;
    third.rounding = Rounding::Up;
    CHECK(ResolveExtent(third, {1920u, 1080u}).width == 640u);
}

FRG_TEST("A relative target is never smaller than one pixel",
         "A window made 1 pixel high, at a small scale, rounds to 0; an image of 0 pixels cannot be made.",
         "Each axis at least 1, after rounding.")
{
    TargetSize s = Half(Rounding::Down);
    s.scale = 0.01f;
    const VkExtent2D e = ResolveExtent(s, {50u, 1u});
    CHECK(e.width == 1u);
    CHECK(e.height == 1u);
}

FRG_TEST("An absolute target is its own size, whatever the output",
         "A shadow map of 2048 stays 2048 when the window changes.",
         "Mode::Absolute: its own width and height.")
{
    TargetSize s;
    s.mode = Mode::Absolute;
    s.width = 2048u;
    s.height = 1024u;
    const VkExtent2D e = ResolveExtent(s, {640u, 480u});
    CHECK((e.width == 2048u && e.height == 1024u));
}

FRG_TEST("Only the targets whose size changes are recreated",
         "127 to 128 at half, rounded up: 64 both times, kept. To 130: 65, recreated. The full-size target changes every "
         "time; the absolute one never. A window made taller only changes the height, and that is a change too.",
         "Each target's extent before and after, width and height; recreate those that differ.")
{
    TargetSize full;
    TargetSize fixed;
    fixed.mode = Mode::Absolute;
    fixed.width = fixed.height = 2048u;
    const std::vector<TargetSize> sizes = {Half(Rounding::Up), full, fixed};
    CHECK(TargetsToRecreate(sizes, {127u, 127u}, {128u, 128u}) == std::vector<uint32_t>({1u}));
    CHECK(TargetsToRecreate(sizes, {128u, 128u}, {130u, 130u}) == std::vector<uint32_t>({0u, 1u}));
    CHECK(TargetsToRecreate(sizes, {128u, 128u}, {128u, 128u}).empty());
    CHECK(TargetsToRecreate(sizes, {128u, 128u}, {128u, 130u}) == std::vector<uint32_t>({0u, 1u}));
}

FRG_TEST("Usage is every way the target is used",
         "Lesson 94, Step 3: a target drawn and then sampled, made without SAMPLED, was reported by the validation layer "
         "(1.4.357) at the descriptor write, far from where it was made; let through by the measuring program's messenger, "
         "the write went on and the program crashed.",
         "One flag per use, ORed together.")
{
    CHECK(RequiredUsage({TargetUse::ColourWrite, TargetUse::Sampled}) == (VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT));
    CHECK(RequiredUsage({TargetUse::DepthWrite, TargetUse::Sampled, TargetUse::CopySource}) ==
          (VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT));
    CHECK(RequiredUsage({TargetUse::Storage, TargetUse::Storage}) == VK_IMAGE_USAGE_STORAGE_BIT);
    CHECK(RequiredUsage({}) == 0u);
}

FRG_TEST("A target with no use, or both kinds of attachment, is reported",
         "An image's usage of 0 cannot be made at all; a format is a colour format or a depth format, so one image cannot "
         "be both attachments.",
         "Each rule its own line; nothing for a list that breaks neither.")
{
    CHECK(ValidateUses({TargetUse::ColourWrite, TargetUse::Sampled}).empty());
    CHECK(ValidateUses({}) == Lines({"no use: an image's usage cannot be 0"}));
    CHECK(ValidateUses({TargetUse::ColourWrite, TargetUse::DepthWrite}) ==
          Lines({"written as both a colour and a depth attachment: a format is one or the other"}));
}

FRG_TEST("Targets whose lives do not meet share one slot, grown to the larger",
         "Pass 0 to 1, then pass 2 to 3: one slot, as large as the larger of the two.",
         "The first slot whose last occupant's lastPass is before this target's firstPass; its bytes the larger.")
{
    const AliasPlan p = PlanAliases({Life(0u, 1u, 100u), Life(2u, 3u, 300u)});
    CHECK(p.slotOf == std::vector<uint32_t>({0u, 0u}));
    CHECK(p.slotBytes == std::vector<VkDeviceSize>({300u}));
    CHECK(p.totalBytes == 300u);
}

FRG_TEST("Targets used in one pass never share",
         "A target's last pass the other's first: both are live in that pass, the one read while the other is written.",
         "Strictly before: lastPass < firstPass.")
{
    const AliasPlan p = PlanAliases({Life(0u, 2u, 100u), Life(2u, 3u, 100u)});
    REQUIRE(p.slotOf.size() == 2u);
    CHECK(p.slotOf[0] != p.slotOf[1]);
}

FRG_TEST("A target that loads its contents gets a slot no other target takes",
         "Lesson 94, Step 4: an image bound to memory another image wrote found every pixel of it there. A history target "
         "read next frame must find its own.",
         "A new slot for it, marked so the search for a free slot passes it by.")
{
    const AliasPlan p = PlanAliases({Life(0u, 0u, 100u, true), Life(1u, 1u, 100u), Life(2u, 2u, 100u)});
    REQUIRE(p.slotOf.size() == 3u);
    CHECK(p.slotOf[1] != p.slotOf[0]);
    CHECK(p.slotOf[2] != p.slotOf[0]);
    CHECK(p.slotOf[1] == p.slotOf[2]);
    CHECK(p.slotBytes.size() == 2u);
}

FRG_TEST("The engine's plan for Lesson 94's deferred frame takes 58579200 bytes, not 66873600",
         "Lesson 94, Step 4: six targets, 66873600 bytes in all. The lighting target takes the first free slot, the "
         "albedo's, grown to its 16588800; the history keeps a slot of its own. (The normal's slot, nearest in size, "
         "would give 50284800: the plan takes the first free slot, not the best.)",
         "Targets in order of first use, the order given for a tie; each into the first free slot.")
{
    const AliasPlan p = PlanAliases(Deferred());
    CHECK(p.slotOf == std::vector<uint32_t>({0u, 1u, 2u, 3u, 0u, 4u}));
    CHECK(p.slotBytes == std::vector<VkDeviceSize>({16588800u, 16588800u, 8294400u, 518400u, 16588800u}));
    CHECK(p.totalBytes == 58579200u);
    CHECK(ValidateAliases(Deferred(), p).empty());
}

FRG_TEST("Targets out of order are placed by first use",
         "A frame described in any order gets the same plan: a target listed first but used last must not take a slot "
         "before the targets used earlier have found theirs.",
         "Sort the targets' numbers by firstPass, stably, before placing any.")
{
    const AliasPlan p = PlanAliases({Life(2u, 3u, 100u), Life(0u, 1u, 100u)});
    CHECK(p.slotOf == std::vector<uint32_t>({0u, 0u}));
    const AliasPlan q = PlanAliases({Life(2u, 2u, 50u), Life(0u, 2u, 100u), Life(0u, 1u, 100u)});
    CHECK(q.slotOf == std::vector<uint32_t>({1u, 0u, 1u}));   // target 2 is placed second, and target 0 joins its slot
}

FRG_TEST("A plan that is the wrong length, or points past its slots, is reported",
         "A plan made for another frame, or edited by hand, must not be trusted to bind memory. Slot 5 of a plan of 5 is "
         "one past the last, as much as slot 7 is.",
         "The number of placements; each slot number against the number of slots: at or past it is past them.")
{
    AliasPlan p = PlanAliases(Deferred());
    p.slotOf.pop_back();
    CHECK(ValidateAliases(Deferred(), p) == Lines({"the plan places 5 targets, the frame has 6"}));
    AliasPlan q = PlanAliases(Deferred());
    REQUIRE(q.slotOf.size() == 6u);
    REQUIRE(q.slotBytes.size() == 5u);
    q.slotOf[2] = 7u;
    CHECK(ValidateAliases(Deferred(), q) == Lines({"target 2 is in slot 7, the plan has 5"}));
    q.slotOf[2] = 5u;   // one past the last slot: slots are 0 to 4
    CHECK(ValidateAliases(Deferred(), q) == Lines({"target 2 is in slot 5, the plan has 5"}));
}

FRG_TEST("A slot smaller than a target, or a total that is not the slots' sum, is reported",
         "A slot sized for its first occupant only: the lighting target would be bound to 8294400 bytes and write 16588800.",
         "Each target's bytes against its slot's; the slots summed against totalBytes.")
{
    AliasPlan p = PlanAliases(Deferred());
    REQUIRE(p.slotBytes.size() == 5u);
    p.slotBytes[0] = 8294400u;
    CHECK(ValidateAliases(Deferred(), p) ==
          Lines({"slot 0 holds 8294400 bytes, target 4 needs 16588800",
                 "the plan's total is 58579200 bytes, its slots add to 50284800"}));
}

FRG_TEST("Targets of one slot live in one pass, and a loading target that shares, are reported",
         "Two targets in one slot in the same pass write over each other; a history target sharing a slot reads, next "
         "frame, what the slot's last occupant wrote, even when it is the slot's first occupant.",
         "Each pair in one slot: the first pass both are live in; each loading target with each other target of its slot.")
{
    const std::vector<TargetLifetime> t = Deferred();
    AliasPlan p = PlanAliases(t);
    REQUIRE(p.slotOf.size() == 6u);
    p.slotOf[3] = 0u;   // the occlusion, passes 1 to 2, into the slot of the albedo (0 to 1) and the lighting (2 to 3)
    CHECK(ValidateAliases(t, p) == Lines({"targets 0 and 3 share slot 0 and are both live in pass 1",
                                          "targets 3 and 4 share slot 0 and are both live in pass 2"}));
    AliasPlan q = PlanAliases(t);
    q.slotOf[5] = 0u;   // the history, pass 3, into slot 0, with the albedo and the lighting
    CHECK(ValidateAliases(t, q) ==
          Lines({"targets 4 and 5 share slot 0 and are both live in pass 3", "target 5 loads what it held last frame, and slot 0 holds target 0 too",
                 "target 5 loads what it held last frame, and slot 0 holds target 4 too"}));
}

FRG_TEST("On the GPU: images placed by the plan in shared memory each keep what they hold while they are live",
         "Three 64 x 64 targets, passes 0 to 1, 1 to 2 and 2 to 3, each its own bytes as the GPU asks; the plan puts the "
         "first and the last in one slot. Pass 0 clears the first to red, pass 1 copies it into the second, pass 2 clears "
         "the third to green: the second still holds red, the third green.",
         "Memory per slot of slotBytes, each image bound at offset 0 of its slot's; a barrier before the third is written, "
         "since its memory is the first's.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit({}, false, true);
        const VkDevice d = kit->gpu.device.Handle();
        VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ii.imageType = VK_IMAGE_TYPE_2D;
        ii.format = VK_FORMAT_R8G8B8A8_UNORM;
        ii.extent = {64u, 64u, 1u};
        ii.mipLevels = ii.arrayLayers = 1u;
        ii.samples = VK_SAMPLE_COUNT_1_BIT;
        ii.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        VkImage images[3]{};
        std::vector<TargetLifetime> lives;
        uint32_t typeBits = ~0u;
        for (uint32_t k = 0; k < 3u; ++k)
        {
            REQUIRE(vkCreateImage(d, &ii, nullptr, &images[k]) == VK_SUCCESS);
            VkMemoryRequirements r;
            vkGetImageMemoryRequirements(d, images[k], &r);
            lives.push_back(Life(k, k + 1u, r.size));
            typeBits &= r.memoryTypeBits;
        }
        const AliasPlan plan = PlanAliases(lives);
        REQUIRE(plan.slotOf == std::vector<uint32_t>({0u, 1u, 0u}));
        REQUIRE(ValidateAliases(lives, plan).empty());
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(kit->gpu.device.PhysicalHandle(), &mp);
        uint32_t type = 0u;
        while (type < mp.memoryTypeCount && !(typeBits & (1u << type))) ++type;
        REQUIRE(type < mp.memoryTypeCount);
        std::vector<VkDeviceMemory> slots;
        for (const VkDeviceSize bytes : plan.slotBytes)
        {
            VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
            ai.allocationSize = bytes;
            ai.memoryTypeIndex = type;
            VkDeviceMemory m{};
            REQUIRE(vkAllocateMemory(d, &ai, nullptr, &m) == VK_SUCCESS);
            slots.push_back(m);
        }
        for (uint32_t k = 0; k < 3u; ++k) REQUIRE(vkBindImageMemory(d, images[k], slots[plan.slotOf[k]], 0u) == VK_SUCCESS);
        Buffer second = FRG::Test::MakeBuffer(*kit, 64u * 64u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        Buffer third = FRG::Test::MakeBuffer(*kit, 64u * 64u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached);
        const VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        auto layout = [&](VkCommandBuffer cb, VkImage image, VkImageLayout from, VkImageLayout to, VkPipelineStageFlags2 srcStage,
                          VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage, VkAccessFlags2 dstAccess) {
            VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
            b.srcStageMask = srcStage;
            b.srcAccessMask = srcAccess;
            b.dstStageMask = dstStage;
            b.dstAccessMask = dstAccess;
            b.oldLayout = from;
            b.newLayout = to;
            b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            b.image = image;
            b.subresourceRange = range;
            VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
            dep.imageMemoryBarrierCount = 1u;
            dep.pImageMemoryBarriers = &b;
            vkCmdPipelineBarrier2(cb, &dep);
        };
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            const VkPipelineStageFlags2 T = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT;
            // pass 0: the first cleared to red
            layout(cb, images[0], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, 0u, T,
                   VK_ACCESS_2_TRANSFER_WRITE_BIT);
            const VkClearColorValue red{{1.0f, 0.0f, 0.0f, 1.0f}}, green{{0.0f, 1.0f, 0.0f, 1.0f}};
            vkCmdClearColorImage(cb, images[0], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &red, 1u, &range);
            // pass 1: the first copied into the second
            layout(cb, images[0], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, T, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                   T, VK_ACCESS_2_TRANSFER_READ_BIT);
            layout(cb, images[1], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_2_NONE, 0u, T,
                   VK_ACCESS_2_TRANSFER_WRITE_BIT);
            VkImageCopy copy{};
            copy.srcSubresource = copy.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
            copy.extent = {64u, 64u, 1u};
            vkCmdCopyImage(cb, images[0], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, images[1], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &copy);
            // pass 2: the third, in the first's memory, after the first's last read
            layout(cb, images[2], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, T, VK_ACCESS_2_TRANSFER_READ_BIT, T,
                   VK_ACCESS_2_TRANSFER_WRITE_BIT);
            vkCmdClearColorImage(cb, images[2], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &green, 1u, &range);
            // both read back
            layout(cb, images[1], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, T, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                   T, VK_ACCESS_2_TRANSFER_READ_BIT);
            layout(cb, images[2], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, T, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                   T, VK_ACCESS_2_TRANSFER_READ_BIT);
            VkBufferImageCopy region{};
            region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
            region.imageExtent = {64u, 64u, 1u};
            vkCmdCopyImageToBuffer(cb, images[1], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, second.Handle(), 1u, &region);
            vkCmdCopyImageToBuffer(cb, images[2], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, third.Handle(), 1u, &region);
            VkMemoryBarrier2 host{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
            host.srcStageMask = T;
            host.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
            host.dstStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
            host.dstAccessMask = VK_ACCESS_2_HOST_READ_BIT;
            VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
            dep.memoryBarrierCount = 1u;
            dep.pMemoryBarriers = &host;
            vkCmdPipelineBarrier2(cb, &dep);
        });
        const std::vector<uint32_t> a = FRG::Test::Words(second, 64u * 64u), b = FRG::Test::Words(third, 64u * 64u);
        size_t notRed = 0u, notGreen = 0u;
        for (size_t k = 0; k < a.size(); ++k)
        {
            notRed += a[k] != 0xFF0000FFu ? 1u : 0u;
            notGreen += b[k] != 0xFF00FF00u ? 1u : 0u;
        }
        CHECK_MESSAGE(notRed == 0u, notRed << " of the second's pixels are not red");
        CHECK_MESSAGE(notGreen == 0u, notGreen << " of the third's pixels are not green");
        for (VkImage image : images) vkDestroyImage(d, image, nullptr);
        for (VkDeviceMemory m : slots) vkFreeMemory(d, m, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
