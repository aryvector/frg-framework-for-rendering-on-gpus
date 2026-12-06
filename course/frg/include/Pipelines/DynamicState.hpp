/**
 * @file    DynamicState.hpp
 * @brief   State set at draw time instead of fixed in a pipeline: what the device supports, the front face a mirroring
 *          transform needs, a record of what a command buffer has set and what a draw still lacks, and six states
 *          a draw can set for itself with one call.
 * @details Design discussion: lessons/100-dynamic-state.html
 *
 *          A pipeline lists the states it leaves dynamic; for each, a vkCmdSet... command gives the value, and every
 *          draw needs it "called and not subsequently invalidated in the current command buffer prior to this drawing
 *          command" (VUID-vkCmdDraw-None-07840 and its neighbours, Lesson 100, Step 5). The specification's section
 *          on dynamic state adds that a value set this way "persists for the lifetime of the command buffer, or until
 *          modified by another dynamic state setting command, or made invalid by binding a pipeline in which that
 *          state is statically specified"; the layer (1.4.357) reports a draw after such a bind (Lesson 100, Step 5).
 *          In Vulkan 1.3
 *          the states of extended dynamic state 1 and 2 are core; VK_EXT_extended_dynamic_state3 adds more, each with a
 *          feature of its own.
 */
#pragma once

#include <vulkan/vulkan.h>

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

namespace FRG::Pipelines
{

/// @brief What the device supports of dynamic state.
struct DynamicStateSupport final
{
    /// The device's apiVersion is 1.3 or later: cull mode, front face, topology, the depth tests and the rest of 1 and 2.
    /// The commands also need the instance made for 1.3 or later (VUID-vkCmdSetPrimitiveTopology-None-08971 and its
    /// neighbours), which the engine's always is: it refuses to start below 1.3 (Lesson 05, Step 1).
    bool core13{false};
    bool extension3{false};            ///< the device has VK_EXT_extended_dynamic_state3
    bool polygonMode{false};           ///< its extendedDynamicState3PolygonMode feature
    /// Its dynamicPrimitiveTopologyUnrestricted property: any topology, not only the pipeline's class. It counts only on a
    /// device made with the extension: on one made without it, the layer (1.4.357) reported a line list set for a triangle-list
    /// pipeline (VUID-vkCmdDraw-dynamicPrimitiveTopologyUnrestricted-07500, Lesson 100, Step 6). The tracker below does
    /// not check that rule: it knows no topologies, so a caller that sets one of another class checks it itself.
    bool topologyUnrestricted{false};
};

/// @brief What @p physical supports; the extension's feature and property are asked for only when it has it.
[[nodiscard]] DynamicStateSupport QueryDynamicState(VkPhysicalDevice physical);

/// @brief Whether the column-major 4 x 4 @p transform mirrors: the determinant of its upper 3 x 3 is below 0. Its
///        translation plays no part. Element (row r, column c) is transform[c * 4 + r].
[[nodiscard]] bool Mirrors(std::span<const float, 16> transform) noexcept;

/// @brief The front face to draw with: @p modelFront, turned round when the object's transform @p mirrors, since a
///        mirror reverses the order of every triangle's corners on the screen (Lesson 08, Step 4; Lesson 100, Step 2).
[[nodiscard]] VkFrontFace FrontFaceFor(VkFrontFace modelFront, bool mirrors) noexcept;

/**
 * @brief   What one command buffer has set, as it is recorded: the dynamic states of the bound pipeline, the values set
 *          and still valid, and those set since the pipeline was bound. One tracker a command buffer: nothing set in
 *          another counts (Lesson 100, Step 5).
 */
class DynamicStateTracker final
{
public:
    /// @brief A pipeline bound whose dynamic states are @p dynamicStates: every other state is static in it, and any
    ///        value set earlier for one of those is no longer valid.
    void BindPipeline(std::span<const VkDynamicState> dynamicStates);
    /// @brief A vkCmdSet... command recorded for @p state.
    void Set(VkDynamicState state);
    /**
     * @brief   What is wrong with a draw recorded now; empty when nothing:
     *          * no pipeline bound;
     *          * each dynamic state of the bound pipeline with no valid value, naming it, and ending with the VUID the
     *            layer gives it when Lesson 100 measured one: VIEWPORT 07831, SCISSOR 07832, CULL_MODE 07840,
     *            FRONT_FACE 07841, PRIMITIVE_TOPOLOGY 07842, DEPTH_TEST_ENABLE 07843, DEPTH_WRITE_ENABLE 07844,
     *            DEPTH_COMPARE_OP 07845 (VUID-vkCmdDraw-None-...);
     *          * each state set since the pipeline was bound that the pipeline has static
     *            (VUID-vkCmdDraw-None-08608).
     *          The VUIDs are written with vkCmdDraw's prefix, the command Lesson 100 measured; every draw command has
     *          the same rules under its own name (VUID-vkCmdDrawIndexed-None-07840 and so on).
     */
    [[nodiscard]] std::vector<std::string> CheckDraw() const;

private:
    bool bound_{false};
    std::vector<VkDynamicState> dynamic_;      // the bound pipeline's
    std::vector<VkDynamicState> valid_;        // set, and not made invalid since
    std::vector<VkDynamicState> sinceBind_;    // set since the pipeline was bound
};

/**
 * @brief   The stencil test a draw sets for itself: on or off, and for each face its three operations, its compare,
 *          its two masks and its reference (VkStencilOpState: failOp, passOp, depthFailOp, compareOp, compareMask,
 *          writeMask, reference).
 * @details The defaults leave the stencil as it is and let every fragment pass: KEEP, KEEP, KEEP, ALWAYS, 0xFF, 0xFF,
 *          reference 0. The target needs a format with stencil (such as D24_UNORM_S8_UINT, D32_SFLOAT_S8_UINT or S8_UINT) given
 *          to the rendering as its stencil attachment; on a target without stencil the test does nothing.
 */
struct StencilState final
{
    bool             test{true};
    VkStencilOpState front{VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP, VK_COMPARE_OP_ALWAYS, 0xFFu, 0xFFu, 0u};
    VkStencilOpState back{VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP, VK_COMPARE_OP_ALWAYS, 0xFFu, 0xFFu, 0u};
};

/// @brief Six states a draw sets for itself with RecordDrawState, so that one pipeline serves every combination of them;
///        and, given, the stencil state (StencilStateDynamics' five).
struct DrawState final
{
    VkCullModeFlags     cullMode{VK_CULL_MODE_BACK_BIT};
    VkFrontFace         frontFace{VK_FRONT_FACE_COUNTER_CLOCKWISE};
    VkPrimitiveTopology topology{VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
    bool                depthTest{true};
    bool                depthWrite{true};
    VkCompareOp         depthCompare{VK_COMPARE_OP_LESS};
    std::optional<StencilState> stencil{};   ///< none: RecordDrawState records no stencil state, as before
};

/// @brief The dynamic states a pipeline lists for DrawState: CULL_MODE, FRONT_FACE, PRIMITIVE_TOPOLOGY,
///        DEPTH_TEST_ENABLE, DEPTH_WRITE_ENABLE, DEPTH_COMPARE_OP, in that order.
[[nodiscard]] std::array<VkDynamicState, 6> DrawStateDynamics() noexcept;

/// @brief The dynamic states a pipeline lists for StencilState: STENCIL_TEST_ENABLE, STENCIL_OP, STENCIL_COMPARE_MASK,
///        STENCIL_WRITE_MASK, STENCIL_REFERENCE, in that order. Given.
[[nodiscard]] inline std::array<VkDynamicState, 5> StencilStateDynamics() noexcept
{
    return {VK_DYNAMIC_STATE_STENCIL_TEST_ENABLE, VK_DYNAMIC_STATE_STENCIL_OP, VK_DYNAMIC_STATE_STENCIL_COMPARE_MASK,
            VK_DYNAMIC_STATE_STENCIL_WRITE_MASK, VK_DYNAMIC_STATE_STENCIL_REFERENCE};
}

/**
 * @brief   Records the stencil commands of @p state into @p cmd: vkCmdSetStencilTestEnable, then for the front and the
 *          back face vkCmdSetStencilOp, vkCmdSetStencilCompareMask, vkCmdSetStencilWriteMask and vkCmdSetStencilReference;
 *          given @p tracker, notes the five states there. Given.
 * @details The bound pipeline lists StencilStateDynamics() among its dynamic states; one that has them static is
 *          makes the next draw invalid (VUID-vkCmdDraw-None-08608), which the tracker's CheckDraw reports.
 */
inline void RecordStencilState(VkCommandBuffer cmd, const StencilState& state, DynamicStateTracker* tracker = nullptr)
{
    vkCmdSetStencilTestEnable(cmd, state.test ? VK_TRUE : VK_FALSE);
    for (const auto& [face, ops] : {std::pair{VK_STENCIL_FACE_FRONT_BIT, state.front}, std::pair{VK_STENCIL_FACE_BACK_BIT, state.back}})
    {
        vkCmdSetStencilOp(cmd, face, ops.failOp, ops.passOp, ops.depthFailOp, ops.compareOp);
        vkCmdSetStencilCompareMask(cmd, face, ops.compareMask);
        vkCmdSetStencilWriteMask(cmd, face, ops.writeMask);
        vkCmdSetStencilReference(cmd, face, ops.reference);
    }
    if (tracker)
        for (const VkDynamicState s : StencilStateDynamics()) tracker->Set(s);
}

/// @brief Records the six vkCmdSet... commands of @p state into @p cmd, and, given @p tracker, notes each there; when
///        @p state has a stencil, RecordStencilState of it after them.
void RecordDrawState(VkCommandBuffer cmd, const DrawState& state, DynamicStateTracker* tracker = nullptr);

} // namespace FRG::Pipelines