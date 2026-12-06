/**
 * @file    TestBonus.cpp
 * @brief   Tests for the harder problems that have a checkable answer.
 *
 * @details Most harder problems are written exercises — a debug trace, a
 *          judgement with no single right answer. Those stay in NOTEBOOK.
 *
 *          A few ask you to write code whose behaviour can be checked, and
 *          those are here. Run them with:  TestEngine.bat bonus
 *
 *          Nothing here is required. Skipping the bonus problems costs you
 *          nothing in the lessons that follow; doing them is how you find out
 *          whether you understood the lesson or merely finished it.
 */
#include "TestSupport.hpp"
#include <Devices/FeatureChain.hpp>
#include <Resources/Buffer.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Shaders/SpirvReflection.hpp>
#include <Core/Result.hpp>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Resources;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;

namespace
{
/// Function objects rather than lambdas: a lambda declared inside a test is a
/// local type, and a declared-but-undefined template instantiated with one is
/// a compile error rather than the clean "not implemented yet" link error.
struct DoubleIt
{
    Result<int> operator()(int value) const { return Result<int>{value * 2}; }
};

struct RecordingCall
{
    bool* called{nullptr};
    Result<int> operator()(int value) const { *called = true; return Result<int>{value}; }
};
} // namespace

TEST_SUITE("bonus")
{

FRG_TEST("Lesson 06 H3 — a hand-built cycle is detected",
         "Add cannot create a cycle, but a caller linking nodes directly can. "
         "Vulkan does not return an error for one; it follows pNext for ever, "
         "so your application hangs with no message.",
         "Tortoise-and-hare, or a visited set. The chain is short so either is "
         "fine. Remember a self-loop is the shortest cycle there is.")
{
    ChainNode a{1u, nullptr}, b{2u, nullptr}, c{3u, nullptr};
    a.pNext = &b; b.pNext = &c; c.pNext = nullptr;
    CHECK_FALSE(FeatureChain::HasCycle(&a));

    c.pNext = &a;                       // close the loop
    CHECK(FeatureChain::HasCycle(&a));

    ChainNode self{4u, nullptr};
    self.pNext = &self;                 // the one-node case
    CHECK(FeatureChain::HasCycle(&self));

    CHECK_FALSE(FeatureChain::HasCycle(nullptr));
}

FRG_TEST("Lesson 10 H1 — AndThen chains and short-circuits",
         "The value of a monadic chain is that the error path is written once. "
         "If AndThen calls the function even on an error, every step needs its "
         "own check again and the abstraction has bought nothing.",
         "Two branches. On a value, call f and return its result. On an error, "
         "return that error in f's return type without calling f.")
{
    DoubleIt doubleIt;

    Result<int> ok{21};
    auto chained = std::move(ok).AndThen(doubleIt);
    REQUIRE(chained.HasValue());
    CHECK(chained.Value() == 42);

    bool called = false;
    RecordingCall watched{&called};
    Result<int> bad{Error{ErrorCode::NotSupported, "no"}};
    auto shorted = std::move(bad).AndThen(watched);
    CHECK_FALSE(shorted.HasValue());
    CHECK_FALSE(called);
    CHECK(shorted.GetError().Code() == ErrorCode::NotSupported);
}

FRG_TEST("Lesson 21 H3 — equivalent state hashes the same",
         "A pipeline cache keyed on this must not miss because you happened to "
         "add attributes in a different order. Two builders describing the same "
         "pipeline are the same pipeline.",
         "Sort the attribute and binding lists before combining them, or the "
         "order of your setter calls leaks into the value.")
{
    GraphicsPipelineBuilder first;
    first.SetColorFormat(VK_FORMAT_B8G8R8A8_UNORM)
         .AddVertexBinding(0u, 32u)
         .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u)
         .AddVertexAttribute(1u, 0u, VK_FORMAT_R32G32_SFLOAT, 12u);

    GraphicsPipelineBuilder second;
    second.SetColorFormat(VK_FORMAT_B8G8R8A8_UNORM)
          .AddVertexBinding(0u, 32u)
          .AddVertexAttribute(1u, 0u, VK_FORMAT_R32G32_SFLOAT, 12u)
          .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, 0u);

    CHECK(first.Hash() == second.Hash());
}

FRG_TEST("Lesson 21 H3 — different state hashes differently",
         "A hash that collides is worse than no hash: a false hit hands you the "
         "wrong pipeline, while a false miss only costs a compile. The "
         "asymmetry decides how conservative to be.",
         "Every field that affects the pipeline must feed the value. If this "
         "fails, something is not being combined in.")
{
    GraphicsPipelineBuilder base;
    base.SetColorFormat(VK_FORMAT_B8G8R8A8_UNORM).AddVertexBinding(0u, 32u);

    GraphicsPipelineBuilder depth;
    depth.SetColorFormat(VK_FORMAT_B8G8R8A8_UNORM).AddVertexBinding(0u, 32u)
         .SetDepthTest(true, VK_COMPARE_OP_LESS).SetDepthFormat(VK_FORMAT_D32_SFLOAT);

    GraphicsPipelineBuilder culled;
    culled.SetColorFormat(VK_FORMAT_B8G8R8A8_UNORM).AddVertexBinding(0u, 32u)
          .SetCullMode(CullMode::Front);

    CHECK(base.Hash() != depth.Hash());
    CHECK(base.Hash() != culled.Hash());
    CHECK(depth.Hash() != culled.Hash());
}

FRG_TEST("Lesson 26 H3 — an ownership transfer is two asymmetric halves",
         "The release half has no destination masks and the acquire half no "
         "source masks, because nothing follows on one queue and nothing "
         "precedes on the other. Filling all four is not merely redundant: it "
         "asks for ordering the queue cannot provide.",
         "Same layouts on both. Source masks on release only, destination masks "
         "on acquire only. Equal families mean an ordinary barrier, not a "
         "transfer.")
{
    const auto transfer = BuildOwnershipTransfer(
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 1u, 0u);

    CHECK(transfer.srcFamily == 1u);
    CHECK(transfer.dstFamily == 0u);
    CHECK(transfer.release.srcAccess != 0u);
    CHECK(transfer.release.dstAccess == 0u);
    CHECK(transfer.acquire.srcAccess == 0u);
    CHECK(transfer.acquire.dstAccess != 0u);

    const auto same = BuildOwnershipTransfer(
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 2u, 2u);
    CHECK(same.release.srcAccess != 0u);
    CHECK(same.release.dstAccess != 0u);   // an ordinary barrier, both halves set
}

FRG_TEST("Lesson 15 H2 — a staging ring reports its size, and what is in use",
         "Capacity and InUse are how a program sees its staging budget - and how it notices a leak before the ring runs out.",
         "Capacity other than the size given, or InUse not growing with an allocation, means the accessors do not read the "
         "ring's own bookkeeping.")
{
    StagingRing ring(1024u, 2u);
    CHECK(ring.Capacity() == 1024u);
    CHECK(ring.InUse() == 0u);
    REQUIRE(ring.Allocate(100u, 16u));
    CHECK_MESSAGE(ring.InUse() >= 100u, "InUse is " << ring.InUse() << " after a 100-byte allocation");
    CHECK(ring.InUse() <= ring.Capacity());
}

FRG_TEST("Lesson 15 H2 — the staging ring hands out aligned regions",
         "Creating a buffer per upload spends most of its time in the driver. "
         "A ring allocates once and hands out offsets, which is what every "
         "real engine does.",
         "Align the head up before checking the fit. Checking first and "
         "aligning after returns an offset that runs past the end.")
{
    StagingRing ring{1024u, 2u};
    const auto first = ring.Allocate(100u, 256u);
    REQUIRE(first.has_value());
    CHECK(*first % 256u == 0u);

    const auto second = ring.Allocate(100u, 256u);
    REQUIRE(second.has_value());
    CHECK(*second % 256u == 0u);
    CHECK(*second >= *first + 100u);      // no overlap
}

FRG_TEST("Lesson 15 H2 — the ring refuses rather than overwriting work in flight",
         "Wrapping to the start is only legal once the region there has been "
         "reclaimed. Wrapping early overwrites an upload the GPU is still "
         "reading, which corrupts a texture rather than failing.",
         "Refuse when the request cannot fit and the start has not been "
         "reclaimed. Returning nothing is the correct answer.")
{
    StagingRing ring{512u, 2u};
    const auto big = ring.Allocate(400u, 1u);
    REQUIRE(big.has_value());
    CHECK_FALSE(ring.Allocate(400u, 1u).has_value());   // would have to wrap

    ring.EndFrame();
    ring.EndFrame();                                     // now reclaimable
    CHECK(ring.Allocate(400u, 1u).has_value());
}

FRG_TEST("Lesson 17 H2 — specialisation constants are extracted",
         "Two pipelines differing only in a specialisation constant share "
         "nearly all their compilation work. A cache keyed without them either "
         "collides or misses every time.",
         "OpDecorate with decoration 1 (SpecId). The first operand is the "
         "target result id; the third is the SpecId value itself.")
{
    // A minimal module: header, then OpDecorate %3 SpecId 7.
    const std::vector<uint32_t> words = {
        0x07230203u, 0x00010600u, 0u, 8u, 0u,       // magic, version, gen, bound, schema
        (4u << 16) | 71u,                            // OpDecorate, length 4
        3u,                                          // target %3
        1u,                                          // decoration = SpecId
        7u                                           // the SpecId value
    };
    const auto constants = ReflectSpecConstants(words);
    REQUIRE(constants.size() == 1u);
    CHECK(constants[0].id == 7u);
}

} // TEST_SUITE
