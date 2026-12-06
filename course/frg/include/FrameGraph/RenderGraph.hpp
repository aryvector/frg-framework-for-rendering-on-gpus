/**
 * @file    RenderGraph.hpp
 * @brief   Passes, the resources they touch, and the order that implies.
 * @details Design discussion: lessons/65-the-render-graph-part-one.html
 */
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>

namespace FRG::FrameGraph
{

/// @brief How a pass touches a resource.
enum class Access
{
    Read,
    Write,
    ReadWrite,
};

/// @brief One resource a pass touches.
struct ResourceUse final
{
    uint32_t resource{0u};
    Access   access{Access::Read};
};

/// @brief A pass, named, with everything it touches.
struct PassDescription final
{
    std::string              name;
    std::vector<ResourceUse> uses;
};

/**
 * @brief   Passes that must run before @p pass, derived from what they touch.
 *
 * @details This is the idea the whole graph rests on. Nobody declares an edge;
 *          an edge exists because one pass writes what another reads.
 *
 * @par What must hold
 * An earlier pass is a dependency when the two share a resource and at least one of them writes it. Read-after-read is
 * not a dependency, and counting one serialises a graph that had no reason to be serial.
 *
 * @return  Indices into @p passes, ascending.
 */
[[nodiscard]] std::vector<uint32_t> DependenciesOf(
    const std::vector<PassDescription>& passes, uint32_t pass);

/**
 * @brief   An execution order satisfying every dependency.
 *
 * @par What must hold
 * Every pass once, each after all its dependencies: OrderIsValid holds for it. Any valid order will do, and the tests
 * check the property rather than a particular sequence — there is usually more than one right answer, and a test that
 * demanded yours would be wrong.
 *
 * @note    A cycle cannot occur here, and that is a property of the design
 *          rather than luck. Dependencies are derived only from *earlier*
 *          passes, so every edge points forward in declaration order and the
 *          graph is acyclic by construction.
 *
 *          That is worth understanding before you decide it is a limitation.
 *          A graph that allowed arbitrary edges would need cycle detection and
 *          would let a user express something unschedulable; this one cannot,
 *          at a cost: of two passes that share a resource, one of them writing
 *          it, the one declared first always runs first. Passes that share
 *          nothing can still be reordered. Since the only reason to declare a
 *          pass earlier is that it runs earlier, that cost is usually zero.
 *
 *          So the declared order is always one valid answer. The sort finds the
 *          others: passes no edge joins may run in any order.
 */
[[nodiscard]] std::vector<uint32_t> TopologicalOrder(
    const std::vector<PassDescription>& passes);

/**
 * @brief   Whether @p order actually satisfies every dependency.
 *
 * @details Worth writing even though the sort produces valid orders, because
 *          it is how the tests check the sort without demanding one answer,
 *          and how you check a hand-written order later.
 *
 * @par What must hold
 * True only when @p order names every pass exactly once (as many entries as passes, each an index below that, none
 * twice) and, for every pass, each of its dependencies comes before it.
 */
[[nodiscard]] bool OrderIsValid(const std::vector<PassDescription>& passes,
                                const std::vector<uint32_t>& order);

/**
 * @brief   Which passes contribute to @p outputs, the resources the frame keeps (the picture it presents, say).
 *
 * @par What must hold
 * The passes are judged from the last back, with the set of resources whose value is still needed, @p outputs at first.
 * A pass is needed when it writes (Write or ReadWrite) a resource in the set. A needed pass then takes the resources it
 * writes with Write out of the set, since what they held before it is overwritten, and puts in every resource it reads
 * (Read or ReadWrite), since what they hold before it is used. A pass that is not needed changes nothing.
 *
 * @return  One entry per pass: true when it is needed. A pass whose results nothing needed reads can be left out.
 */
[[nodiscard]] std::vector<bool> PassesNeeded(const std::vector<PassDescription>& passes,
                                             const std::vector<uint32_t>& outputs);

/// @brief The first and last position, in an order, at which a pass touches a resource.
struct Lifetime final
{
    uint32_t first{0u};
    uint32_t last{0u};
};

/**
 * @brief   The first and last position in @p order at which a pass touches each
 *          resource: positions in the order, not pass indices.
 *
 * @details A resource is only alive between those two points. Outside them its
 *          memory can hold something else, which is what lets a graph fit a
 *          dozen render targets into the memory of three.
 *
 * @return  One entry per resource id, up to the largest id any pass in @p passes
 *          uses: nullopt for an id no pass in @p order touches. When no pass uses
 *          any resource, a single entry, nullopt.
 */
[[nodiscard]] std::vector<std::optional<Lifetime>> ResourceLifetimes(
    const std::vector<PassDescription>& passes,
    const std::vector<uint32_t>& order);

/**
 * @brief   Whether two resources may share memory.
 *
 * @par What must hold
 * They may when their lifetimes do not overlap. Touching at a single pass is
 * an overlap: one is read while the other is written, in the same pass.
 */
[[nodiscard]] constexpr bool CanAlias(Lifetime a, Lifetime b) noexcept
{
    return a.last < b.first || b.last < a.first;
}

/**
 * @brief   A memory slot for each resource, so that resources in one slot never live at the same time.
 *
 * @details For resources of one size, a slot being one block of memory that big: Lesson 65 measures two images bound
 *          to one block, and what one reads after the other was written.
 *
 * @par What must hold
 * The resources are placed in order of first use, and of id for a tie. Each goes into the lowest-numbered slot whose
 * resources all CanAlias with it; when there is none, into a new slot, numbered next.
 *
 * @return  One entry per resource: its slot, or nullopt for a resource nothing touches (nullopt in @p lifetimes).
 */
[[nodiscard]] std::vector<std::optional<uint32_t>> AssignMemorySlots(const std::vector<std::optional<Lifetime>>& lifetimes);

// ---------------------------------------------------------------------------
//  Part two: turning edges into barriers.
// ---------------------------------------------------------------------------

/// @brief What a pass does with an image, in enough detail to pick a barrier's stages, accesses and layout.
enum class Usage
{
    ColourAttachment,   ///< Rendered to: loaded, blended onto, stored.
    DepthAttachment,    ///< The depth attachment: loaded, tested, written, stored.
    SampledTexture,     ///< Read through a sampler in a fragment shader.
    StorageRead,        ///< Read as a storage image in a compute shader.
    StorageWrite,       ///< Written as a storage image in a compute shader.
    TransferSource,     ///< Copied from.
    TransferDest,       ///< Copied to.
    Present,            ///< Handed to the swapchain.
};

/**
 * @brief   The pipeline stages, accesses and layout of a usage.
 *
 * @details Lesson 26's ComputeBarrierMasks chose masks from two layouts. A graph knows more than a layout: what each
 *          pass does with the image. This is the table from a usage to the stages and accesses that use does, and the
 *          layout it needs; a barrier between two usages is then mechanical.
 *
 * @par What must hold
 * A row for each usage. A colour attachment is read as well as written (a load, a blend), at COLOR_ATTACHMENT_OUTPUT.
 * Depth is tested and written at EARLY_FRAGMENT_TESTS and at LATE_FRAGMENT_TESTS, and its store is at the late stage,
 * so both stages, reads and writes. Sampling: FRAGMENT_SHADER, SHADER_SAMPLED_READ, SHADER_READ_ONLY_OPTIMAL. Storage,
 * read or written: COMPUTE_SHADER and GENERAL. Copies: COPY, TRANSFER_READ or TRANSFER_WRITE, TRANSFER_SRC_OPTIMAL or
 * TRANSFER_DST_OPTIMAL. Present: COLOR_ATTACHMENT_OUTPUT, no access, PRESENT_SRC_KHR. COLOR_ATTACHMENT_OUTPUT is the
 * stage the frame wrote the image at, which keeps the change of layout before the frame semaphore's signal whether
 * the signal is at COLOR_ATTACHMENT_OUTPUT or at ALL_COMMANDS (with FRG's ALL_COMMANDS signal, NONE would do too:
 * Lesson 36, Step 7). No access, because presenting makes the image visible itself. Lesson 66 measures the colour,
 * depth and present rows.
 */
struct StageAccess final
{
    VkPipelineStageFlags2 stage{0u};
    VkAccessFlags2        access{0u};
    VkImageLayout         layout{VK_IMAGE_LAYOUT_UNDEFINED};
};

[[nodiscard]] StageAccess StageAccessFor(Usage usage) noexcept;

/// @brief Every write access StageAccessFor gives, and MEMORY_WRITE.
inline constexpr VkAccessFlags2 kWriteAccesses = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT |
    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT |
    VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;

/// @brief Every read access StageAccessFor gives, and MEMORY_READ.
inline constexpr VkAccessFlags2 kReadAccesses = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT |
    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_SHADER_SAMPLED_READ_BIT |
    VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_MEMORY_READ_BIT;

/**
 * @brief   Whether moving from @p before to @p after needs a barrier at all.
 *
 * @par What must hold
 * None only when both usages read and nothing else: neither has a write access (kWriteAccesses), and the layout is the
 * same. Every write needs one, even before the same usage again: two copies into one image with nothing between them
 * are a write-after-write hazard (Lesson 66 measures it).
 *
 * @warning A change of layout always needs one, even between two reads. The change is itself a write to the image,
 *          and it must wait for the read before it: Lesson 66 measures a change whose source names no stage.
 */
[[nodiscard]] bool NeedsBarrier(Usage before, Usage after) noexcept;

/**
 * @brief   The barrier a transition requires, or nullopt when none is needed.
 *
 * @details nullopt rather than a barrier of zeros: Lesson 66 measures one recorded, and validation layer 1.4.357
 *          says nothing about it, so a graph that emitted them would never be told. "None" in the type is what lets
 *          the caller skip the call.
 *
 * @par What must hold
 * The source stage is @p before's, and its access only what @p before writes (kWriteAccesses): a read has nothing to
 * make available (Lesson 26, Step 4). The destination stage and access are @p after's. The old layout is @p before's,
 * the new @p after's. Mechanical once @ref StageAccessFor exists, which is the argument for having it.
 */
struct Barrier final
{
    VkPipelineStageFlags2 srcStage{0u};
    VkAccessFlags2        srcAccess{0u};
    VkPipelineStageFlags2 dstStage{0u};
    VkAccessFlags2        dstAccess{0u};
    VkImageLayout         oldLayout{VK_IMAGE_LAYOUT_UNDEFINED};
    VkImageLayout         newLayout{VK_IMAGE_LAYOUT_UNDEFINED};
};

[[nodiscard]] std::optional<Barrier> BarrierFor(Usage before, Usage after) noexcept;

/**
 * @brief   Whether a barrier is wider than the transition requires.
 *
 * @details A barrier with @c ALL_COMMANDS on both sides is always correct and usually a serialisation point. This
 *          answers "is this one doing more than it needs to", which is the question a graph should be able to answer
 *          about itself.
 *
 * @par What must hold
 * True when two things hold. It covers what is required: each of its four masks covers the required one. And it is not
 * the same: one of the four differs. A stage mask covers when it has ALL_COMMANDS, or every required bit, counting
 * ALL_GRAPHICS as the table's graphics stages (COLOR_ATTACHMENT_OUTPUT, EARLY_ and LATE_FRAGMENT_TESTS,
 * FRAGMENT_SHADER) and ALL_TRANSFER as COPY. An access mask covers when every required bit is in it, counting
 * MEMORY_READ as every read (kReadAccesses), MEMORY_WRITE as every write (kWriteAccesses), SHADER_READ as
 * SHADER_SAMPLED_READ and SHADER_STORAGE_READ, and SHADER_WRITE as SHADER_STORAGE_WRITE. The layouts are not compared:
 * a barrier with other layouts is not wider, it is another barrier.
 *
 * @warning @c ALL_COMMANDS is a distinct bit, not a bitwise superset of the stages it stands for.
 *          @c (ALL_COMMANDS & COLOR_ATTACHMENT_OUTPUT) is zero, so a plain mask test reports a missing stage where the
 *          barrier in fact covers everything. The same is true of @c ALL_GRAPHICS and @c ALL_TRANSFER among the stages,
 *          and of @c MEMORY_READ, @c MEMORY_WRITE, @c SHADER_READ and @c SHADER_WRITE among the access flags. Handle
 *          those before the mask test.
 *
 * @return  True when @p proposed covers @p required and differs from it. A barrier missing something required is not
 *          overbroad, whatever else it has: it is wrong. The meta flags stand only for bits the usage table gives: a
 *          required bit of another kind (a vertex shader stage, a uniform read) is covered by that bit itself, or, for
 *          a stage, by ALL_COMMANDS.
 */
[[nodiscard]] bool BarrierIsOverbroad(const Barrier& proposed,
                                      const Barrier& required) noexcept;

} // namespace FRG::FrameGraph