// Lesson 66's traces, each with a check for every state its comments claim (maintainer/tools/traces.py 66 runs them).
// The page's code is the lines that are not CHECK, WRONG or //~ lines. Wrong versions: renders/variants.py.
#include <FrameGraph/RenderGraph.hpp>
#include "trace_support.hpp"

#include <optional>
#include <vector>

using namespace FRG::FrameGraph;

namespace
{
bool Row(const StageAccess& r, VkPipelineStageFlags2 stage, VkAccessFlags2 access, VkImageLayout layout)
{
    return r.stage == stage && r.access == access && r.layout == layout;
}
bool Is(const Barrier& b, VkPipelineStageFlags2 srcStage, VkAccessFlags2 srcAccess, VkPipelineStageFlags2 dstStage,
        VkAccessFlags2 dstAccess, VkImageLayout oldLayout, VkImageLayout newLayout)
{
    return b.srcStage == srcStage && b.srcAccess == srcAccess && b.dstStage == dstStage && b.dstAccess == dstAccess &&
           b.oldLayout == oldLayout && b.newLayout == newLayout;
}
// Step 10's further cases, in the table's order: the proposed barrier is the required one with one or two fields changed.
std::vector<bool> OverbroadCases()
{
    const Barrier b = *BarrierFor(Usage::ColourAttachment, Usage::SampledTexture);
    const Barrier depth = *BarrierFor(Usage::DepthAttachment, Usage::SampledTexture);
    const Barrier copied = *BarrierFor(Usage::TransferDest, Usage::StorageRead);
    const Barrier stored = *BarrierFor(Usage::StorageWrite, Usage::SampledTexture);
    std::vector<bool> r;
    Barrier p = b; p.dstAccess = VK_ACCESS_2_MEMORY_READ_BIT; r.push_back(BarrierIsOverbroad(p, b));
    p = b; p.srcAccess = VK_ACCESS_2_MEMORY_WRITE_BIT; r.push_back(BarrierIsOverbroad(p, b));
    p = b; p.dstAccess = VK_ACCESS_2_MEMORY_WRITE_BIT; r.push_back(BarrierIsOverbroad(p, b));
    p = b; p.dstStage = VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT; r.push_back(BarrierIsOverbroad(p, b));
    p = b; p.dstAccess = VK_ACCESS_2_SHADER_READ_BIT; r.push_back(BarrierIsOverbroad(p, b));
    p = b; p.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; r.push_back(BarrierIsOverbroad(p, b));
    p = b; p.srcStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; p.dstAccess = 0u; r.push_back(BarrierIsOverbroad(p, b));
    p = b; p.srcStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT; p.dstStage = VK_PIPELINE_STAGE_2_NONE; r.push_back(BarrierIsOverbroad(p, b));
    p = depth; p.srcStage = VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT; r.push_back(BarrierIsOverbroad(p, depth));
    p = copied; p.srcStage = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT; r.push_back(BarrierIsOverbroad(p, copied));
    p = copied; p.dstStage = VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT; r.push_back(BarrierIsOverbroad(p, copied));
    p = copied; p.dstAccess = VK_ACCESS_2_SHADER_READ_BIT; r.push_back(BarrierIsOverbroad(p, copied));
    p = stored; p.srcAccess = VK_ACCESS_2_SHADER_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT; r.push_back(BarrierIsOverbroad(p, stored));
    p = stored; p.srcAccess = VK_ACCESS_2_SHADER_READ_BIT; r.push_back(BarrierIsOverbroad(p, stored));
    return r;
}
const std::vector<bool> kOverbroadTable{true, true, false, true, true, false, false, false, true, true, false, true, true, false};
// the "Need a reminder?" boxes of Steps 8 and 10: their numbers, checked by the compiler
static_assert((0b0110 & 0b0011) == 0b0010 && (0b0100 | 0b0001) == 0b0101);
static_assert((0b0111 & ~0b0101) == 0b0010);
static_assert((0b0110 & 0b0100) == 0b0100 && (0b0110 & 0b0101) != 0b0101 && (0b0110 & 0) == 0);
} // namespace

TRACE(byhand_step1_table)
{
    // Step 1's table (diagrams.py table()), row by row, against the answer's StageAccessFor; Step 7: "every field of all
    // eight rows", the exact bits
    CHECK(Row(StageAccessFor(Usage::ColourAttachment), VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
              VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL));
    CHECK(Row(StageAccessFor(Usage::DepthAttachment), VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
              VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
              VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL));
    CHECK(Row(StageAccessFor(Usage::SampledTexture), VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
              VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL));
    CHECK(Row(StageAccessFor(Usage::StorageRead), VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT,
              VK_IMAGE_LAYOUT_GENERAL));
    CHECK(Row(StageAccessFor(Usage::StorageWrite), VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
              VK_IMAGE_LAYOUT_GENERAL));
    CHECK(Row(StageAccessFor(Usage::TransferSource), VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_READ_BIT,
              VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL));
    CHECK(Row(StageAccessFor(Usage::TransferDest), VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
              VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL));
    CHECK(Row(StageAccessFor(Usage::Present), VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, 0u, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR));
    // "An empty StageAccess for a value outside the enum"
    CHECK(Row(StageAccessFor(static_cast<Usage>(99)), 0u, 0u, VK_IMAGE_LAYOUT_UNDEFINED));
    // the table's amber rows, "a usage that writes": the four whose access has a bit of kWriteAccesses
    int writes = 0;
    for (int u = 0; u < 8; ++u) writes += (StageAccessFor(static_cast<Usage>(u)).access & kWriteAccesses) != 0u;
    CHECK(writes == 4);
    // the halves figure: ColourAttachment then SampledTexture
    CHECK(Is(*BarrierFor(Usage::ColourAttachment, Usage::SampledTexture), VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
             VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
             VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL));
}

TRACE(byhand_step5_bits)
{
    // Step 5's table: ALL_COMMANDS & COLOR_ATTACHMENT_OUTPUT is 0
    CHECK((VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT & VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT) == 0u);
    // the header's kReadAccesses and kWriteAccesses: every read and every write of the table's rows, and MEMORY_READ/_WRITE
    VkAccessFlags2 reads = 0u, writesSeen = 0u;
    for (int u = 0; u < 8; ++u)
    {
        const VkAccessFlags2 a = StageAccessFor(static_cast<Usage>(u)).access;
        reads |= a & ~kWriteAccesses;
        writesSeen |= a & kWriteAccesses;
    }
    CHECK((reads | VK_ACCESS_2_MEMORY_READ_BIT) == kReadAccesses);
    CHECK((writesSeen | VK_ACCESS_2_MEMORY_WRITE_BIT) == kWriteAccesses);
}

TRACE(step7_rows)
{
    StageAccess sampled = StageAccessFor(Usage::SampledTexture);
        // FRAGMENT_SHADER, SHADER_SAMPLED_READ, SHADER_READ_ONLY_OPTIMAL
    CHECK(Row(sampled, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL));
    StageAccess colour = StageAccessFor(Usage::ColourAttachment);
        // COLOR_ATTACHMENT_OUTPUT, COLOR_ATTACHMENT_READ | COLOR_ATTACHMENT_WRITE, COLOR_ATTACHMENT_OPTIMAL
    CHECK(Row(colour, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
              VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL));
    StageAccess present = StageAccessFor(Usage::Present);
        // COLOR_ATTACHMENT_OUTPUT, 0 (no access), PRESENT_SRC_KHR
    CHECK(Row(present, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, 0u, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR));
}

TRACE(step8_needs)
{
    bool twoCopiesIn = NeedsBarrier(Usage::TransferDest, Usage::TransferDest);         // true: write after write
    CHECK(twoCopiesIn);
    WRONG("needs_same_usage_none", !twoCopiesIn);
    bool twoSamples = NeedsBarrier(Usage::SampledTexture, Usage::SampledTexture);      // false: two reads, one layout
    CHECK(!twoSamples);
    WRONG("needs_any_access", twoSamples);
    bool copyThenSample = NeedsBarrier(Usage::TransferSource, Usage::SampledTexture);  // true: the layout changes
    CHECK(copyThenSample);
    WRONG("needs_layouts_ignored", !copyThenSample);
}

TRACE(byhand_step8_cases)
{
    // the further cases
    CHECK(NeedsBarrier(Usage::StorageRead, Usage::StorageWrite));
    WRONG("needs_earlier_write_only", !NeedsBarrier(Usage::StorageRead, Usage::StorageWrite));
    CHECK(NeedsBarrier(Usage::StorageWrite, Usage::StorageRead));
    WRONG("needs_later_write_only", !NeedsBarrier(Usage::StorageWrite, Usage::StorageRead));
    CHECK(NeedsBarrier(Usage::ColourAttachment, Usage::SampledTexture));
    CHECK(NeedsBarrier(Usage::ColourAttachment, Usage::ColourAttachment));
    CHECK(NeedsBarrier(Usage::DepthAttachment, Usage::DepthAttachment));
    CHECK(NeedsBarrier(Usage::StorageWrite, Usage::StorageWrite));
    CHECK(NeedsBarrier(Usage::StorageRead, Usage::SampledTexture));
    CHECK(StageAccessFor(Usage::StorageRead).layout == VK_IMAGE_LAYOUT_GENERAL);
    CHECK(!NeedsBarrier(Usage::StorageRead, Usage::StorageRead));
    CHECK(!NeedsBarrier(Usage::TransferSource, Usage::TransferSource));
    CHECK(!NeedsBarrier(Usage::Present, Usage::Present));
    // the contract, over all 64 pairs: a write on either side, or the layouts differ
    bool all = true;
    for (int x = 0; x < 8; ++x)
        for (int y = 0; y < 8; ++y)
        {
            const StageAccess a = StageAccessFor(static_cast<Usage>(x)), b = StageAccessFor(static_cast<Usage>(y));
            all = all && NeedsBarrier(static_cast<Usage>(x), static_cast<Usage>(y)) ==
                             (((a.access | b.access) & kWriteAccesses) != 0u || a.layout != b.layout);
        }
    CHECK(all);
}

TRACE(step9_barrier)
{
    std::optional<Barrier> b = BarrierFor(Usage::ColourAttachment, Usage::SampledTexture);
        // source: COLOR_ATTACHMENT_OUTPUT, COLOR_ATTACHMENT_WRITE (the colour read left out)
        // destination: FRAGMENT_SHADER, SHADER_SAMPLED_READ
        // layouts: COLOR_ATTACHMENT_OPTIMAL to SHADER_READ_ONLY_OPTIMAL
    CHECK(b.has_value() && Is(*b, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                              VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL));
    WRONG("barrier_reads_in_source", b->srcAccess == (VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT));
    std::optional<Barrier> none = BarrierFor(Usage::SampledTexture, Usage::SampledTexture);
        // empty: no barrier is needed
    CHECK(!none.has_value());
}

TRACE(byhand_step9_cases)
{
    // the further cases
    const std::optional<Barrier> afterRead = BarrierFor(Usage::TransferSource, Usage::SampledTexture);
    CHECK(afterRead && afterRead->srcStage == VK_PIPELINE_STAGE_2_COPY_BIT && afterRead->srcAccess == 0u);
    const std::optional<Barrier> intoLoad = BarrierFor(Usage::SampledTexture, Usage::ColourAttachment);
    CHECK(intoLoad && intoLoad->dstAccess == (VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT));
    WRONG("barrier_dst_writes_only", intoLoad->dstAccess == VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    CHECK(BarrierFor(Usage::TransferDest, Usage::TransferDest).has_value());
    // the contract, over all 64 pairs
    bool all = true;
    for (int x = 0; x < 8; ++x)
        for (int y = 0; y < 8; ++y)
        {
            const Usage u = static_cast<Usage>(x), v = static_cast<Usage>(y);
            const StageAccess a = StageAccessFor(u), c = StageAccessFor(v);
            const std::optional<Barrier> got = BarrierFor(u, v);
            all = all && got.has_value() == NeedsBarrier(u, v) &&
                  (!got || Is(*got, a.stage, a.access & kWriteAccesses, c.stage, c.access, a.layout, c.layout));
        }
    CHECK(all);
}

TRACE(step10_overbroad)
{
    Barrier required = *BarrierFor(Usage::ColourAttachment, Usage::SampledTexture);
    Barrier wide = required;
    wide.srcStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    wide.dstStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    bool wideOver = BarrierIsOverbroad(wide, required);       // true: it covers every stage, and differs
    CHECK(wideOver);
    WRONG("over_all_commands_plain", !wideOver);
    bool sameOver = BarrierIsOverbroad(required, required);   // false: nothing differs
    CHECK(!sameOver);
    Barrier narrow = required;
    narrow.dstAccess = 0u;
    bool narrowOver = BarrierIsOverbroad(narrow, required);   // false: the sampled read is missing, so it is wrong, not wide
    CHECK(!narrowOver);
    WRONG("over_differs_only", narrowOver);
}

TRACE(byhand_step10_cases)
{
    // the further cases, the table's order
    const std::vector<bool> got = OverbroadCases();
    CHECK(got == kOverbroadTable);
    WRONG("over_layouts_compared", got[5]);                    // the UNDEFINED case
    WRONG("over_shader_read_everything", got[13]);             // the last case
    WRONG("over_graphics_vertex", got == kOverbroadTable);     // no case changes
    // "Also required": SHADER_WRITE alone in place of SHADER_STORAGE_WRITE covers it and differs from it
    const Barrier stored = *BarrierFor(Usage::StorageWrite, Usage::SampledTexture);
    Barrier p = stored;
    p.srcAccess = VK_ACCESS_2_SHADER_WRITE_BIT;
    CHECK(BarrierIsOverbroad(p, stored));
    // no row of the table has the vertex stage, so no required barrier holds it
    bool vertex = false;
    for (int u = 0; u < 8; ++u) vertex = vertex || (StageAccessFor(static_cast<Usage>(u)).stage & VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT) != 0u;
    CHECK(!vertex);
}
