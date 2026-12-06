/**
 * @file    Test66Barriers.cpp
 * @brief   Lesson 66. Turning graph edges into barriers.
 */
#include "TestSupport.hpp"
#include <FrameGraph/RenderGraph.hpp>

using namespace FRG::FrameGraph;

TEST_SUITE("L66")
{

FRG_TEST("A usage maps to one stage, access and layout",
         "Lesson 26's table chose masks from two layouts. A graph knows what each pass does with the image, so the "
         "table here starts from that: each case is a fact about Vulkan written down once.",
         "A switch, a case for each usage. Sampling is FRAGMENT_SHADER, SHADER_SAMPLED_READ, SHADER_READ_ONLY_OPTIMAL.")
{
    const auto sampled = StageAccessFor(Usage::SampledTexture);
    CHECK(sampled.stage == VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);
    CHECK(sampled.access == VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    CHECK(sampled.layout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    const auto source = StageAccessFor(Usage::TransferSource);
    CHECK(source.stage == VK_PIPELINE_STAGE_2_COPY_BIT);
    CHECK(source.access == VK_ACCESS_2_TRANSFER_READ_BIT);
    CHECK(source.layout == VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

    const auto dest = StageAccessFor(Usage::TransferDest);
    CHECK(dest.stage == VK_PIPELINE_STAGE_2_COPY_BIT);
    CHECK(dest.access == VK_ACCESS_2_TRANSFER_WRITE_BIT);
    CHECK(dest.layout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
}

FRG_TEST("A colour attachment is read as well as written",
         "A rendering that loads the attachment reads it: the specification gives LOAD_OP_LOAD of a colour attachment "
         "the access COLOR_ATTACHMENT_READ, and blending reads too. A barrier into a load with the write alone in its "
         "destination is the hazard Lesson 26 measured.",
         "COLOR_ATTACHMENT_OUTPUT; COLOR_ATTACHMENT_READ and COLOR_ATTACHMENT_WRITE; COLOR_ATTACHMENT_OPTIMAL.")
{
    const auto colour = StageAccessFor(Usage::ColourAttachment);
    CHECK(colour.stage == VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT);
    CHECK(colour.access == (VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT));
    CHECK(colour.layout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
}

FRG_TEST("Depth is used at both fragment test stages",
         "A depth attachment's store is a write at LATE_FRAGMENT_TESTS, even when no shader writes depth. Lesson 66, "
         "Step 2 (layer 1.4.357, a message handler that lets the call go on) measured a barrier after a depth rendering "
         "whose source named EARLY_FRAGMENT_TESTS alone: a write-after-write hazard against that store.",
         "EARLY_FRAGMENT_TESTS and LATE_FRAGMENT_TESTS; DEPTH_STENCIL_ATTACHMENT_READ and _WRITE.")
{
    const auto depth = StageAccessFor(Usage::DepthAttachment);
    CHECK(depth.stage == (VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT));
    CHECK(depth.access == (VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT));
    CHECK(depth.layout == VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
}

FRG_TEST("Storage use is GENERAL, not an optimal layout",
         "A storage image is read and written by the shader at any texel it chooses, and its layout is GENERAL.",
         "Both StorageRead and StorageWrite: COMPUTE_SHADER and VK_IMAGE_LAYOUT_GENERAL.")
{
    CHECK(StageAccessFor(Usage::StorageRead).layout == VK_IMAGE_LAYOUT_GENERAL);
    CHECK(StageAccessFor(Usage::StorageWrite).layout == VK_IMAGE_LAYOUT_GENERAL);
    CHECK(StageAccessFor(Usage::StorageRead).access == VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
    CHECK(StageAccessFor(Usage::StorageWrite).access == VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    CHECK(StageAccessFor(Usage::StorageRead).stage == VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
    CHECK(StageAccessFor(Usage::StorageWrite).stage == VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT);
}

FRG_TEST("Present is the end of the line",
         "The change of layout must be inside the semaphore the frame signals, so the stage is a real one: with NONE "
         "there, validation layer 1.3.275 reported a hazard at every present, its message handler letting the call go on "
         "(Lessons 36 and 66; layer 1.4.357 reports none). Presenting makes the image visible itself, so no access.",
         "COLOR_ATTACHMENT_OUTPUT, access 0, PRESENT_SRC_KHR. Not BOTTOM_OF_PIPE: in a destination it means NONE.")
{
    const auto present = StageAccessFor(Usage::Present);
    CHECK(present.stage == VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT);
    CHECK(present.access == 0u);
    CHECK(present.layout == VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
}

FRG_TEST("The same read twice needs no barrier",
         "Nothing is written and the layout stays: Lesson 66 measured two copies out of one image with nothing between, "
         "and layer 1.4.357 found no hazard (Step 3). A graph that put a barrier there would order two reads for nothing.",
         "No write on either side, and one layout.")
{
    CHECK_FALSE(NeedsBarrier(Usage::SampledTexture, Usage::SampledTexture));
    CHECK_FALSE(NeedsBarrier(Usage::StorageRead, Usage::StorageRead));
    CHECK_FALSE(NeedsBarrier(Usage::TransferSource, Usage::TransferSource));
    CHECK_FALSE(NeedsBarrier(Usage::Present, Usage::Present));
}

FRG_TEST("A write needs one, even before the same usage again",
         "Lesson 66 measured two copies into one image with nothing between them: a write-after-write hazard. The "
         "same usage on both sides is no reason to skip a barrier when it writes.",
         "A write access on either side (kWriteAccesses) is a barrier.")
{
    CHECK(NeedsBarrier(Usage::TransferDest, Usage::TransferDest));
    CHECK(NeedsBarrier(Usage::StorageWrite, Usage::StorageWrite));
    CHECK(NeedsBarrier(Usage::ColourAttachment, Usage::ColourAttachment));
    CHECK(NeedsBarrier(Usage::DepthAttachment, Usage::DepthAttachment));
    CHECK(NeedsBarrier(Usage::ColourAttachment, Usage::SampledTexture));
    CHECK(NeedsBarrier(Usage::StorageWrite, Usage::StorageRead));
    CHECK_MESSAGE(NeedsBarrier(Usage::StorageRead, Usage::StorageWrite), "a write after a read, in one layout: the read must finish first");
}

FRG_TEST("Two reads in different layouts still need one",
         "A change of layout writes the image. Lesson 66, Step 3 (layer 1.4.357) measured one after a copy out, its "
         "source naming no stage: a write-after-read hazard. With the copy's stage in its source, none.",
         "Compare the layouts as well as the accesses.")
{
    CHECK(NeedsBarrier(Usage::StorageRead, Usage::SampledTexture));
    CHECK(NeedsBarrier(Usage::TransferSource, Usage::SampledTexture));
}

FRG_TEST("A barrier carries both sides of the transition",
         "Source stage and access describe what must finish; destination describes what must wait. Getting them the "
         "wrong way round produces a barrier that is legal and orders the wrong work.",
         "Source from the earlier usage, its access only what it writes (a read has nothing to make available), "
         "destination from the later, and the layouts the same way.")
{
    const auto barrier = BarrierFor(Usage::ColourAttachment, Usage::SampledTexture);
    REQUIRE(barrier.has_value());
    CHECK(barrier->srcStage == VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT);
    CHECK_MESSAGE(barrier->srcAccess == VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, "the colour read is not in the source: nothing to make available");
    CHECK(barrier->dstStage == VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);
    CHECK(barrier->dstAccess == VK_ACCESS_2_SHADER_SAMPLED_READ_BIT);
    CHECK(barrier->oldLayout == VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    CHECK(barrier->newLayout == VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    const auto afterRead = BarrierFor(Usage::TransferSource, Usage::SampledTexture);
    REQUIRE(afterRead.has_value());
    CHECK(afterRead->srcStage == VK_PIPELINE_STAGE_2_COPY_BIT);
    CHECK_MESSAGE(afterRead->srcAccess == 0u, "after a copy out, the source names the stage and no access");
    const auto intoLoad = BarrierFor(Usage::SampledTexture, Usage::ColourAttachment);
    REQUIRE(intoLoad.has_value());
    CHECK_MESSAGE(intoLoad->dstAccess == (VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT),
                  "the destination keeps the read: a load must see what was written before");
}

FRG_TEST("No barrier means nullopt, not an empty one",
         "Lesson 66 recorded a barrier of zeros, and validation layer 1.4.357 said nothing about it: a graph that emitted "
         "them would never be told. Saying 'none' in the type is what lets the caller skip the call.",
         "std::optional, empty exactly when NeedsBarrier is false.")
{
    CHECK_FALSE(BarrierFor(Usage::SampledTexture, Usage::SampledTexture).has_value());
    CHECK(BarrierFor(Usage::TransferDest, Usage::TransferDest).has_value());
}

FRG_TEST("An ALL_COMMANDS barrier is recognised as overbroad",
         "Always correct, usually a serialisation point, and the first thing to look for when a graph runs everything "
         "in sequence. A graph should be able to answer this about itself.",
         "ALL_COMMANDS is a distinct bit rather than a bitwise superset, so a plain mask test reports it as missing the "
         "stage it covers. Handle that before the mask test.")
{
    const auto required = BarrierFor(Usage::ColourAttachment, Usage::SampledTexture);
    REQUIRE(required.has_value());

    Barrier wide = *required;
    wide.srcStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    wide.dstStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    CHECK(BarrierIsOverbroad(wide, *required));
    CHECK_FALSE(BarrierIsOverbroad(*required, *required));

    Barrier relaid = *required;
    relaid.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    CHECK_MESSAGE(!BarrierIsOverbroad(relaid, *required),
                  "the same masks with other layouts: another barrier, not a wider one");
}

FRG_TEST("MEMORY_READ and MEMORY_WRITE cover every read and every write",
         "The access flags' own ALL_COMMANDS: one bit standing for the others, and not their bits ORed. A barrier "
         "that waits with MEMORY_READ waits for the sampled read too, and more.",
         "Before the mask test, MEMORY_READ takes away every read the table gives (kReadAccesses), and MEMORY_WRITE "
         "every write (kWriteAccesses).")
{
    const auto required = BarrierFor(Usage::ColourAttachment, Usage::SampledTexture);
    REQUIRE(required.has_value());

    Barrier memoryRead = *required;
    memoryRead.dstAccess = VK_ACCESS_2_MEMORY_READ_BIT;
    CHECK(BarrierIsOverbroad(memoryRead, *required));

    Barrier memoryWrite = *required;
    memoryWrite.srcAccess = VK_ACCESS_2_MEMORY_WRITE_BIT;
    CHECK(BarrierIsOverbroad(memoryWrite, *required));

    Barrier writeForRead = *required;
    writeForRead.dstAccess = VK_ACCESS_2_MEMORY_WRITE_BIT;
    CHECK_MESSAGE(!BarrierIsOverbroad(writeForRead, *required), "MEMORY_WRITE in the destination leaves out the sampled read");
}

FRG_TEST("ALL_GRAPHICS, ALL_TRANSFER, SHADER_READ and SHADER_WRITE cover what they stand for",
         "Vulkan has more bits that stand for others than ALL_COMMANDS and the MEMORY ones. A barrier written with them "
         "is correct and wide; called 'not overbroad', it would read as wrong.",
         "ALL_GRAPHICS takes away the table's graphics stages (COLOR_ATTACHMENT_OUTPUT, both fragment tests, "
         "FRAGMENT_SHADER), ALL_TRANSFER takes away COPY, SHADER_READ the sampled and storage reads, SHADER_WRITE the "
         "storage write.")
{
    const auto sampled = BarrierFor(Usage::ColourAttachment, Usage::SampledTexture);
    REQUIRE(sampled.has_value());
    Barrier graphics = *sampled;
    graphics.dstStage = VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT;
    CHECK_MESSAGE(BarrierIsOverbroad(graphics, *sampled), "ALL_GRAPHICS waits at FRAGMENT_SHADER, and more");
    Barrier shaderRead = *sampled;
    shaderRead.dstAccess = VK_ACCESS_2_SHADER_READ_BIT;
    CHECK_MESSAGE(BarrierIsOverbroad(shaderRead, *sampled), "SHADER_READ is the sampled read, and more");

    const auto depth = BarrierFor(Usage::DepthAttachment, Usage::SampledTexture);
    REQUIRE(depth.has_value());
    Barrier depthGraphics = *depth;
    depthGraphics.srcStage = VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT;
    CHECK_MESSAGE(BarrierIsOverbroad(depthGraphics, *depth), "ALL_GRAPHICS holds both fragment test stages");

    const auto copied = BarrierFor(Usage::TransferDest, Usage::StorageRead);
    REQUIRE(copied.has_value());
    Barrier transfer = *copied;
    transfer.srcStage = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT;
    CHECK_MESSAGE(BarrierIsOverbroad(transfer, *copied), "ALL_TRANSFER holds COPY");
    Barrier computeGraphics = *copied;
    computeGraphics.dstStage = VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT;
    CHECK_MESSAGE(!BarrierIsOverbroad(computeGraphics, *copied), "COMPUTE_SHADER is not a graphics stage");
    Barrier storageRead = *copied;
    storageRead.dstAccess = VK_ACCESS_2_SHADER_READ_BIT;
    CHECK_MESSAGE(BarrierIsOverbroad(storageRead, *copied), "SHADER_READ is the storage read, and more");

    const auto stored = BarrierFor(Usage::StorageWrite, Usage::SampledTexture);
    REQUIRE(stored.has_value());
    Barrier shaderWrite = *stored;
    shaderWrite.srcAccess = VK_ACCESS_2_SHADER_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
    CHECK_MESSAGE(BarrierIsOverbroad(shaderWrite, *stored),
                  "SHADER_WRITE stands for the storage write; the read added makes it wider");
    Barrier readForWrite = *stored;
    readForWrite.srcAccess = VK_ACCESS_2_SHADER_READ_BIT;
    CHECK_MESSAGE(!BarrierIsOverbroad(readForWrite, *stored), "SHADER_READ in the source leaves out the storage write");
}

FRG_TEST("A barrier narrower than required is not merely overbroad",
         "It is wrong, and the function must not call it fine. Too narrow is a missing dependency; too wide is a slow "
         "one. They are different problems and only one is a correctness bug.",
         "Overbroad means it covers what is required and differs from it. Wider in one mask and narrower in another "
         "is not overbroad.")
{
    const auto required = BarrierFor(Usage::ColourAttachment, Usage::SampledTexture);
    REQUIRE(required.has_value());

    Barrier narrow = *required;
    narrow.dstAccess = 0u;
    CHECK_FALSE(BarrierIsOverbroad(narrow, *required));

    Barrier mixed = *required;
    mixed.srcStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    mixed.dstAccess = 0u;
    CHECK_FALSE(BarrierIsOverbroad(mixed, *required));

    Barrier stages = *required;
    stages.srcStage = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    stages.dstStage = VK_PIPELINE_STAGE_2_NONE;
    CHECK_MESSAGE(!BarrierIsOverbroad(stages, *required), "every source stage, and no destination stage: nothing waits");
}

} // TEST_SUITE
