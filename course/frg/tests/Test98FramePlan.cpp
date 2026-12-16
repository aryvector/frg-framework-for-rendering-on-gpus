/**
 * @file    Test98FramePlan.cpp
 * @brief   Lesson 98. One plan for a whole frame: the passes that run, each resource's life, and memory.
 */
#include "TestSupport.hpp"
#include "GpuKit.hpp"
#include <FrameGraph/FramePlan.hpp>

#include <algorithm>
#include <string>
#include <vector>

using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::FrameGraph;

namespace
{
PassDescription P(const char* name, std::vector<ResourceUse> uses) { return {name, std::move(uses)}; }
ResourceUse R(uint32_t r)  { return {r, Access::Read}; }
ResourceUse W(uint32_t r)  { return {r, Access::Write}; }
ResourceUse RW(uint32_t r) { return {r, Access::ReadWrite}; }
bool Has(const std::vector<uint32_t>& v, uint32_t x) { return std::find(v.begin(), v.end(), x) != v.end(); }

// The lesson's frame. Resources: 0 gradient, 1 mask, 2 debug, 3 scene, 4 legend.
enum : uint32_t { kGradient, kMask, kDebug, kScene, kLegend };
std::vector<PassDescription> LessonFrame()
{
    return {P("gradient", {W(kGradient)}),
            P("mask",     {W(kMask)}),
            P("debug",    {R(kGradient), W(kDebug)}),          // nothing reads kDebug
            P("combine",  {R(kGradient), R(kMask), W(kScene)}),
            P("legend",   {R(kGradient), R(kMask), W(kLegend)})};
}
const std::vector<VkDeviceSize> kBytes(5, 65536u);   // 128 x 128 RGBA8, as lavapipe asked (Lesson 98, Step 2)
using Lines = std::vector<std::string>;
// A plan read resource by resource: its vectors sized first, so that a plan not yet filled in fails here instead of
// reading past a vector and stopping every test after it (the tests run in one process).
#define REQUIRE_PLAN_SIZE(plan, n)                                                                                         \
    REQUIRE_MESSAGE(((plan).used.size() == (n) && (plan).lifetimes.size() == (n) && (plan).slotOf.size() == (n)),        \
                    "the plan's used, lifetimes and slotOf must each have " << (n) << " entries, one per resource")
} // namespace

TEST_SUITE("L98") {

FRG_TEST("A pass whose result nobody reads is culled",
         "The debug pass writes a target that no pass reads and that is not an "
         "output. Running it costs time and a target's memory for nothing.",
         "Walk backwards from the outputs; a pass is live only if it writes "
         "something still needed.")
{
    const auto live = LivePasses(LessonFrame(), {kScene, kLegend}, {});
    CHECK_FALSE(Has(live, 2u));
    CHECK(live == std::vector<uint32_t>{0u, 1u, 3u, 4u});
}

FRG_TEST("Culling is transitive",
         "A pass that only feeds a culled pass is dead too. Checking each pass "
         "against its immediate readers alone leaves whole dead chains running.",
         "Only live passes add their reads to the needed set.")
{
    const std::vector<PassDescription> passes{
        P("a", {W(0u)}), P("b", {R(0u), W(1u)}), P("c", {R(1u), W(2u)}),   // a -> b -> c, c unused
        P("out", {W(3u)})};
    CHECK(LivePasses(passes, {3u}, {}) == std::vector<uint32_t>{3u});
}

FRG_TEST("A pass with side effects runs even if nothing reads it",
         "A readback or a timestamp query writes nothing the graph can see being "
         "read, and must run anyway. The graph cannot know that; you tell it.",
         "sideEffectPasses are live unconditionally, and their reads keep their "
         "producers alive.")
{
    const std::vector<PassDescription> passes{P("produce", {W(0u)}), P("readback", {R(0u)}), P("out", {W(1u)})};
    const auto live = LivePasses(passes, {1u}, {1u});
    CHECK(Has(live, 0u));
    CHECK(Has(live, 1u));
}

FRG_TEST("A write that is overwritten before anyone reads it is dead",
         "Two passes write the same target and only the second one's value is "
         "read. The first pass's work is thrown away, every frame.",
         "A pure write drops the resource from the needed set before the pass's "
         "reads are added.")
{
    const std::vector<PassDescription> passes{P("first", {W(0u)}), P("second", {W(0u)}), P("read", {R(0u), W(1u)})};
    const auto live = LivePasses(passes, {1u}, {});
    CHECK_FALSE(Has(live, 0u));
    CHECK(Has(live, 1u));
}

FRG_TEST("An in-place pass keeps its producer alive",
         "A pass that declares a read and a pure write of the same target — an "
         "in-place filter — needs the value an earlier pass wrote. Drop the write "
         "after adding the read, instead of before, and that producer is culled.",
         "For each live pass: first drop what it only writes, then add what it reads.")
{
    const std::vector<PassDescription> passes{P("render", {W(0u)}), P("filter", {R(0u), W(0u)})};
    CHECK(LivePasses(passes, {0u}, {}) == std::vector<uint32_t>{0u, 1u});
}

FRG_TEST("A read-modify-write keeps its producer alive",
         "Blending onto a target reads what is there. Unlike a pure write, it "
         "needs the value an earlier pass wrote.",
         "ReadWrite adds the resource to the needed set.")
{
    const std::vector<PassDescription> passes{P("clear", {W(0u)}), P("blend", {RW(0u)})};
    CHECK(LivePasses(passes, {0u}, {}) == std::vector<uint32_t>{0u, 1u});
    // the read-modify-written resource not itself an output: only its read keeps its producer
    const std::vector<PassDescription> accumulate{P("produce", {W(0u)}), P("accumulate", {RW(0u), W(1u)})};
    CHECK(LivePasses(accumulate, {1u}, {}) == std::vector<uint32_t>{0u, 1u});
}

FRG_TEST("The plan runs the live passes and uses only what they touch",
         "The culled debug pass must not appear in the order, and its target "
         "needs no memory at all.",
         "order is the live passes; used is false for anything no live pass touches.")
{
    const FramePlan plan = PlanFrame(LessonFrame(), {kScene, kLegend}, {}, {}, kBytes);
    CHECK(plan.order == std::vector<uint32_t>{0u, 1u, 3u, 4u});
    REQUIRE_PLAN_SIZE(plan, 5u);
    CHECK_FALSE(plan.used[kDebug]);
    CHECK(plan.slotOf[kDebug] == UINT32_MAX);
}

FRG_TEST("Lifetimes are positions in the live order",
         "A culled pass must not stretch a lifetime. The gradient is read last by "
         "the legend, the fourth live pass — position 3, not index 4.",
         "Lesson 65's ResourceLifetimes over the plan's order.")
{
    const FramePlan plan = PlanFrame(LessonFrame(), {kScene, kLegend}, {}, {}, kBytes);
    REQUIRE_PLAN_SIZE(plan, 5u);
    CHECK(plan.lifetimes[kGradient].firstPass == 0u);
    CHECK(plan.lifetimes[kGradient].lastPass == 3u);
    CHECK(plan.lifetimes[kScene].firstPass == 2u);
}

FRG_TEST("An output lives to the end of the frame",
         "The scene is last written by the combine pass, but it is read after the "
         "frame, by presentation. Ending its life at its last write lets the legend, "
         "written later, be given the scene's memory — and overwrite the finished "
         "image. Measured in the lesson (layer 1.4.357, lavapipe): the scene read back held the legend's pixels, all 16384.",
         "Set every output's lastPass to the final position in the order.")
{
    const FramePlan plan = PlanFrame(LessonFrame(), {kScene, kLegend}, {}, {}, kBytes);
    REQUIRE_PLAN_SIZE(plan, 5u);
    CHECK(plan.lifetimes[kScene].lastPass == 3u);
    CHECK(plan.slotOf[kLegend] != plan.slotOf[kScene]);
}

FRG_TEST("A history resource never shares memory",
         "Last frame's image, read at the start of this one, must survive the gap "
         "between frames. Any other target placed in its memory destroys it.",
         "history resources load their previous contents; Lesson 94's planner "
         "gives such a target a slot of its own.")
{
    const std::vector<PassDescription> passes{P("reproject", {R(0u), W(1u)}), P("store", {R(1u), W(0u)}),
                                              P("other", {W(2u)})};
    const FramePlan plan = PlanFrame(passes, {0u, 2u}, {}, {0u}, std::vector<VkDeviceSize>(3, 4096u));
    REQUIRE_PLAN_SIZE(plan, 3u);
    CHECK(plan.lifetimes[0u].loadsPreviousContents);
    CHECK(plan.slotOf[0u] != plan.slotOf[1u]);
    CHECK(plan.slotOf[0u] != plan.slotOf[2u]);
}

FRG_TEST("The lesson's frame fits in four targets' memory",
         "Lesson 98, Step 2: the debug view culled, the gradient and the mask read until the last pass, the scene and the "
         "legend live together at the end: slots 0, 1, none, 2, 3, and every pixel of the scene no channel more than 1 "
         "(of 0 to 255) from right.",
         "PlanAliases over the four used resources' lives, the outputs to the end.")
{
    const FramePlan plan = PlanFrame(LessonFrame(), {kScene, kLegend}, {}, {}, kBytes);
    REQUIRE_PLAN_SIZE(plan, 5u);
    CHECK(plan.slotOf == std::vector<uint32_t>({0u, 1u, UINT32_MAX, 2u, 3u}));
    CHECK(plan.slotBytes.size() == 4u);
    CHECK(plan.totalBytes == 4u * 65536u);
    CHECK(ValidateFrame(LessonFrame(), plan, {kScene, kLegend}, {}).empty());
}

FRG_TEST("Reading something no pass wrote is reported",
         "A pass reads a target that no earlier live pass writes and that is not "
         "history. It will read whatever the memory last held — often another "
         "target's pixels, in an aliased frame.",
         "Walk the order, tracking what has been written; history counts as written.")
{
    const std::vector<PassDescription> passes{P("use", {R(0u), W(1u)})};
    const FramePlan plan = PlanFrame(passes, {1u}, {}, {}, std::vector<VkDeviceSize>(2, 4096u));
    CHECK(ValidateFrame(passes, plan, {1u}, {}) == Lines({"pass 'use' reads resource 0, which no live pass before it writes"}));
    CHECK(ValidateFrame(passes, plan, {1u}, {0u}).empty());   // history: written last frame
    // A pass that reads what it writes reads it before it writes it: its own write does not count as before it.
    const std::vector<PassDescription> inPlace{P("filter", {R(0u), W(0u)}), P("out", {R(0u), W(1u)})};
    const FramePlan f = PlanFrame(inPlace, {1u}, {}, {}, std::vector<VkDeviceSize>(2, 4096u));
    CHECK(ValidateFrame(inPlace, f, {1u}, {}) == Lines({"pass 'filter' reads resource 0, which no live pass before it writes"}));
    const std::vector<PassDescription> blend{P("blend", {RW(0u)}), P("out", {R(0u), W(1u)})};
    const FramePlan b = PlanFrame(blend, {1u}, {}, {}, std::vector<VkDeviceSize>(2, 4096u));
    CHECK(ValidateFrame(blend, b, {1u}, {}) == Lines({"pass 'blend' reads resource 0, which no live pass before it writes"}));
}

FRG_TEST("Sharing the lesson's memory the wrong way is caught",
         "A plan whose legend shares the scene's slot runs with no error from layer 1.4.357 "
         "(the lesson's measuring program, errors only): the barriers are right; the plan is wrong. "
         "ValidateFrame is the only thing that can say so before the GPU does.",
         "Each pair of used resources in one slot, their lives derived again from the passes: both live in one pass is "
         "the problem, named with that pass.")
{
    FramePlan plan = PlanFrame(LessonFrame(), {kScene, kLegend}, {}, {}, kBytes);
    plan.slotOf[kLegend] = plan.slotOf[kScene];
    CHECK(ValidateFrame(LessonFrame(), plan, {kScene, kLegend}, {}) ==
          Lines({"resources 3 and 4 share slot 2 and are both live in pass 'legend'"}));
}

FRG_TEST("A plan is checked against lifetimes derived again, not its own",
         "A plan whose output dies at its last write gives the legend the scene's "
         "memory, and its own lifetimes agree with that — so a validator that trusts "
         "them finds nothing. Measured in the lesson: such a plan gave the legend the scene's memory, and "
         "the legend overwrote the finished image on lavapipe.",
         "Derive the lifetimes again from the passes, outputs and history inside "
         "ValidateFrame.")
{
    FramePlan plan = PlanFrame(LessonFrame(), {kScene, kLegend}, {}, {}, kBytes);
    plan.lifetimes[kScene].lastPass = 2u;          // the mistake, made consistently
    plan.slotOf[kLegend] = plan.slotOf[kScene];    // and the memory it frees, reused
    CHECK(ValidateFrame(LessonFrame(), plan, {kScene, kLegend}, {}) ==
          Lines({"resources 3 and 4 share slot 2 and are both live in pass 'legend'"}));
}

FRG_TEST("An output no live pass writes, a history resource that shares, and a plan of the wrong length are reported",
         "An output written by no pass leaves the frame's result whatever its memory held; a history resource that shares "
         "loses last frame's image; a plan made for another frame cannot be read resource by resource.",
         "The outputs against what the live passes wrote; each history resource against the others of its slot; the lengths "
         "first.")
{
    const std::vector<PassDescription> passes{P("a", {W(0u)})};
    const FramePlan plan = PlanFrame(passes, {0u}, {}, {}, std::vector<VkDeviceSize>(2, 4096u));
    REQUIRE_PLAN_SIZE(plan, 2u);
    CHECK(ValidateFrame(passes, plan, {0u, 1u}, {}) == Lines({"output 1 is written by no live pass"}));
    const std::vector<PassDescription> h{P("reproject", {R(0u), W(1u)}), P("store", {R(1u), W(0u)}), P("other", {W(2u)})};
    FramePlan q = PlanFrame(h, {0u, 2u}, {}, {0u}, std::vector<VkDeviceSize>(3, 4096u));
    q.slotOf[2] = q.slotOf[0];
    CHECK(ValidateFrame(h, q, {0u, 2u}, {0u}) ==
          Lines({"resources 0 and 2 share slot " + std::to_string(q.slotOf[0]) + " and are both live in pass 'other'",
                 "history resource 0 shares slot " + std::to_string(q.slotOf[0]) + " with resource 2: what it held last frame is lost"}));
    // the same frame with the history resource numbered after the one it shares with: every pair, not only later ones
    const std::vector<PassDescription> h2{P("reproject", {R(2u), W(1u)}), P("store", {R(1u), W(2u)}), P("other", {W(0u)})};
    FramePlan q2 = PlanFrame(h2, {2u, 0u}, {}, {2u}, std::vector<VkDeviceSize>(3, 4096u));
    REQUIRE_PLAN_SIZE(q2, 3u);
    q2.slotOf[0] = q2.slotOf[2];
    CHECK(ValidateFrame(h2, q2, {2u, 0u}, {2u}) ==
          Lines({"resources 0 and 2 share slot " + std::to_string(q2.slotOf[2]) + " and are both live in pass 'other'",
                 "history resource 2 shares slot " + std::to_string(q2.slotOf[2]) + " with resource 0: what it held last frame is lost"}));
    FramePlan r = PlanFrame(LessonFrame(), {kScene, kLegend}, {}, {}, kBytes);
    r.slotOf.pop_back();
    CHECK(ValidateFrame(LessonFrame(), r, {kScene, kLegend}, {}) == Lines({"the plan has 4 resources' slots, used for 5"}));
    FramePlan s = PlanFrame(LessonFrame(), {kScene, kLegend}, {}, {}, kBytes);
    s.lifetimes.pop_back();
    CHECK(ValidateFrame(LessonFrame(), s, {kScene, kLegend}, {}) == Lines({"the plan has 4 resources' lifetimes, used for 5"}));
}

FRG_TEST("A slot the plan lacks, a slot too small, and a pass the frame lacks are reported",
         "Memory is made one block a slot, of the slot's bytes, and each image bound to its slot's block: a slot the plan "
         "does not have is no memory at all, and a slot smaller than its image cannot hold it. A pass the frame does not "
         "have cannot be read, let alone run.",
         "Each used resource's slot below slotBytes.size(), and slotBytes of it at least the resource's bytes; each pass "
         "of the order below passes.size(), checked with the lengths, before anything reads the plan pass by pass.")
{
    FramePlan plan = PlanFrame(LessonFrame(), {kScene, kLegend}, {}, {}, kBytes);
    REQUIRE_PLAN_SIZE(plan, 5u);
    plan.slotOf[kLegend] = 7u;
    CHECK(ValidateFrame(LessonFrame(), plan, {kScene, kLegend}, {}) == Lines({"resource 4 is in slot 7, the plan has 4"}));
    FramePlan small = PlanFrame(LessonFrame(), {kScene, kLegend}, {}, {}, kBytes);
    REQUIRE_PLAN_SIZE(small, 5u);
    REQUIRE(small.slotBytes.size() == 4u);
    small.slotBytes[2] = 32768u;
    CHECK(ValidateFrame(LessonFrame(), small, {kScene, kLegend}, {}) == Lines({"slot 2 holds 32768 bytes, resource 3 needs 65536"}));
    FramePlan far = PlanFrame(LessonFrame(), {kScene, kLegend}, {}, {}, kBytes);
    far.order.push_back(9u);
    CHECK(ValidateFrame(LessonFrame(), far, {kScene, kLegend}, {}) == Lines({"the plan runs pass 9, the frame has 5"}));
}

FRG_TEST("On the GPU: images placed by the frame's plan keep the outputs the passes wrote",
         "Lesson 98, Step 2, in transfers: four passes, two images cleared, each copied into an output; the plan's slots "
         "as memory, each image bound at offset 0 of its slot's. Both outputs hold what was copied into them at the end.",
         "Memory per slot of slotBytes; a barrier before an image's first use, from the slot's last use.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit({}, false, true);
        const VkDevice d = kit->gpu.device.Handle();
        // passes: red into 0, green into 1, 0 copied to 2 (an output), 1 copied to 3 (an output)
        const std::vector<PassDescription> passes{P("red", {W(0u)}), P("green", {W(1u)}), P("copy red", {R(0u), W(2u)}),
                                                  P("copy green", {R(1u), W(3u)})};
        VkImageCreateInfo ii{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        ii.imageType = VK_IMAGE_TYPE_2D;
        ii.format = VK_FORMAT_R8G8B8A8_UNORM;
        ii.extent = {32u, 32u, 1u};
        ii.mipLevels = ii.arrayLayers = 1u;
        ii.samples = VK_SAMPLE_COUNT_1_BIT;
        ii.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        VkImage images[4]{};
        std::vector<VkDeviceSize> bytes;
        uint32_t typeBits = ~0u;
        for (VkImage& image : images)
        {
            REQUIRE(vkCreateImage(d, &ii, nullptr, &image) == VK_SUCCESS);
            VkMemoryRequirements r;
            vkGetImageMemoryRequirements(d, image, &r);
            bytes.push_back(r.size);
            typeBits &= r.memoryTypeBits;
        }
        const FramePlan plan = PlanFrame(passes, {2u, 3u}, {}, {}, bytes);
        REQUIRE(ValidateFrame(passes, plan, {2u, 3u}, {}).empty());
        REQUIRE(plan.slotBytes.size() < 4u);   // something shares
        REQUIRE(plan.slotOf.size() == 4u);
        for (uint32_t k = 0; k < 4u; ++k) REQUIRE_MESSAGE(plan.slotOf[k] < plan.slotBytes.size(), "resource " << k << " has no slot");
        VkPhysicalDeviceMemoryProperties mp;
        vkGetPhysicalDeviceMemoryProperties(kit->gpu.device.PhysicalHandle(), &mp);
        uint32_t type = 0u;
        while (type < mp.memoryTypeCount && !(typeBits & (1u << type))) ++type;
        REQUIRE(type < mp.memoryTypeCount);
        std::vector<VkDeviceMemory> slots;
        for (const VkDeviceSize b : plan.slotBytes)
        {
            VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
            ai.allocationSize = b;
            ai.memoryTypeIndex = type;
            VkDeviceMemory m{};
            REQUIRE(vkAllocateMemory(d, &ai, nullptr, &m) == VK_SUCCESS);
            slots.push_back(m);
        }
        for (uint32_t k = 0; k < 4u; ++k) REQUIRE(vkBindImageMemory(d, images[k], slots[plan.slotOf[k]], 0u) == VK_SUCCESS);
        Buffer outs[2] = {FRG::Test::MakeBuffer(*kit, 32u * 32u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached),
                          FRG::Test::MakeBuffer(*kit, 32u * 32u * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostCached)};
        const VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
        const VkPipelineStageFlags2 T = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT;
        const VkAccessFlags2 RW = VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT;
        auto layout = [&](VkCommandBuffer cb, VkImage image, VkImageLayout from, VkImageLayout to) {
            VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
            b.srcStageMask = T;
            b.srcAccessMask = RW;   // after whatever its slot last did
            b.dstStageMask = T;
            b.dstAccessMask = RW;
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
            const VkClearColorValue colours[2] = {{{1.0f, 0.0f, 0.0f, 1.0f}}, {{0.0f, 1.0f, 0.0f, 1.0f}}};
            VkImageCopy copy{};
            copy.srcSubresource = copy.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
            copy.extent = {32u, 32u, 1u};
            for (const uint32_t p : plan.order)
            {
                if (p < 2u)
                {
                    layout(cb, images[p], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                    vkCmdClearColorImage(cb, images[p], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &colours[p], 1u, &range);
                }
                else
                {
                    const uint32_t from = p - 2u, to = p;
                    layout(cb, images[from], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
                    layout(cb, images[to], VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                    vkCmdCopyImage(cb, images[from], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, images[to], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &copy);
                }
            }
            VkBufferImageCopy region{};
            region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
            region.imageExtent = {32u, 32u, 1u};
            for (uint32_t k = 0; k < 2u; ++k)
            {
                layout(cb, images[2u + k], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
                vkCmdCopyImageToBuffer(cb, images[2u + k], VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, outs[k].Handle(), 1u, &region);
            }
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
        const uint32_t want[2] = {0xFF0000FFu, 0xFF00FF00u};
        for (uint32_t k = 0; k < 2u; ++k)
        {
            const std::vector<uint32_t> px = FRG::Test::Words(outs[k], 32u * 32u);
            const size_t off = size_t(std::count_if(px.begin(), px.end(), [&](uint32_t v) { return v != want[k]; }));
            CHECK_MESSAGE(off == 0u, "output " << 2u + k << ": " << off << " of 1024 pixels not what was copied into it");
        }
        for (VkImage image : images) vkDestroyImage(d, image, nullptr);
        for (VkDeviceMemory m : slots) vkFreeMemory(d, m, nullptr);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

} // TEST_SUITE
