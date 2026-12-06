/**
 * @file    Test61Secondary.cpp
 * @brief   Lesson 61: secondary command buffers. What they inherit, beginning one, the checks before they are run, and
 *          running them inside a primary's dynamic rendering on the GPU, recorded on two threads.
 *
 * @details The course's GPU lacks inheritedQueries, so a secondary cannot run inside any query there: the query checks
 *          are tested with made-up states only, and one GPU test checks that the layer agrees about the missing feature.
 */
#include "GpuKit.hpp"
#include "TestSupport.hpp"
#include <Commands/CommandPoolSet.hpp>
#include <Resources/Image.hpp>
#include <Commands/Secondary.hpp>
#include <Sync/Sync.hpp>

#include <algorithm>
#include <cstring>
#include <thread>

using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::Commands;

TEST_SUITE("L61")
{

namespace {
template <typename T> T Fake(uintptr_t n) { return reinterpret_cast<T>(n); }
InheritedRendering OneColour(VkFormat f = VK_FORMAT_R8G8B8A8_UNORM)
{
    InheritedRendering r;
    r.colorFormats = {f};
    return r;
}
constexpr VkRenderingFlags kSecondaries = VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT;
bool Names(const std::vector<std::string>& messages, const char* vuid)
{
    return std::any_of(messages.begin(), messages.end(), [&](const std::string& m) { return m.find(vuid) != std::string::npos; });
}
} // namespace

FRG_TEST("The rendering a secondary inherits becomes VkCommandBufferInheritanceRenderingInfo",
         "A secondary that draws inside a primary's rendering is recorded before that rendering begins, so it is told the "
         "attachments' formats, samples and view mask instead.",
         "Each field from the description; pColorAttachmentFormats points at its own vector, not a copy.")
{
    InheritedRendering r;
    r.colorFormats = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R16G16B16A16_SFLOAT};
    r.depthFormat = VK_FORMAT_D32_SFLOAT;
    r.stencilFormat = VK_FORMAT_S8_UINT;
    r.samples = VK_SAMPLE_COUNT_4_BIT;
    r.viewMask = 3u;
    const auto i = MakeInheritanceRendering(r);
    CHECK(i.sType == VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_RENDERING_INFO);
    CHECK(i.colorAttachmentCount == 2u);
    CHECK(i.pColorAttachmentFormats == r.colorFormats.data());
    CHECK(i.depthAttachmentFormat == VK_FORMAT_D32_SFLOAT);
    CHECK(i.stencilAttachmentFormat == VK_FORMAT_S8_UINT);
    CHECK(i.rasterizationSamples == VK_SAMPLE_COUNT_4_BIT);
    CHECK(i.viewMask == 3u);
}

FRG_TEST("The queries a secondary may run inside become VkCommandBufferInheritanceInfo",
         "occlusionQueryEnable, queryFlags and pipelineStatistics say which of the primary's queries it may run inside; "
         "the rendering goes in pNext, and with dynamic rendering there is no render pass to name.",
         "occlusion becomes VK_TRUE or VK_FALSE; the flags and statistics as given; pNext the rendering, or null.")
{
    InheritedQueries q;
    q.occlusion = true;
    q.occlusionFlags = VK_QUERY_CONTROL_PRECISE_BIT;
    q.statistics = VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT;
    const auto rendering = MakeInheritanceRendering(OneColour());
    const auto i = MakeInheritanceInfo(q, &rendering);
    CHECK(i.sType == VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO);
    CHECK(i.pNext == &rendering);
    CHECK(i.occlusionQueryEnable == VK_TRUE);
    CHECK(i.queryFlags == VK_QUERY_CONTROL_PRECISE_BIT);
    CHECK(i.pipelineStatistics == VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT);
    CHECK(i.renderPass == VK_NULL_HANDLE);
    const auto outside = MakeInheritanceInfo(InheritedQueries{}, nullptr);
    CHECK(outside.pNext == nullptr);
    CHECK(outside.occlusionQueryEnable == VK_FALSE);
}

FRG_TEST("A secondary that matches the rendering it runs in draws no message",
         "A check that complains about correct use is soon ignored.",
         "Equal counts, formats, samples and view masks, and the rendering's flag: nothing to report.")
{
    InheritedRendering both = OneColour();
    both.depthFormat = VK_FORMAT_D32_SFLOAT;
    CHECK(ValidateSecondaryInRendering(kSecondaries, both, both).empty());
}

FRG_TEST("A rendering begun without CONTENTS_SECONDARY_COMMAND_BUFFERS is reported",
         "A dynamic rendering that runs secondaries must say so when it begins; Lesson 61 measured, with layer 1.4.357 and "
         "a messenger that lets the call through (VK_FALSE), the layer reporting flags-06024 and the driver drawing anyway.",
         "Check primaryFlags for VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT first.")
{
    const auto m = ValidateSecondaryInRendering(0u, OneColour(), OneColour());
    REQUIRE(m.size() == 1u);
    CHECK_MESSAGE(Names(m, "VUID-vkCmdExecuteCommands-flags-06024"), m[0]);
}

FRG_TEST("A rendering begun with any other flag is reported: a secondary is told none",
         "The secondary's inheritance flags must equal the rendering's, CONTENTS_SECONDARY_COMMAND_BUFFERS aside "
         "(VUID-vkCmdExecuteCommands-flags-06026), and MakeInheritanceRendering tells every secondary 0: a rendering begun "
         "SUSPENDING or RESUMING as well cannot run one. Lesson 61 measured the layer reporting 06026 for SUSPENDING.",
         "Any bit of primaryFlags besides CONTENTS_SECONDARY_COMMAND_BUFFERS: flags-06026.")
{
    const auto suspending = ValidateSecondaryInRendering(kSecondaries | VK_RENDERING_SUSPENDING_BIT, OneColour(), OneColour());
    REQUIRE(suspending.size() == 1u);
    CHECK_MESSAGE(Names(suspending, "VUID-vkCmdExecuteCommands-flags-06026"), suspending[0]);
    const auto both = ValidateSecondaryInRendering(VK_RENDERING_RESUMING_BIT, OneColour(), OneColour());
    CHECK_MESSAGE(both.size() == 2u, "without CONTENTS and with RESUMING: 06024 and 06026");
    CHECK(Names(both, "flags-06024"));
    CHECK(Names(both, "flags-06026"));
}

FRG_TEST("A different number of colour attachments is reported, and stops the pairing",
         "Two attachments told, one rendered into: there is no second attachment to compare formats with.",
         "colorAttachmentCount-06027; then no per-attachment format message.")
{
    InheritedRendering two;
    two.colorFormats = {VK_FORMAT_B8G8R8A8_UNORM, VK_FORMAT_R8G8B8A8_UNORM};
    const auto m = ValidateSecondaryInRendering(kSecondaries, OneColour(), two);
    REQUIRE(m.size() == 1u);
    CHECK_MESSAGE(Names(m, "colorAttachmentCount-06027"), m[0]);
}

FRG_TEST("A colour format that differs is reported with its attachment and both formats",
         "The secondary was recorded for one format and runs on another: the message must say which attachment, and "
         "what each side has, or the reader has to find out again.",
         "imageView-06028 for each attachment whose primary format is not UNDEFINED and differs; the names from NameOf.")
{
    InheritedRendering p, s;
    p.colorFormats = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_UNDEFINED, VK_FORMAT_R8G8B8A8_UNORM};
    s.colorFormats = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R16G16_SFLOAT, VK_FORMAT_B8G8R8A8_UNORM};
    const auto m = ValidateSecondaryInRendering(kSecondaries, p, s);
    REQUIRE_MESSAGE(m.size() == 1u, "an attachment the primary leaves without an image view (UNDEFINED) has nothing to compare");
    CHECK(Names(m, "imageView-06028"));
    CHECK_MESSAGE(m[0].find("colour attachment 2") != std::string::npos, m[0]);
    CHECK_MESSAGE(m[0].find("VK_FORMAT_B8G8R8A8_UNORM") != std::string::npos, m[0]);
    CHECK_MESSAGE(m[0].find("VK_FORMAT_R8G8B8A8_UNORM") != std::string::npos, m[0]);
}

FRG_TEST("Depth, stencil, samples and viewMask are each compared, and all are reported",
         "Every difference at once, so one run of the check names everything to fix.",
         "pDepthAttachment-06029 and pStencilAttachment-06030 when the primary has that attachment; for the samples, when "
         "it has any attachment, one message naming pNext-06035 for colour, 06036 for depth, 06037 for stencil, as it has "
         "them; viewMask-06031.")
{
    InheritedRendering p = OneColour(), s = OneColour();
    p.depthFormat = VK_FORMAT_D32_SFLOAT;
    p.stencilFormat = VK_FORMAT_S8_UINT;
    s.samples = VK_SAMPLE_COUNT_4_BIT;
    s.viewMask = 1u;
    const auto m = ValidateSecondaryInRendering(kSecondaries, p, s);
    CHECK(m.size() == 4u);
    CHECK(Names(m, "pDepthAttachment-06029"));
    CHECK(Names(m, "pStencilAttachment-06030"));
    CHECK(Names(m, "pNext-06035"));
    CHECK(Names(m, "pNext-06036"));
    CHECK(Names(m, "pNext-06037"));
    CHECK(Names(m, "viewMask-06031"));
    InheritedRendering none, noneButSamples;
    noneButSamples.samples = VK_SAMPLE_COUNT_4_BIT;
    CHECK_MESSAGE(ValidateSecondaryInRendering(kSecondaries, none, noneButSamples).empty(),
                  "with no attachment at all there are no samples to disagree with");
    // A depth format the primary does not have is not compared. The secondary has the primary's one colour attachment
    // as well, so that only the depth differs, and the counts agree.
    InheritedRendering colourAndDepth = OneColour();
    colourAndDepth.depthFormat = VK_FORMAT_D32_SFLOAT;
    CHECK_MESSAGE(ValidateSecondaryInRendering(kSecondaries, OneColour(), colourAndDepth).empty(),
                  "a depth format the primary does not have is not compared");
    // The samples of a rendering with no colour attachment: the depth's rule, or the stencil's, not the colour one.
    InheritedRendering depthOnly, depthOnly4;
    depthOnly.depthFormat = depthOnly4.depthFormat = VK_FORMAT_D32_SFLOAT;
    depthOnly4.samples = VK_SAMPLE_COUNT_4_BIT;
    const auto d = ValidateSecondaryInRendering(kSecondaries, depthOnly, depthOnly4);
    REQUIRE(d.size() == 1u);
    CHECK_MESSAGE(Names(d, "pNext-06036"), d[0]);
    CHECK_MESSAGE(!Names(d, "pNext-06035"), "a depth-only rendering has no colour attachment for 06035: " << d[0]);
    InheritedRendering stencilOnly, stencilOnly4;
    stencilOnly.stencilFormat = stencilOnly4.stencilFormat = VK_FORMAT_S8_UINT;
    stencilOnly4.samples = VK_SAMPLE_COUNT_4_BIT;
    const auto st = ValidateSecondaryInRendering(kSecondaries, stencilOnly, stencilOnly4);
    REQUIRE(st.size() == 1u);
    CHECK_MESSAGE(Names(st, "pNext-06037"), st[0]);
    CHECK_MESSAGE(!Names(st, "pNext-06035"), "a stencil-only rendering has no colour attachment for 06035: " << st[0]);
}

FRG_TEST("Without inheritedQueries, a secondary may run inside no query at all",
         "The course's GPU lacks the feature: Lesson 61 measured the layer reporting commandBuffer-00101 for a secondary "
         "run inside an occlusion query, and occlusionQueryEnable-00056 for a secondary only begun with "
         "occlusionQueryEnable.",
         "Any active query and no feature: 00101, and nothing else. No active query: nothing, feature or not.")
{
    ActiveQueries occlusion;
    occlusion.occlusion = true;
    InheritedQueries ready;
    ready.occlusion = true;
    const auto m = ValidateInheritedQueries(occlusion, ready, false);
    REQUIRE(m.size() == 1u);
    CHECK(Names(m, "commandBuffer-00101"));
    ActiveQueries statistics;
    statistics.statistics = VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT;
    CHECK(ValidateInheritedQueries(statistics, InheritedQueries{}, false).size() == 1u);
    CHECK(ValidateInheritedQueries(ActiveQueries{}, InheritedQueries{}, false).empty());
    CHECK(ValidateInheritedQueries(ActiveQueries{}, InheritedQueries{}, true).empty());
}

FRG_TEST("With inheritedQueries, a secondary must have been told every query it runs inside",
         "An occlusion query needs occlusionQueryEnable, and all of the query's flags; a pipeline-statistics query, all of "
         "its pool's statistics. Not run on the course's GPU, which lacks the feature: these are the rules as written.",
         "00102 for occlusionQueryEnable; 00103 for flags missing from queryFlags; 00104 for statistics missing.")
{
    ActiveQueries a;
    a.occlusion = true;
    a.occlusionFlags = VK_QUERY_CONTROL_PRECISE_BIT;
    a.statistics = VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT | VK_QUERY_PIPELINE_STATISTIC_CLIPPING_INVOCATIONS_BIT;
    const auto all = ValidateInheritedQueries(a, InheritedQueries{}, true);
    CHECK(all.size() == 3u);
    CHECK(Names(all, "commandBuffer-00102"));
    CHECK(Names(all, "commandBuffer-00103"));
    CHECK(Names(all, "commandBuffer-00104"));
    InheritedQueries told;
    told.occlusion = true;
    told.occlusionFlags = VK_QUERY_CONTROL_PRECISE_BIT;
    told.statistics = a.statistics | VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT;   // more than needed is fine
    CHECK(ValidateInheritedQueries(a, told, true).empty());
    told.statistics = VK_QUERY_PIPELINE_STATISTIC_VERTEX_SHADER_INVOCATIONS_BIT;                    // one of the two
    CHECK(ValidateInheritedQueries(a, told, true).size() == 1u);
}

FRG_TEST("Executing no secondaries is refused before Vulkan sees it",
         "vkCmdExecuteCommands requires at least one command buffer (VUID-vkCmdExecuteCommands-commandBufferCount-"
         "arraylength).",
         "An empty span: InvalidArgument, and no call. The primary is a real one, begun and never submitted, so that a "
         "call made by mistake is the layer's error here, not a crash of the whole run.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        auto primary = kit->pool->AllocatePrimary();
        REQUIRE(primary);
        VkCommandBufferBeginInfo begin{};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        REQUIRE(vkBeginCommandBuffer(*primary, &begin) == VK_SUCCESS);
        const auto r = ExecuteSecondaries(*primary, {});
        REQUIRE(vkEndCommandBuffer(*primary) == VK_SUCCESS);
        REQUIRE_FALSE_MESSAGE(r, "ExecuteSecondaries accepted an empty list");
        CHECK(r.GetError().Code() == ErrorCode::InvalidArgument);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

// ------------------------------------------------------------------ on the GPU

namespace {
constexpr uint32_t kSide = 64u;

// A 64 x 64 RGBA8 image to render into, and a host-visible buffer its first row is copied into.
struct Canvas final
{
    std::unique_ptr<FRG::Test::Kit> kit;
    std::optional<Image>       image;
    std::optional<Buffer>      row;
    Canvas()
        : kit(FRG::Test::MakeKit())
    {
        auto i = ImageBuilder().SetExtent(kSide, kSide).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                     .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(kit->gpu.device, *kit->allocator);
        REQUIRE_MESSAGE(i, "no image: " << (i ? "" : i.GetError().Detail()));
        image.emplace(std::move(i).Value());
        row.emplace(FRG::Test::MakeBuffer(*kit, kSide * 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostVisible));
    }
    // A primary that renders with secondaries into the image, cleared black, then copies row 0 out; submitted, waited.
    void Run(const std::vector<VkCommandBuffer>& secondaries)
    {
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            VkRenderingAttachmentInfo color{};
            color.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
            color.imageView = image->View();
            color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
            color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
            color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo ri{};
            ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
            ri.flags = kSecondaries;
            ri.renderArea = {{0, 0}, {kSide, kSide}};
            ri.layerCount = 1u;
            ri.colorAttachmentCount = 1u;
            ri.pColorAttachments = &color;
            vkCmdBeginRendering(cb, &ri);
            REQUIRE(ExecuteSecondaries(cb, secondaries));
            vkCmdEndRendering(cb);
            TransitionImage(cb, image->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            VkBufferImageCopy copy{};
            copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
            copy.imageExtent = {kSide, 1u, 1u};
            vkCmdCopyImageToBuffer(cb, image->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, row->Handle(), 1u, &copy);
            RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        });
    }
    uint32_t Pixel(uint32_t x) const { return FRG::Test::Words(*row, kSide)[x]; }
    // Whether BeginSecondary, given a rendering, adds RENDER_PASS_CONTINUE: checked before any test records a clear into
    // such a secondary, so that a failure names BeginSecondary. Without this check, layer 1.4.357 reports a
    // vkCmdClearAttachments in a secondary begun without the flag as it is recorded (VUID-vkCmdClearAttachments-renderpass)
    // and nothing crashes (Lesson 61, renders/unguarded-runs/03.txt, line 83). No output is kept from layer 1.3.275.
    // The check records, and never
    // runs, a fill in a secondary that BeginSecondary began: with RENDER_PASS_CONTINUE the secondary is inside a
    // rendering, where a fill is not allowed, and the layer says so (VUID-vkCmdFillBuffer-renderpass); without it, the
    // layer says nothing. A deliberate error, recorded only, with its report kept out of the output. Empty when right,
    // or when there is no layer to ask.
    std::string ContinueProblem()
    {
        if (!FRG::Test::ValidationLayerAvailable()) return "";
        auto handle = kit->pool->AllocateSecondary(1u);
        if (!handle) return "AllocateSecondary failed: " + handle.GetError().Detail();
        CommandBuffer cb(handle->front());
        const InheritedRendering rendering = OneColour();
        auto quiet = std::make_shared<MemorySink>();
        Log::AddSink(quiet);
        const uint64_t before = ValidationErrorsOnThisThread();
        const auto begun = BeginSecondary(cb, &rendering);
        if (begun) vkCmdFillBuffer(cb.Handle(), row->Handle(), 0u, 4u, 0u);
        const std::string last = LastValidationErrorOnThisThread();
        const uint64_t reported = ValidationErrorsOnThisThread() - before;
        if (begun) (void)cb.End();
        Log::ClearSinks();
        if (!begun) return "BeginSecondary failed: " + begun.GetError().Detail();
        if (reported == 0u || last.find("vkCmdFillBuffer-renderpass") == std::string::npos)
            return "BeginSecondary, given a rendering, did not begin the secondary with RENDER_PASS_CONTINUE";
        return "";
    }
};

// A secondary from `pool`, begun with BeginSecondary for one RGBA8 attachment, that clears columns [x0, x1) to `rgba`.
// On a failure, `error` says what failed, and the result is VK_NULL_HANDLE; so is it when the validation layer reported
// anything while it was recorded, on this thread. No REQUIRE in it: it runs on other threads too, where a failing
// REQUIRE throws out of the thread and ends the whole test run (std::terminate). The caller checks `error`, on the
// test's own thread, and never runs a secondary the layer already found wrong.
VkCommandBuffer TryClearingSecondary(CommandPool& pool, uint32_t x0, uint32_t x1, const float (&rgba)[4], std::string& error)
{
    const uint64_t before = ValidationErrorsOnThisThread();
    auto handle = pool.AllocateSecondary(1u);
    if (!handle) { error = "AllocateSecondary failed: " + handle.GetError().Detail(); return VK_NULL_HANDLE; }
    CommandBuffer cb(handle->front());
    const InheritedRendering rendering = OneColour();
    const auto begun = BeginSecondary(cb, &rendering);
    if (!begun) { error = "BeginSecondary failed: " + begun.GetError().Detail(); return VK_NULL_HANDLE; }
    VkClearAttachment clear{};
    clear.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    std::memcpy(clear.clearValue.color.float32, rgba, sizeof rgba);
    const VkClearRect rect{{{int32_t(x0), 0}, {x1 - x0, kSide}}, 0u, 1u};
    vkCmdClearAttachments(cb.Handle(), 1u, &clear, 1u, &rect);
    const auto ended = cb.End();
    if (!ended) { error = "End failed: " + ended.GetError().Detail(); return VK_NULL_HANDLE; }
    if (ValidationErrorsOnThisThread() != before)
    {
        error = "the validation layer reported the secondary as it was begun or recorded: " + LastValidationErrorOnThisThread();
        return VK_NULL_HANDLE;
    }
    return cb.Handle();
}
// The same, on the test's own thread, where a REQUIRE is safe.
VkCommandBuffer ClearingSecondary(CommandPool& pool, uint32_t x0, uint32_t x1, const float (&rgba)[4])
{
    std::string error;
    const VkCommandBuffer cb = TryClearingSecondary(pool, x0, x1, rgba, error);
    REQUIRE_MESSAGE(cb != VK_NULL_HANDLE, error);
    return cb;
}
// What Step 7's two functions build, checked before any GPU test hands them to Vulkan: a pointer lost or a sample count
// of 0 here would be read by the validation layer and the driver inside the shared test process, and can end the run.
// Empty when they are right; otherwise what is wrong, so the GPU test fails with it before recording anything.
std::string InheritanceProblem()
{
    const InheritedRendering one = OneColour();
    const auto r = MakeInheritanceRendering(one);
    if (r.sType != VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_RENDERING_INFO) return "MakeInheritanceRendering: the sType";
    if (r.colorAttachmentCount != 1u || r.pColorAttachmentFormats != one.colorFormats.data())
        return "MakeInheritanceRendering: the colour formats' count or pointer";
    if (r.rasterizationSamples != VK_SAMPLE_COUNT_1_BIT) return "MakeInheritanceRendering: the samples";
    const auto i = MakeInheritanceInfo(InheritedQueries{}, &r);
    if (i.sType != VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO || i.pNext != &r)
        return "MakeInheritanceInfo: the sType, or the rendering not in pNext";
    return "";
}
#define REQUIRE_INHERITANCE_RIGHT()                                                                                    \
    do {                                                                                                               \
        const std::string problem = InheritanceProblem();                                                              \
        REQUIRE_MESSAGE(problem.empty(), problem << ": the first two tests of Lesson 61 say more; nothing was run");   \
    } while (0)
} // namespace

FRG_TEST("A secondary begun by BeginSecondary runs inside the primary's rendering, and draws",
         "The secondary is recorded before the rendering it draws in begins; begun with what it inherits and "
         "RENDER_PASS_CONTINUE, it runs inside it as if its commands were the primary's.",
         "No validation error, and every pixel the secondary's clear colour. VUID-vkCmdExecuteCommands-pCommandBuffers-00096 "
         "means RENDER_PASS_CONTINUE was not added; one about inheritance means the structures did not reach Begin.")
{
    FRG_REQUIRE_GPU();
    REQUIRE_INHERITANCE_RIGHT();
    FRG::Test::ValidationWatch watch;                         // restarted after the RENDER_PASS_CONTINUE check below
    {
        Canvas canvas;
        const std::string problem = canvas.ContinueProblem();
        REQUIRE_MESSAGE(problem.empty(), problem << "; nothing was run");
        watch.start = ValidationErrorsOnThisThread();   // the check's own report, deliberate, is not this test's
        const float green[4]{0.f, 1.f, 0.f, 1.f};
        canvas.Run({ClearingSecondary(*canvas.kit->pool, 0u, kSide, green)});
        CHECK_MESSAGE(canvas.Pixel(0) == 0xFF00FF00u, "pixel 0 is " << std::hex << canvas.Pixel(0));
        CHECK(canvas.Pixel(kSide - 1u) == 0xFF00FF00u);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("Two threads record a secondary each, from their own pools, and one primary runs both",
         "The use of secondaries in a renderer: parts of one rendering recorded at once on several threads (Lesson 60's "
         "pools), then run in order by one primary.",
         "Columns 0 to 31 red from thread 0, 32 to 63 blue from thread 1. A validation error naming a pool means two "
         "threads shared one.")
{
    FRG_REQUIRE_GPU();
    REQUIRE_INHERITANCE_RIGHT();
    FRG::Test::ValidationWatch watch;                         // restarted after the RENDER_PASS_CONTINUE check below
    {
        Canvas canvas;
        const std::string problem = canvas.ContinueProblem();
        REQUIRE_MESSAGE(problem.empty(), problem << "; nothing was run");
        watch.start = ValidationErrorsOnThisThread();   // the check's own report, deliberate, is not this test's
        const CommandPoolSet set{2u, 1u};
        auto pools = CreateCommandPools(canvas.kit->gpu.device, set, canvas.kit->gpu.device.GraphicsQueue().FamilyIndex());
        REQUIRE(pools);
        REQUIRE_MESSAGE(pools->size() == set.Count(), pools->size() << " pools for a set of " << set.Count());
        VkCommandBuffer halves[2]{};
        std::string failed[2];                           // each thread's failure, and the layer's reports on it, checked after join()
        const float red[4]{1.f, 0.f, 0.f, 1.f}, blue[4]{0.f, 0.f, 1.f, 1.f};
        std::thread left([&] { halves[0] = TryClearingSecondary((*pools)[set.IndexFor(0u, 0u)], 0u, kSide / 2u, red, failed[0]); });
        std::thread right([&] { halves[1] = TryClearingSecondary((*pools)[set.IndexFor(1u, 0u)], kSide / 2u, kSide, blue, failed[1]); });
        left.join();
        right.join();
        REQUIRE_MESSAGE(failed[0].empty(), "thread 0: " << failed[0]);
        REQUIRE_MESSAGE(failed[1].empty(), "thread 1: " << failed[1]);
        canvas.Run({halves[0], halves[1]});
        CHECK(canvas.Pixel(0) == 0xFF0000FFu);
        CHECK(canvas.Pixel(kSide / 2u - 1u) == 0xFF0000FFu);
        CHECK(canvas.Pixel(kSide / 2u) == 0xFFFF0000u);
        CHECK(canvas.Pixel(kSide - 1u) == 0xFFFF0000u);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("A secondary begun outside rendering runs outside it",
         "Not every secondary draws: a copy or a fill recorded on another thread is a secondary too, begun with no "
         "rendering and without RENDER_PASS_CONTINUE.",
         "BeginSecondary with no rendering must not add RENDER_PASS_CONTINUE: with it and no rendering to inherit, the "
         "begin itself is invalid (VUID-VkCommandBufferBeginInfo-flags-06002): the layer reports it, the tests' messenger "
         "stops the call, and BeginSecondary fails.")
{
    FRG_REQUIRE_GPU();
    const FRG::Test::ValidationWatch watch;
    {
        auto kit = FRG::Test::MakeKit();
        Buffer b = FRG::Test::MakeBuffer(*kit, 64u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostVisible);
        auto handle = kit->pool->AllocateSecondary(1u);
        REQUIRE(handle);
        CommandBuffer cb(handle->front());
        REQUIRE(BeginSecondary(cb, nullptr));
        vkCmdFillBuffer(cb.Handle(), b.Handle(), 0u, VK_WHOLE_SIZE, 0x61u);
        REQUIRE(cb.End());
        const VkCommandBuffer secondary = cb.Handle();
        FRG::Test::Run(*kit, [&](VkCommandBuffer primary) {
            REQUIRE(ExecuteSecondaries(primary, std::span<const VkCommandBuffer>(&secondary, 1u)));
            RecordHostReadBarrier(primary, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        });
        CHECK(FRG::Test::Words(b, 1u)[0] == 0x61u);
    }
    FRG_CHECK_NO_VALIDATION_ERRORS(watch);
}

FRG_TEST("ValidateSecondaryInRendering agrees with the validation layer",
         "The check is worth having only if it is Vulkan's: what it reports, the layer reports when the secondary is run, "
         "and what it allows, the layer allows.",
         "Each case is recorded and submitted; for a mismatched one the layer reports vkCmdExecuteCommands as it is "
         "recorded and, with the tests' messenger, stops it, so the driver never runs it. The layer's errors are counted "
         "against the messages.")
{
    FRG_REQUIRE_GPU();
    FRG_REQUIRE_GPU_SUPPORT(FRG::Test::ValidationLayerAvailable(), "the validation layer is not installed: there is nothing to agree with");
    REQUIRE_INHERITANCE_RIGHT();
    // Three of the four cases are deliberately invalid executions, recorded in the shared test process: a secondary told
    // two colour attachments, BGRA, or 4 samples, in a rendering of one RGBA8 attachment with one sample. The layer reports
    // each when vkCmdExecuteCommands is recorded, and the tests' messenger (VK_TRUE) stops that call, so the driver never
    // runs a mismatched secondary; the run goes on unharmed (lavapipe, layer 1.4.357), in every mutation run of Lesson 61
    // too (Lesson 61, Step 2 measured the same mismatches let through to the driver, in processes of their own).
    // Whether the layer reports a case can be known no other way than by recording it.
    Canvas canvas;
    // First the secondaries BeginSecondary makes are checked, and not run: RENDER_PASS_CONTINUE added, and a clear recorded
    // in one without a report from the layer (no rendering in its inheritance would be one). Wrong, the test stops here,
    // before running secondaries that are wrong in a way it does not mean to test.
    const std::string problem = canvas.ContinueProblem();
    REQUIRE_MESSAGE(problem.empty(), problem << "; nothing was run");
    const float black[4]{0.f, 0.f, 0.f, 1.f};
    (void)ClearingSecondary(*canvas.kit->pool, 0u, kSide, black);
    InheritedRendering twoColours;
    twoColours.colorFormats = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R8G8B8A8_UNORM};
    InheritedRendering otherFormat = OneColour(VK_FORMAT_B8G8R8A8_UNORM);
    InheritedRendering fourSamples = OneColour();
    fourSamples.samples = VK_SAMPLE_COUNT_4_BIT;
    const InheritedRendering cases[]{OneColour(), twoColours, otherFormat, fourSamples};
    auto quiet = std::make_shared<MemorySink>();
    Log::AddSink(quiet);
    uint32_t disagree = 0u;
    std::string first;
    for (const InheritedRendering& told : cases)
    {
        auto handle = canvas.kit->pool->AllocateSecondary(1u);
        REQUIRE(handle);
        CommandBuffer cb(handle->front());
        REQUIRE(BeginSecondary(cb, &told));
        REQUIRE(cb.End());
        const bool reports = !ValidateSecondaryInRendering(kSecondaries, OneColour(), told).empty();
        const FRG::Test::ValidationWatch run;
        canvas.Run({cb.Handle()});
        const bool layer = run.New() != 0u;
        if (reports != layer && disagree++ == 0u)
            first = std::string("a secondary told ") + std::to_string(told.colorFormats.size()) + " attachment(s): ValidateSecondaryInRendering " +
                    (reports ? "reported it" : "did not") + ", the layer " + (layer ? "did" : "did not");
    }
    Log::ClearSinks();
    CHECK_MESSAGE(disagree == 0u, disagree << " cases where the two disagree; the first: " << first);
}

} // TEST_SUITE
