/**
 * @file    FramePlan.hpp
 * @brief   One plan for a whole frame: which passes run, how long each target
 *          lives, and which targets share memory.
 * @details Design discussion: lessons/98-multi-pass-orchestration.html
 *
 *          Lesson 65 found the passes a frame needs and each resource's life; Lesson 94 planned memory from lives. This
 *          joins them, with what only the whole frame knows: passes that must run for what they do outside it, outputs
 *          that live past the last pass, and history that keeps its memory (Lesson 98, Steps 1 to 4).
 */
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>

#include <FrameGraph/RenderGraph.hpp>
#include <FrameGraph/RenderTargets.hpp>

namespace FRG::FrameGraph
{

/**
 * @brief   The passes that contribute to the frame's outputs, or must run whatever they write, in declaration order.
 *
 * @par What must hold
 * Lesson 65's PassesNeeded, with one more rule: a pass in @p sideEffectPasses is needed whatever it writes. The passes
 * are judged from the last back, with the set of resources still needed, @p outputs at first: a pass is live when it
 * has side effects or writes (Write or ReadWrite) a needed resource. A live pass then takes out of the set what it
 * writes with Write, and puts in what it reads (Read or ReadWrite), in that order: a pass that declares a Read and a
 * Write of one resource reads what an earlier pass wrote, so that earlier pass is needed.
 *
 * @param   sideEffectPasses  Passes that must run whatever they write: a readback or a query declared as a pass.
 */
[[nodiscard]] std::vector<uint32_t> LivePasses(const std::vector<PassDescription>& passes,
                                               const std::vector<uint32_t>& outputs,
                                               const std::vector<uint32_t>& sideEffectPasses);

/// @brief Everything a frame needs to run.
struct FramePlan final
{
    std::vector<uint32_t>       order;       ///< Live passes, in execution order.
    std::vector<bool>           used;        ///< Per resource: touched by a live pass.
    std::vector<TargetLifetime> lifetimes;   ///< Per resource, in positions within order.
    std::vector<uint32_t>       slotOf;      ///< Per resource: memory slot, or UINT32_MAX if unused.
    std::vector<VkDeviceSize>   slotBytes;
    VkDeviceSize                totalBytes{0u};
};

/**
 * @brief   Plan a frame: its passes, each resource's life over them, and memory.
 *
 * @par What must hold
 * @c order is the live passes, in declaration order, which Lesson 65 showed is a valid order. Each used resource's life
 * over that order is Lesson 65's ResourceLifetimes, with two changes before it goes to Lesson 94's PlanAliases: an
 * @b output lives to the end of the frame, and a @b history resource loads its previous contents. Unused resources:
 * @c used false, @c slotOf UINT32_MAX.
 *
 * @warning The output rule is the easy one to miss. What reads an output, a present or a readback, comes after the
 *          frame, where the graph cannot see it. An output dead at its last write gave its memory to the next target,
 *          which wrote over the finished scene, with no error from layer 1.4.357 (Lesson 98, Step 3).
 */
[[nodiscard]] FramePlan PlanFrame(const std::vector<PassDescription>& passes,
                                  const std::vector<uint32_t>& outputs,
                                  const std::vector<uint32_t>& sideEffectPasses,
                                  const std::vector<uint32_t>& history,
                                  const std::vector<VkDeviceSize>& bytes);

/**
 * @brief   Every way a frame plan cannot run correctly.
 *
 * @par What to check, in this order
 * - The plan's shape: "the plan has 4 resources' slots, used for 5"; "the plan has 4 resources' lifetimes, used for
 *   5"; each pass of its order one of @p passes, "the plan runs pass 9, the frame has 5". With any of these, nothing
 *   more is checked: the rest reads the plan resource by resource and pass by pass.
 * - Each used resource's slot, one the plan has: "resource 4 is in slot 7, the plan has 4"; and as large as the
 *   resource, by the bytes the plan's lifetimes carry (this check is given no sizes of its own): "slot 2 holds 32768
 *   bytes, resource 3 needs 65536".
 * - Each live pass, in the plan's order, reading a resource no live pass before it writes, not history: "pass 'combine'
 *   reads resource 1, which no live pass before it writes".
 * - Each output no live pass writes: "output 3 is written by no live pass".
 * - Each pair of used resources in one slot, both live in a pass: "resources 3 and 4 share slot 2 and are both live in
 *   pass 'legend'", the first pass both are live in.
 * - Each history resource sharing its slot: "history resource 5 shares slot 1 with resource 2: what it held last frame is
 *   lost".
 *
 * @warning The lives are derived again from @p passes, @p outputs and @p history, never taken from the plan: a planning
 *          mistake is in the plan's lives, and a plan checked against its own mistake agrees with it (Lesson 98, Step 3).
 *          Of the plan's lifetimes only the bytes are read, for the slots' sizes. The plan's used marks and its
 *          totalBytes are taken as they are: a resource the plan marks unused is not checked (Lesson 98, Step 9).
 */
[[nodiscard]] std::vector<std::string> ValidateFrame(const std::vector<PassDescription>& passes,
                                                     const FramePlan& plan,
                                                     const std::vector<uint32_t>& outputs,
                                                     const std::vector<uint32_t>& history);

} // namespace FRG::FrameGraph