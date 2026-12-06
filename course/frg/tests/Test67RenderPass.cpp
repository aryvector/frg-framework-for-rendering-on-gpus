/**
 * @file    Test67RenderPass.cpp
 * @brief   Lesson 67. Render passes, subpasses, and the dependencies between them.
 */
#include "GpuKit.hpp"
#include "TestSupport.hpp"
#include <Common/Png.hpp>
#include <Framework/Run.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Commands/Command.hpp>
#include <Commands/Secondary.hpp>
#include "Test21Spirv.hpp"
#include <Resources/Image.hpp>
#include <Core/Log.hpp>
#include <FrameGraph/RenderPass.hpp>

using namespace FRG::Core;
using namespace FRG::GpuMemory;
using namespace FRG::Resources;
using namespace FRG::FrameGraph;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;
using namespace FRG::Commands;

TEST_SUITE("L67")
{

namespace
{
constexpr VkPipelineStageFlags2 kColourStage = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
constexpr VkPipelineStageFlags2 kTests = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;

AttachmentDesc Colour(VkAttachmentStoreOp store = VK_ATTACHMENT_STORE_OP_STORE)
{
    AttachmentDesc a;
    a.format = VK_FORMAT_R8G8B8A8_UNORM;
    a.store = store;
    a.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    return a;
}

/// Lesson 67's render pass: subpass 0 writes A (0); subpass 1 reads A as input and writes B (1).
RenderPassDesc TwoSubpasses()
{
    RenderPassDesc d;
    d.attachments = {Colour(), Colour()};
    SubpassDesc first, second;
    first.colour = {0u};
    second.input = {0u};
    second.colour = {1u};
    d.subpasses = {first, second};
    return d;
}

const DependencyDesc* Find(const std::vector<DependencyDesc>& deps, uint32_t src, uint32_t dst)
{
    for (const DependencyDesc& d : deps)
        if (d.src == src && d.dst == dst) return &d;
    return nullptr;
}

bool Mentions(const std::vector<std::string>& messages, const std::string& words)
{
    for (const std::string& m : messages)
        if (m.find(words) != std::string::npos) return true;
    return false;
}
} // namespace

FRG_TEST("UseIn says what a subpass does with an attachment",
         "Every dependency is derived from these answers, so they come first.",
         "Colour, then input, then depth; None for an attachment the subpass does not name.")
{
    SubpassDesc s;
    s.colour = {2u};
    s.input = {0u};
    s.depth = 3u;
    CHECK(UseIn(s, 2u) == AttachmentUse::Colour);
    CHECK(UseIn(s, 0u) == AttachmentUse::Input);
    CHECK(UseIn(s, 3u) == AttachmentUse::Depth);
    CHECK(UseIn(s, 1u) == AttachmentUse::None);
}

FRG_TEST("A colour attachment read as input later gets a dependency by region",
         "Lesson 67 measured this render pass without it: layer 1.4.357 reported three hazards (layer 1.3.275 the missing "
         "dependency too), and the picture was right anyway on the course's GPU.",
         "Source: COLOR_ATTACHMENT_OUTPUT and COLOR_ATTACHMENT_WRITE. Destination: FRAGMENT_SHADER and "
         "INPUT_ATTACHMENT_READ, and here A's store too, since A is stored and subpass 1 is its last use. By region: "
         "the input is read at the pixel's own place.")
{
    const auto deps = DeriveDependencies(TwoSubpasses(), Usage::TransferSource);
    const DependencyDesc* d = Find(deps, 0u, 1u);
    REQUIRE(d != nullptr);
    CHECK(d->srcStage == kColourStage);
    CHECK(d->srcAccess == VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
    CHECK_MESSAGE(d->dstStage == (VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | kColourStage), "the input read, and A's store after it");
    CHECK(d->dstAccess == (VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT));
    CHECK(d->byRegion);
}

FRG_TEST("A stored attachment gets a dependency to what comes after",
         "Lesson 67 measured the copy after the render pass with no dependency to it: a read-after-write hazard on "
         "both attachments.",
         "From the last subpass that uses it to VK_SUBPASS_EXTERNAL; the destination from Lesson 66's StageAccessFor; "
         "not by region.")
{
    const auto deps = DeriveDependencies(TwoSubpasses(), Usage::TransferSource);
    const DependencyDesc* d = Find(deps, 1u, VK_SUBPASS_EXTERNAL);
    REQUIRE(d != nullptr);
    CHECK_MESSAGE(d->srcStage == (kColourStage | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT), "B written as colour, A read as input, in subpass 1");
    CHECK_MESSAGE(d->srcAccess == VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, "the input read has nothing to make available");
    CHECK(d->dstStage == VK_PIPELINE_STAGE_2_COPY_BIT);
    CHECK(d->dstAccess == VK_ACCESS_2_TRANSFER_READ_BIT);
    CHECK_FALSE(d->byRegion);
    CHECK_MESSAGE(Find(deps, 0u, VK_SUBPASS_EXTERNAL) == nullptr, "A's last use is subpass 1, not 0");
    REQUIRE(deps.size() == 2u);
    CHECK_MESSAGE(deps[0].dst == 1u, "in order of src, then dst, VK_SUBPASS_EXTERNAL last");
}

FRG_TEST("An attachment not stored needs nothing after the render pass",
         "Its contents are not kept: nothing after the render pass can read them, so there is nothing to wait for "
         "there. Its DONT_CARE store still writes, inside the render pass (Lesson 67 measured it).",
         "Only an attachment whose store is STORE gets the dependency to VK_SUBPASS_EXTERNAL; STORE and DONT_CARE "
         "both add the store's write at the last use, and so does NONE for an attachment the render pass wrote.")
{
    RenderPassDesc d = TwoSubpasses();
    d.attachments[0] = Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE);
    d.attachments[1] = Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE);
    const auto deps = DeriveDependencies(d, Usage::TransferSource);
    CHECK(Find(deps, 1u, VK_SUBPASS_EXTERNAL) == nullptr);
    REQUIRE(Find(deps, 0u, 1u) != nullptr);
    CHECK_MESSAGE(Find(deps, 0u, 1u)->dstStage == (VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | kColourStage),
                  "the read, and the DONT_CARE store after it: a write too");
    CHECK(Find(deps, 0u, 1u)->dstAccess == (VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT));
    RenderPassDesc none = TwoSubpasses();
    none.attachments[0].store = VK_ATTACHMENT_STORE_OP_NONE;
    none.attachments[0].load = VK_ATTACHMENT_LOAD_OP_LOAD;       // loaded, not cleared: only subpass 0's draw writes A
    none.attachments[0].initialLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    const auto ndeps = DeriveDependencies(none, Usage::TransferSource);
    REQUIRE(Find(ndeps, 0u, 1u) != nullptr);
    CHECK_MESSAGE(Find(ndeps, 0u, 1u)->dstAccess == (VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT),
                  "subpass 0 wrote A, so its STORE_OP_NONE store is DONT_CARE's: a write after the read");
}

FRG_TEST("A store is a write of its own, at the last use",
         "Lesson 67 measured an attachment stored after its last use as input, with the dependency into that subpass "
         "waiting for the read alone: a write-after-write hazard against the store. A depth attachment's store is at "
         "LATE_FRAGMENT_TESTS (Lesson 66).",
         "STORE adds COLOR_ATTACHMENT_OUTPUT and COLOR_ATTACHMENT_WRITE to a colour attachment's last use, "
         "LATE_FRAGMENT_TESTS and DEPTH_STENCIL_ATTACHMENT_WRITE to a depth one's.")
{
    RenderPassDesc d;
    AttachmentDesc depth;
    depth.format = VK_FORMAT_D32_SFLOAT;
    depth.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    d.attachments = {depth, Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE)};
    SubpassDesc first, second;
    first.depth = 0u;
    second.input = {0u};
    second.colour = {1u};
    d.subpasses = {first, second};
    const auto deps = DeriveDependencies(d, Usage::TransferSource);
    const DependencyDesc* into = Find(deps, 0u, 1u);
    REQUIRE(into != nullptr);
    CHECK(into->dstStage == (VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT));
    CHECK(into->dstAccess == (VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT));
    const DependencyDesc* out = Find(deps, 1u, VK_SUBPASS_EXTERNAL);
    REQUIRE(out != nullptr);
    CHECK_MESSAGE(out->srcStage == (VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT),
                  "the copy after waits for the store, not only the read");
    CHECK(out->srcAccess == VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT);
    d.attachments[0].store = VK_ATTACHMENT_STORE_OP_NONE;        // written as depth by subpass 0: NONE stores as DONT_CARE
    d.attachments[0].load = VK_ATTACHMENT_LOAD_OP_LOAD;          // loaded, not cleared: only the depth use writes it
    d.attachments[0].initialLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    const auto none = DeriveDependencies(d, Usage::TransferSource);
    REQUIRE(Find(none, 0u, 1u) != nullptr);
    CHECK_MESSAGE(Find(none, 0u, 1u)->dstAccess == (VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT),
                  "a depth use is a write too: the NONE store after it writes");
}

FRG_TEST("Subpasses that share nothing need no dependency",
         "Two subpasses writing different attachments may overlap; a dependency would make one wait for nothing.",
         "Only uses of one attachment make a dependency.")
{
    RenderPassDesc d;
    d.attachments = {Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE), Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE), Colour()};
    SubpassDesc a, b;
    a.colour = {0u};
    b.colour = {1u};
    d.subpasses = {a, b};
    CHECK_MESSAGE(DeriveDependencies(d, Usage::TransferSource).empty(),
                  "attachment 2 is stored, and no subpass uses it: nothing to wait for, and no last use to start from");
}

FRG_TEST("Two attachments between the same two subpasses make one dependency",
         "Vulkan takes them either way; one dependency with both masks is the one a reader can check at a glance.",
         "Same src and dst: OR the masks.")
{
    RenderPassDesc d;
    AttachmentDesc depth;
    depth.format = VK_FORMAT_D32_SFLOAT;
    depth.store = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    d.attachments = {Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE), depth, Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE)};
    SubpassDesc first, second;
    first.colour = {0u};
    first.depth = 1u;
    second.input = {0u, 1u};
    second.colour = {2u};
    d.subpasses = {first, second};
    const auto deps = DeriveDependencies(d, Usage::TransferSource);
    REQUIRE(deps.size() == 1u);
    CHECK(deps[0].srcStage == (kColourStage | kTests));
    CHECK(deps[0].srcAccess == (VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT));
    CHECK_MESSAGE(deps[0].dstStage == (VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | kColourStage | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT),
                  "the two reads, and the two DONT_CARE stores after them");
    CHECK(deps[0].byRegion);
}

FRG_TEST("Every earlier use that conflicts gets a dependency of its own",
         "A dependency orders the two subpasses it names. Subpass 2 waiting for subpass 1 is ordered after subpass 0 "
         "too only when the two dependencies' stages line up into a chain; a dependency from each writer needs no such "
         "reasoning, and costs nothing that matters.",
         "As Lesson 65's DependenciesOf: every earlier use of the attachment, when either of the two writes.")
{
    RenderPassDesc d;
    d.attachments = {Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE), Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE)};
    SubpassDesc s0, s1, s2;
    s0.colour = {0u};
    s1.colour = {0u};
    s2.input = {0u};
    s2.colour = {1u};
    d.subpasses = {s0, s1, s2};
    const auto deps = DeriveDependencies(d, Usage::TransferSource);
    REQUIRE(Find(deps, 0u, 1u) != nullptr);
    CHECK_MESSAGE(Find(deps, 0u, 1u)->dstAccess == (VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT),
                  "a colour use after a colour use: write after write");
    CHECK(Find(deps, 1u, 2u) != nullptr);
    CHECK(Find(deps, 0u, 2u) != nullptr);

    RenderPassDesc reads;                                        // A written by 0, read by 1 and by 2, its store NONE
    reads.attachments = {Colour(VK_ATTACHMENT_STORE_OP_NONE), Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE)};
    SubpassDesc w, r1, r2;
    w.colour = {0u};
    r1.input = {0u};
    r1.colour = {1u};
    r2.input = {0u};
    reads.subpasses = {w, r1, r2};
    const auto rdeps = DeriveDependencies(reads, Usage::TransferSource);
    CHECK(Find(rdeps, 0u, 1u) != nullptr);
    CHECK_MESSAGE(Find(rdeps, 0u, 2u) != nullptr, "subpass 2 reads what subpass 0 wrote");
    REQUIRE_MESSAGE(Find(rdeps, 1u, 2u) != nullptr, "subpass 0 wrote A, so its NONE store writes, in subpass 2: after subpass 1's read");
    CHECK(Find(rdeps, 1u, 2u)->dstAccess == (VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT));
    CHECK_MESSAGE(Find(rdeps, 1u, 2u)->srcAccess == 0u, "subpass 1 only reads A: the store is at the last use alone");

    RenderPassDesc kept = reads;                                 // A written by nobody: loaded, read by 1 and by 2, its store NONE
    kept.subpasses[0].colour = {1u};
    kept.attachments[0].load = VK_ATTACHMENT_LOAD_OP_LOAD;
    kept.attachments[0].initialLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    CHECK_MESSAGE(Find(DeriveDependencies(kept, Usage::TransferSource), 1u, 2u) == nullptr,
                  "1 and 2 only read A, nothing wrote it, and its NONE store then writes nothing: read after read");
    for (VkAttachmentLoadOp load : {VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_LOAD_OP_DONT_CARE})
    {
        kept.attachments[0].load = load;
        CHECK_MESSAGE(Find(DeriveDependencies(kept, Usage::TransferSource), 1u, 2u) != nullptr,
                      "a CLEAR or DONT_CARE load is a write: the NONE store counts as one too");
    }
}

FRG_TEST("The dependencies come in order of source, then destination",
         "The same description always gives the same list, in the order a reader expects; the attachments are "
         "walked in their own order, which is not that one.",
         "Sort by src, then dst; VK_SUBPASS_EXTERNAL, the largest uint32_t, comes last.")
{
    RenderPassDesc d;
    d.attachments = {Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE), Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE)};
    SubpassDesc s0, s1, s2;
    s0.colour = {1u};
    s1.colour = {0u};
    s1.input = {1u};
    s2.input = {0u};
    d.subpasses = {s0, s1, s2};
    const auto deps = DeriveDependencies(d, Usage::TransferSource);
    REQUIRE(deps.size() == 2u);
    CHECK_MESSAGE(deps[0].src == 0u, "attachment 1's 0 to 1 first, though attachment 0's 1 to 2 is found first");
    CHECK(deps[0].dst == 1u);
    CHECK(deps[1].src == 1u);
    CHECK(deps[1].dst == 2u);
}

FRG_TEST("An attachment index past the end is reported",
         "Vulkan would read past the array: the layer reports it, a driver may crash on it.",
         "Every colour, input and depth index below attachments.size().")
{
    RenderPassDesc d = TwoSubpasses();
    d.subpasses[1].colour = {5u};
    CHECK(Mentions(ValidateRenderPass(d), "subpass 1: colour attachment 5: there are only 2 attachments"));
}

FRG_TEST("A depth reference must be to a depth format, and colour to a colour one",
         "The format decides what the attachment can be; the reference decides what the subpass does with it. An "
         "input may be either: a later subpass reading depth as an input attachment is the usual deferred case.",
         "AspectFromFormat: the depth aspect, or not. A depth format is wrong for a colour reference only; an input "
         "reference takes either.")
{
    RenderPassDesc d = TwoSubpasses();
    d.subpasses[0].depth = 1u;
    CHECK(Mentions(ValidateRenderPass(d), "subpass 0: depth attachment 1 has a format with no depth aspect"));
    RenderPassDesc e = TwoSubpasses();
    e.attachments[1].format = VK_FORMAT_D32_SFLOAT;
    CHECK(Mentions(ValidateRenderPass(e), "subpass 1: colour attachment 1 has a depth format"));

    RenderPassDesc depthInput;                                   // 0 writes depth, 1 reads it as input
    AttachmentDesc depth;
    depth.format = VK_FORMAT_D32_SFLOAT;
    depth.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    depthInput.attachments = {depth, Colour()};
    SubpassDesc first, second;
    first.depth = 0u;
    second.input = {0u};
    second.colour = {1u};
    depthInput.subpasses = {first, second};
    depthInput.dependencies = DeriveDependencies(depthInput, Usage::TransferSource);
    const auto m = ValidateRenderPass(depthInput);
    CHECK_MESSAGE(m.empty(), "a depth attachment read as input later is allowed: " << (m.empty() ? "" : m[0]));
}

FRG_TEST("An input read with no dependency from its writer is reported",
         "Layer 1.3.275's words, measured in Lesson 67 (layer 1.4.357 no longer reports it): the check says it before "
         "anything is recorded.",
         "A writer in an earlier subpass, and no dependency from it to this one with FRAGMENT_SHADER and "
         "INPUT_ATTACHMENT_READ in its destination.")
{
    RenderPassDesc d = TwoSubpasses();
    CHECK(Mentions(ValidateRenderPass(d), "A dependency between subpasses 0 and 1 must exist but one is not specified"));
    d.dependencies = DeriveDependencies(d, Usage::TransferSource);
    CHECK(ValidateRenderPass(d).empty());

    RenderPassDesc three;                                        // 0 writes A, 1 writes B, 2 reads A
    three.attachments = {Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE), Colour(VK_ATTACHMENT_STORE_OP_DONT_CARE)};
    SubpassDesc s0, s1, s2;
    s0.colour = {0u};
    s1.colour = {1u};
    s2.input = {0u};
    three.subpasses = {s0, s1, s2};
    three.dependencies = {DependencyDesc{1u, 2u, kColourStage, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                                        VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT, true}};
    CHECK_MESSAGE(Mentions(ValidateRenderPass(three), "A dependency between subpasses 0 and 2 must exist"),
                  "a dependency into subpass 2 from subpass 1, which never touched A, does not cover the read");
}

FRG_TEST("A dependency that waits at the wrong stage is reported",
         "Lesson 67 measured INPUT_ATTACHMENT_READ with COLOR_ATTACHMENT_OUTPUT as the stage: VUID 03089, and a hazard, "
         "since the read is in the fragment shader.",
         "INPUT_ATTACHMENT_READ needs FRAGMENT_SHADER; COLOR_ATTACHMENT_* needs COLOR_ATTACHMENT_OUTPUT; "
         "DEPTH_STENCIL_ATTACHMENT_* a fragment test stage; ALL_GRAPHICS or ALL_COMMANDS does for all.")
{
    RenderPassDesc d = TwoSubpasses();
    d.dependencies = DeriveDependencies(d, Usage::TransferSource);
    d.dependencies[0].dstStage = kColourStage;
    const auto m = ValidateRenderPass(d);
    CHECK(Mentions(m, "dstAccessMask-03089"));
    CHECK_MESSAGE(Mentions(m, "must exist but one is not specified"), "the read is no longer covered either");
    RenderPassDesc e = TwoSubpasses();
    e.dependencies = DeriveDependencies(e, Usage::TransferSource);
    e.dependencies[0].srcStage = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
    CHECK(Mentions(ValidateRenderPass(e), "srcAccessMask-03088"));
    RenderPassDesc f = TwoSubpasses();
    f.dependencies = DeriveDependencies(f, Usage::TransferSource);
    f.dependencies[0].dstStage = VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT;
    CHECK(ValidateRenderPass(f).empty());
}

FRG_TEST("A dependency backwards, and a feedback loop, are reported",
         "A subpass cannot wait for one after it: Vulkan forbids it (03084). An attachment written and read in one "
         "subpass needs rules this engine does not take on.",
         "src after dst, neither external; and one attachment both colour and input in a subpass.")
{
    RenderPassDesc d = TwoSubpasses();
    d.dependencies = DeriveDependencies(d, Usage::TransferSource);
    d.dependencies.push_back(DependencyDesc{1u, 0u, kColourStage, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, kColourStage,
                                            VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, true});
    CHECK(Mentions(ValidateRenderPass(d), "srcSubpass-03084"));
    RenderPassDesc e = TwoSubpasses();
    e.subpasses[1].colour = {0u};
    CHECK(Mentions(ValidateRenderPass(e), "subpass 1: attachment 0 is both colour and input"));
}

FRG_TEST("The create info points at storage, with each reference's layout from its use",
         "A pointer into a vector that grows afterwards dangles: the storage is sized before the first pointer.",
         "Colour COLOR_ATTACHMENT_OPTIMAL, input SHADER_READ_ONLY_OPTIMAL, depth DEPTH_STENCIL_ATTACHMENT_OPTIMAL; "
         "each dependency's masks in a VkMemoryBarrier2 in its pNext.")
{
    RenderPassDesc d = TwoSubpasses();
    d.dependencies = DeriveDependencies(d, Usage::TransferSource);
    RenderPassStorage storage;
    const VkRenderPassCreateInfo2 ci = MakeRenderPassCreateInfo(d, storage);
    REQUIRE(ci.subpassCount == 2u);
    REQUIRE(ci.attachmentCount == 2u);
    CHECK(ci.pAttachments[0].finalLayout == VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    const VkSubpassDescription2& second = ci.pSubpasses[1];
    REQUIRE(second.inputAttachmentCount == 1u);
    CHECK(second.pInputAttachments[0].attachment == 0u);
    CHECK(second.pInputAttachments[0].layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    CHECK(second.pInputAttachments[0].aspectMask == VK_IMAGE_ASPECT_COLOR_BIT);
    REQUIRE(second.colorAttachmentCount == 1u);
    CHECK(second.pColorAttachments[0].attachment == 1u);
    CHECK(second.pColorAttachments[0].layout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    CHECK(ci.pSubpasses[0].pColorAttachments[0].attachment == 0u);
    REQUIRE(ci.dependencyCount == 2u);
    CHECK(ci.pDependencies[0].dependencyFlags == VK_DEPENDENCY_BY_REGION_BIT);
    const auto* masks = static_cast<const VkMemoryBarrier2*>(ci.pDependencies[0].pNext);
    REQUIRE(masks != nullptr);
    CHECK(masks->sType == VK_STRUCTURE_TYPE_MEMORY_BARRIER_2);
    CHECK(masks->dstAccessMask == (VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT));
    CHECK(ci.pDependencies[1].dstSubpass == VK_SUBPASS_EXTERNAL);

    RenderPassDesc two;                                          // one subpass, two colour attachments
    two.attachments = {Colour(), Colour()};
    SubpassDesc both;
    both.colour = {0u, 1u};
    two.subpasses = {both};
    RenderPassStorage storage2;
    const VkRenderPassCreateInfo2 ci2 = MakeRenderPassCreateInfo(two, storage2);
    REQUIRE(ci2.pSubpasses[0].colorAttachmentCount == 2u);
    CHECK_MESSAGE(ci2.pSubpasses[0].pColorAttachments[0].attachment == 0u, "pColorAttachments points at the first");
    CHECK(ci2.pSubpasses[0].pColorAttachments[1].attachment == 1u);

    RenderPassDesc deep;                                         // depth loaded, tested in 0, read as input in 1
    AttachmentDesc depth;
    depth.format = VK_FORMAT_D32_SFLOAT;
    depth.load = VK_ATTACHMENT_LOAD_OP_LOAD;
    depth.initialLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    depth.finalLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
    deep.attachments = {Colour(), depth};
    SubpassDesc tested, reads;
    tested.colour = {0u};
    tested.depth = 1u;
    reads.input = {1u};
    reads.colour = {0u};
    deep.subpasses = {tested, reads};
    RenderPassStorage storage3;
    const VkRenderPassCreateInfo2 ci3 = MakeRenderPassCreateInfo(deep, storage3);
    REQUIRE(ci3.attachmentCount == 2u);
    CHECK_MESSAGE(ci3.pAttachments[0].loadOp == VK_ATTACHMENT_LOAD_OP_CLEAR, "each attachment's own load");
    CHECK(ci3.pAttachments[1].loadOp == VK_ATTACHMENT_LOAD_OP_LOAD);
    CHECK(ci3.pAttachments[1].initialLayout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
    CHECK(ci3.pAttachments[1].finalLayout == VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    REQUIRE(ci3.pSubpasses[0].pDepthStencilAttachment != nullptr);
    CHECK(ci3.pSubpasses[0].pDepthStencilAttachment->attachment == 1u);
    CHECK(ci3.pSubpasses[0].pDepthStencilAttachment->layout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
    CHECK_MESSAGE(ci3.pSubpasses[0].pDepthStencilAttachment->aspectMask == VK_IMAGE_ASPECT_DEPTH_BIT, "the aspect from the format");
    CHECK(ci3.pSubpasses[0].pColorAttachments[0].aspectMask == VK_IMAGE_ASPECT_COLOR_BIT);
    REQUIRE(ci3.pSubpasses[1].inputAttachmentCount == 1u);
    CHECK_MESSAGE(ci3.pSubpasses[1].pInputAttachments[0].aspectMask == VK_IMAGE_ASPECT_DEPTH_BIT,
                  "depth read as input is read through its depth aspect");
    CHECK(ci3.pSubpasses[1].pDepthStencilAttachment == nullptr);
}

FRG_TEST("RenderPass::Create refuses a description that is not valid",
         "Vulkan never sees it: the error lists what ValidateRenderPass found.",
         "ValidateRenderPass first; any message is InvalidArgument.")
{
    FRG_REQUIRE_GPU();
    auto kit = FRG::Test::MakeKit();
    auto quiet = std::make_shared<MemorySink>();
    Log::AddSink(quiet);
    const auto pass = RenderPass::Create(kit->gpu.device, TwoSubpasses());
    Log::ClearSinks();
    REQUIRE_FALSE(pass);
    CHECK(pass.GetError().Code() == ErrorCode::InvalidArgument);
    CHECK(pass.GetError().Detail().find("must exist but one is not specified") != std::string::npos);
}

namespace
{
/// The render pass begun on a framebuffer of two 16 x 16 images, cleared, both subpasses run with no draws, then both
/// copied out at (8, 8): the two clear colours, and what the layer said.
void ClearBoth(FRG::Test::Kit& kit, const RenderPass& pass, std::vector<uint32_t>& pixels)
{
    std::vector<Image> images;
    for (int k = 0; k < 2; ++k)
    {
        auto i = ImageBuilder().SetExtent(16u, 16u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                     .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                     .Build(kit.gpu.device, *kit.allocator);
        REQUIRE_MESSAGE(i, "no image: " << (i ? "" : i.GetError().Detail()));
        images.push_back(std::move(i).Value());
    }
    const VkImageView views[2]{images[0].View(), images[1].View()};
    auto framebuffer = Framebuffer::Create(kit.gpu.device, pass, views, VkExtent2D{16u, 16u});
    REQUIRE_MESSAGE(framebuffer, "no framebuffer: " << (framebuffer ? "" : framebuffer.GetError().Detail()));
    Buffer out = FRG::Test::MakeBuffer(kit, 8u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostVisible);
    FRG::Test::Run(kit, [&](VkCommandBuffer cb) {
        VkClearValue clears[2]{};
        clears[0].color.float32[0] = 1.0f;                       // A red
        clears[0].color.float32[3] = 1.0f;
        clears[1].color.float32[2] = 1.0f;                       // B blue
        clears[1].color.float32[3] = 1.0f;
        VkRenderPassBeginInfo bi{};
        bi.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        bi.renderPass = pass.Handle();
        bi.framebuffer = framebuffer->Handle();
        bi.renderArea = {{0, 0}, {16u, 16u}};
        bi.clearValueCount = 2u;
        bi.pClearValues = clears;
        VkSubpassBeginInfo sbi{};
        sbi.sType = VK_STRUCTURE_TYPE_SUBPASS_BEGIN_INFO;
        sbi.contents = VK_SUBPASS_CONTENTS_INLINE;
        VkSubpassEndInfo sei{};
        sei.sType = VK_STRUCTURE_TYPE_SUBPASS_END_INFO;
        vkCmdBeginRenderPass2(cb, &bi, &sbi);
        for (uint32_t s = 1; s < pass.SubpassCount(); ++s)
            vkCmdNextSubpass2(cb, &sbi, &sei);
        vkCmdEndRenderPass2(cb, &sei);
        for (uint32_t k = 0; k < 2u; ++k)
        {
            VkBufferImageCopy copy{};
            copy.bufferOffset = 4u * k;
            copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
            copy.imageOffset = {8, 8, 0};
            copy.imageExtent = {1u, 1u, 1u};
            vkCmdCopyImageToBuffer(cb, images[k].Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.Handle(), 1u, &copy);
        }
    });
    pixels = FRG::Test::Words(out, 2u);
}
} // namespace

FRG_TEST("A render pass of two subpasses runs, and the layer says nothing",
         "The derived dependencies are what Vulkan's synchronization checks want: with them, nothing is reported, and "
         "each attachment holds its clear colour when the copy after the render pass reads it.",
         "Create from a description whose dependencies are DeriveDependencies'; Framebuffer::Create with the two views.")
{
    FRG_REQUIRE_GPU();
    auto kit = FRG::Test::MakeKit({}, false, true);
    RenderPassDesc d = TwoSubpasses();
    d.dependencies = DeriveDependencies(d, Usage::TransferSource);
    auto pass = RenderPass::Create(kit->gpu.device, d);
    REQUIRE_MESSAGE(pass, "no render pass: " << (pass ? "" : pass.GetError().Detail()));
    CHECK(pass->SubpassCount() == 2u);
    std::vector<uint32_t> pixels;
    const FRG::Test::ValidationWatch watch;
    ClearBoth(*kit, *pass, pixels);
    CHECK_MESSAGE(watch.New() == 0u, "the validation layer reported " << watch.New() << " errors");
    CHECK_MESSAGE(pixels[0] == 0xFF0000FFu, "A, cleared red: 0x" << std::hex << pixels[0]);
    CHECK_MESSAGE(pixels[1] == 0xFFFF0000u, "B, cleared blue: 0x" << std::hex << pixels[1]);
}

namespace
{
/// One 16 x 16 RGBA8 image a render pass can draw into and a copy can read.
Image Target16(FRG::Test::Kit& kit)
{
    auto i = ImageBuilder().SetExtent(16u, 16u).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                 .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                 .Build(kit.gpu.device, *kit.allocator);
    REQUIRE_MESSAGE(i, "no image: " << (i ? "" : i.GetError().Detail()));
    return std::move(i).Value();
}

/// Copies pixel (x, y) of each image (in TRANSFER_SRC_OPTIMAL) into word k of out.
void CopyPixels(VkCommandBuffer cb, std::span<const Image* const> images, const Buffer& out, int32_t x, int32_t y)
{
    for (uint32_t k = 0; k < images.size(); ++k)
    {
        VkBufferImageCopy copy{};
        copy.bufferOffset = 4u * k;
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
        copy.imageOffset = {x, y, 0};
        copy.imageExtent = {1u, 1u, 1u};
        vkCmdCopyImageToBuffer(cb, images[k]->Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.Handle(), 1u, &copy);
    }
}

RenderPassDesc OneColour()
{
    RenderPassDesc d;
    d.attachments = {Colour()};
    SubpassDesc only;
    only.colour = {0u};
    d.subpasses = {only};
    d.dependencies = DeriveDependencies(d, Usage::TransferSource);
    return d;
}
} // namespace

FRG_TEST("BeginRenderPass, NextSubpass and EndRenderPass run a render pass",
         "Three calls instead of three create-info structures each time: the render pass, its framebuffer, the area and "
         "the clear values in; each subpass's contents said where it begins.",
         "Fill VkRenderPassBeginInfo (pass, framebuffer, area, every clear value) and VkSubpassBeginInfo (contents) for "
         "vkCmdBeginRenderPass2; NextSubpass and EndRenderPass fill VkSubpassBeginInfo and VkSubpassEndInfo.")
{
    FRG_REQUIRE_GPU();
    auto kit = FRG::Test::MakeKit({}, false, true);
    RenderPassDesc d = TwoSubpasses();
    d.dependencies = DeriveDependencies(d, Usage::TransferSource);
    auto pass = RenderPass::Create(kit->gpu.device, d);
    REQUIRE(pass);
    const FRG::Test::ValidationWatch watch;
    {
        const Image a = Target16(*kit), b = Target16(*kit);
        const VkImageView views[2]{a.View(), b.View()};
        auto framebuffer = Framebuffer::Create(kit->gpu.device, *pass, views, VkExtent2D{16u, 16u});
        REQUIRE(framebuffer);
        const Buffer out = FRG::Test::MakeBuffer(*kit, 8u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostVisible);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            VkClearValue clears[2]{};
            clears[0].color.float32[1] = 1.0f; clears[0].color.float32[3] = 1.0f;   // A green
            clears[1].color.float32[0] = 1.0f; clears[1].color.float32[3] = 1.0f;   // B red
            BeginRenderPass(cb, *pass, *framebuffer, {{0, 0}, {16u, 16u}}, clears);
            NextSubpass(cb);
            EndRenderPass(cb);
            const Image* both[2]{&a, &b};
            CopyPixels(cb, both, out, 8, 8);
        });
        const auto pixels = FRG::Test::Words(out, 2u);
        CHECK_MESSAGE(pixels[0] == 0xFF00FF00u, "A, cleared green: 0x" << std::hex << pixels[0]);
        CHECK_MESSAGE(pixels[1] == 0xFF0000FFu, "B, cleared red: 0x" << std::hex << pixels[1]);
    }
    CHECK_MESSAGE(watch.New() == 0u, "the validation layer reported " << watch.New() << " errors");
}

FRG_TEST("A pipeline made for a render pass draws inside its subpass",
         "Older engines and some tests need pipelines made for a render pass rather than for dynamic rendering: the "
         "pass and the subpass go in the create info, and the rendering structure must not.",
         "SetRenderPass stores both; AssembleGraphicsPipeline, when a pass is set, puts it and the subpass in "
         "VkGraphicsPipelineCreateInfo and points pNext past the rendering structure, at your own structures.")
{
    FRG_REQUIRE_GPU();
    auto kit = FRG::Test::MakeKit({}, false, true);
    auto pass = RenderPass::Create(kit->gpu.device, OneColour());
    REQUIRE(pass);
    const FRG::Test::ValidationWatch watch;
    {
        GraphicsPipelineBuilder builder;
        builder.AddShader(std::span<const uint32_t>(test21::k_position_vert), ShaderStage::Vertex)
               .AddShader(std::span<const uint32_t>(test21::k_push_frag), ShaderStage::Fragment)
               .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u).SetCullMode(CullMode::None)
               .AddVertexBinding(0u, 12u).AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u)
               .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).SetRenderPass(pass->Handle(), 0u);
        CHECK(builder.Desc().renderPass == pass->Handle());
        CHECK(builder.Desc().subpass == 0u);
        auto pipeline = builder.Build(kit->gpu.device);
        REQUIRE_MESSAGE(pipeline, "Build failed: " << (pipeline ? "" : pipeline.GetError().Detail()));
        const Image image = Target16(*kit);
        const VkImageView view = image.View();
        auto framebuffer = Framebuffer::Create(kit->gpu.device, *pass, std::span<const VkImageView>(&view, 1u), VkExtent2D{16u, 16u});
        REQUIRE(framebuffer);
        const std::vector<float> corner{-1.f, -1.f, 0.f, 0.f, -1.f, 0.f, -1.f, 0.f, 0.f};   // the top-left quarter's triangle
        auto vertices = HostBuffer(kit->gpu.device, *kit->allocator, std::span<const float>(corner), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
        REQUIRE(vertices);
        const Buffer out = FRG::Test::MakeBuffer(*kit, 8u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostVisible);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            VkClearValue black{};
            black.color.float32[3] = 1.0f;
            BeginRenderPass(cb, *pass, *framebuffer, {{0, 0}, {16u, 16u}}, std::span<const VkClearValue>(&black, 1u));
            vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline->Handle());
            const VkViewport viewport{0.f, 0.f, 16.f, 16.f, 0.f, 1.f};
            const VkRect2D scissor{{0, 0}, {16u, 16u}};
            vkCmdSetViewport(cb, 0u, 1u, &viewport);
            vkCmdSetScissor(cb, 0u, 1u, &scissor);
            vertices->BindAsVertexBuffer(cb);
            const float blue[4]{0.f, 0.f, 1.f, 1.f};
            vkCmdPushConstants(cb, pipeline->Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, 16u, blue);
            vkCmdDraw(cb, 3u, 1u, 0u, 0u);
            EndRenderPass(cb);
            const Image* one[1]{&image};
            CopyPixels(cb, one, out, 1, 1);
            VkBufferImageCopy far{};
            far.bufferOffset = 4u;
            far.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
            far.imageOffset = {14, 14, 0};
            far.imageExtent = {1u, 1u, 1u};
            vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, out.Handle(), 1u, &far);
        });
        const auto pixels = FRG::Test::Words(out, 2u);
        CHECK_MESSAGE(pixels[0] == 0xFFFF0000u, "the triangle's corner is 0x" << std::hex << pixels[0] << ", not blue");
        CHECK_MESSAGE(pixels[1] == 0xFF000000u, "the far corner is 0x" << std::hex << pixels[1] << ", not the clear's black");
    }
    CHECK_MESSAGE(watch.New() == 0u, "the validation layer reported " << watch.New() << " errors");
}

FRG_TEST("A secondary runs inside the render pass it inherits",
         "A subpass's commands may be recorded in secondaries, on other threads (Lesson 61): each must say which render "
         "pass and subpass it continues, and carry RENDER_PASS_CONTINUE, or the validation layer reports it there (VUID 00096), "
         "and the tests' messenger stops the call.",
         "MakeInheritanceInfo: the queries as Lesson 61 made them, then renderPass, subpass and framebuffer. BeginSecondary: "
         "a null render pass is the bug; otherwise Begin with the usage and RENDER_PASS_CONTINUE_BIT.")
{
    FRG_REQUIRE_GPU();
    auto kit = FRG::Test::MakeKit({}, false, true);
    auto pass = RenderPass::Create(kit->gpu.device, OneColour());
    REQUIRE(pass);
    {
        FRG::Test::ExpectAssertions expect;
        auto none = kit->pool->AllocateSecondary(1u);
        REQUIRE(none);
        CommandBuffer cb((*none)[0]);
        const Result<void> refused = BeginSecondary(cb, InheritedRenderPass{}, {});
        CHECK_FALSE(refused.HasValue());
        REQUIRE(expect.fired.size() == 1u);
        CHECK(expect.fired[0].condition == "a render pass to inherit");
    }
    const VkCommandBufferInheritanceInfo info = MakeInheritanceInfo(InheritedQueries{}, InheritedRenderPass{pass->Handle(), 0u, VK_NULL_HANDLE});
    CHECK(info.renderPass == pass->Handle());
    CHECK(info.pNext == nullptr);
    const FRG::Test::ValidationWatch watch;
    {
        const Image image = Target16(*kit);
        const VkImageView view = image.View();
        auto framebuffer = Framebuffer::Create(kit->gpu.device, *pass, std::span<const VkImageView>(&view, 1u), VkExtent2D{16u, 16u});
        REQUIRE(framebuffer);
        auto secondaries = kit->pool->AllocateSecondary(1u);
        REQUIRE(secondaries);
        CommandBuffer secondary((*secondaries)[0]);
        REQUIRE(BeginSecondary(secondary, InheritedRenderPass{pass->Handle(), 0u, framebuffer->Handle()}));
        VkClearAttachment clear{};
        clear.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        clear.colorAttachment = 0u;
        clear.clearValue.color.float32[0] = 1.0f;
        clear.clearValue.color.float32[3] = 1.0f;
        const VkClearRect rect{{{0, 0}, {16u, 16u}}, 0u, 1u};
        vkCmdClearAttachments(secondary.Handle(), 1u, &clear, 1u, &rect);
        REQUIRE(secondary.End());
        const Buffer out = FRG::Test::MakeBuffer(*kit, 4u, VK_BUFFER_USAGE_TRANSFER_DST_BIT, MemoryUsage::HostVisible);
        FRG::Test::Run(*kit, [&](VkCommandBuffer cb) {
            VkClearValue black{};
            BeginRenderPass(cb, *pass, *framebuffer, {{0, 0}, {16u, 16u}}, std::span<const VkClearValue>(&black, 1u),
                            VK_SUBPASS_CONTENTS_SECONDARY_COMMAND_BUFFERS);
            const VkCommandBuffer handle = secondary.Handle();
            vkCmdExecuteCommands(cb, 1u, &handle);
            EndRenderPass(cb);
            const Image* one[1]{&image};
            CopyPixels(cb, one, out, 8, 8);
        });
        CHECK_MESSAGE(FRG::Test::Words(out, 1u)[0] == 0xFF0000FFu, "the secondary's red did not land: 0x" << std::hex << FRG::Test::Words(out, 1u)[0]);
    }
    CHECK_MESSAGE(watch.New() == 0u, "the validation layer reported " << watch.New() << " errors");
}

FRG_TEST("ValidateSecondaryInRenderPass names each way a secondary does not fit the subpass it runs in",
         "A secondary begun for one render pass, subpass or framebuffer and run in another breaks a rule of "
         "vkCmdExecuteCommands that the layer reports only when the primary is recorded. The check says which, before.",
         "No render pass: one message, then stop. Then another render pass; a subpass past the last (then stop); "
         "another subpass; a framebuffer neither null nor the primary's. Each message names its VUID.")
{
    const auto pass = [](uintptr_t v) { return reinterpret_cast<VkRenderPass>(v); };      // made-up handles: nothing is
    const auto frame = [](uintptr_t v) { return reinterpret_cast<VkFramebuffer>(v); };    // given to Vulkan
    const InheritedRenderPass primary{pass(0x10), 1u, frame(0x20)};   // subpass 1 of a render pass of 2
    const auto check = [&](const InheritedRenderPass& secondary) { return ValidateSecondaryInRenderPass(primary, 2u, secondary); };
    const std::string none = "the secondary was begun for no render pass: it cannot run inside one "
                             "(VUID-vkCmdExecuteCommands-pBeginInfo-06020)";
    const std::string other = "the secondary was begun for another render pass than the primary's, which the check cannot "
                              "show to be compatible (VUID-vkCmdExecuteCommands-pBeginInfo-06020)";
    const std::string past = "the secondary was begun for subpass 2 of a render pass of 2 (VUID-VkCommandBufferBeginInfo-flags-06001)";
    const std::string wrong = "the secondary was begun for subpass 0, and runs in subpass 1 (VUID-vkCmdExecuteCommands-pCommandBuffers-06019)";
    const std::string framebuffer = "the secondary was begun for another framebuffer than the primary's "
                                    "(VUID-vkCmdExecuteCommands-pCommandBuffers-00099)";
    CHECK(check(primary).empty());
    CHECK(check({pass(0x10), 1u, VK_NULL_HANDLE}).empty());   // a framebuffer not known when it was recorded
    CHECK(check({VK_NULL_HANDLE, 7u, frame(0x21)}) == std::vector<std::string>{none});
    CHECK(check({pass(0x11), 1u, frame(0x20)}) == std::vector<std::string>{other});
    CHECK(check({pass(0x10), 2u, frame(0x20)}) == std::vector<std::string>{past});
    CHECK(check({pass(0x10), 0u, frame(0x20)}) == std::vector<std::string>{wrong});
    CHECK(check({pass(0x10), 1u, frame(0x21)}) == std::vector<std::string>{framebuffer});
    CHECK(check({pass(0x11), 0u, frame(0x21)}) == std::vector<std::string>{other, wrong, framebuffer});
    CHECK(check({pass(0x11), 2u, frame(0x21)}) == std::vector<std::string>{other, past});
}

namespace
{
/// An app that clears its target with a render pass whose attachment 0 is the target, through MakeTargetFramebuffers.
class PassApp final : public FRG::Framework::App
{
public:
    PassApp() : App("PassApp", "A render pass on the app's targets") {}
    Result<void> Setup() override
    {
        if (auto made = CreateDevice(FRG::Devices::DeviceFeatureSet{}); !made) return made;
        RenderPassDesc d;
        AttachmentDesc target;
        target.format = TargetFormat();
        target.finalLayout = TargetImages().front().FinalLayout();   // where the frame must leave it
        d.attachments = {target};
        SubpassDesc only;
        only.colour = {0u};
        d.subpasses = {only};
        d.dependencies = DeriveDependencies(d, TargetImages().front().FinalLayout() == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
                                                   ? Usage::Present : Usage::TransferSource);
        auto made = RenderPass::Create(Device(), d);
        if (!made) return made.GetError();
        pass_.emplace(std::move(made).Value());
        auto framebuffers = MakeTargetFramebuffers(*pass_);
        if (!framebuffers) return framebuffers.GetError();
        framebuffers_ = std::move(framebuffers).Value();
        count = framebuffers_.size();
        return Ok();
    }
    Result<void> ExecuteIteration(FRG::Framework::Frame& frame) override
    {
        const VkCommandBuffer cb = frame.CommandBuffer();
        VkCommandBufferBeginInfo begin{};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        vkBeginCommandBuffer(cb, &begin);
        VkClearValue magenta{};
        magenta.color.float32[0] = 1.f; magenta.color.float32[2] = 1.f; magenta.color.float32[3] = 1.f;
        BeginRenderPass(cb, *pass_, framebuffers_[frame.Target().Index()], frame.Target().Area(), std::span<const VkClearValue>(&magenta, 1u));
        EndRenderPass(cb);
        vkEndCommandBuffer(cb);
        return frame.Submit(cb);
    }
    inline static size_t count = 0u;
private:
    std::optional<RenderPass> pass_;
    std::vector<Framebuffer> framebuffers_;
};
} // namespace

FRG_TEST("MakeTargetFramebuffers gives one framebuffer for each of the app's targets",
         "An app that draws with a render pass needs a framebuffer for every image a frame may draw into: the one "
         "offscreen image, or each of the swapchain's.",
         "For each TargetImage: the target's view, then the others, in a Framebuffer of the pass, the target's size.")
{
    FRG_REQUIRE_GPU();
    bool headless = false;      // a driver without VK_EXT_headless_surface cannot run the window path: it is skipped
    {
        uint32_t n = 0u; vkEnumerateInstanceExtensionProperties(nullptr, &n, nullptr);
        std::vector<VkExtensionProperties> all(n); vkEnumerateInstanceExtensionProperties(nullptr, &n, all.data());
        for (uint32_t i = 0u; i < n; ++i) headless = headless || std::string(all[i].extensionName) == "VK_EXT_headless_surface";
    }
    for (const bool window : {false, true})
    {
        if (window && !headless) { MESSAGE("this Vulkan has no VK_EXT_headless_surface: the window path is not run here"); continue; }
        const auto folder = std::filesystem::temp_directory_path() / (window ? "frg-test67-window" : "frg-test67-offscreen");
        std::filesystem::remove_all(folder);
        std::vector<const char*> argv{"passapp", "--frames", "3", "--width", "16", "--height", "16"};
        if (window) argv.push_back("--headless_surface");
        PassApp::count = 0u;
        const int code = FRG::Framework::RunApp([] { return std::unique_ptr<FRG::Framework::App>(std::make_unique<PassApp>()); },
                                                static_cast<int>(argv.size()), argv.data(), folder);
        CHECK_MESSAGE(code == 0, (window ? "headless surface" : "offscreen") << ": the run failed; see " << (folder / "Output" / "PassApp.log"));
        CHECK(PassApp::count >= 1u);
        if (!window) CHECK(PassApp::count == 1u);
        FRG::Common::Picture picture;
        REQUIRE(FRG::Common::ReadPng(folder / "Output" / "PassApp_frame0002.png", picture));
        CHECK((picture.rgba[0] == 255u && picture.rgba[1] == 0u && picture.rgba[2] == 255u));
    }
}

} // TEST_SUITE
