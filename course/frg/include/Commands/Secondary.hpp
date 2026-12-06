/**
 * @file    Secondary.hpp
 * @brief   Secondary command buffers: what one inherits from the primary that runs it, beginning one, the checks
 *          before vkCmdExecuteCommands, and the call.
 * @details Design discussion: lessons/61-secondary-command-buffers-and-inherited-queries.html
 */
#pragma once

#include <Commands/Command.hpp>
#include <Core/Result.hpp>

#include <vulkan/vulkan.h>

#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace FRG::Commands
{

/**
 * @brief   The attachments of a dynamic rendering, as a secondary that draws inside it must be told them, and as the
 *          primary's vkCmdBeginRendering has them: the two are compared field by field (ValidateSecondaryInRendering).
 */
struct InheritedRendering final
{
    std::vector<VkFormat> colorFormats;                  ///< one per colour attachment, in order; UNDEFINED where it has no image view
    VkFormat              depthFormat{VK_FORMAT_UNDEFINED};
    VkFormat              stencilFormat{VK_FORMAT_UNDEFINED};
    VkSampleCountFlagBits samples{VK_SAMPLE_COUNT_1_BIT};   ///< the attachments' sample count
    uint32_t              viewMask{0u};
};

/// The render pass a secondary runs inside, for a primary that uses render passes rather than dynamic rendering (Lesson 67).
struct InheritedRenderPass final
{
    VkRenderPass  renderPass{VK_NULL_HANDLE};
    uint32_t      subpass{0u};
    VkFramebuffer framebuffer{VK_NULL_HANDLE};   ///< optional: null if not known when recording; a known one may help a driver
};

/**
 * @brief   What a secondary may run inside: queries of the primary's that are active when it is executed.
 * @details Each field set needs a feature of the device. @c occlusion and @c occlusionFlags need inheritedQueries
 *          (VUID-VkCommandBufferInheritanceInfo-occlusionQueryEnable-00056, VUID-VkCommandBufferInheritanceInfo-queryFlags-02788);
 *          @c statistics needs pipelineStatisticsQuery (VUID-VkCommandBufferInheritanceInfo-pipelineStatistics-00058).
 *          An app asks for them in the DeviceFeatureSet it gives App::CreateDevice:
 *          `.Require(&VkPhysicalDeviceFeatures::inheritedQueries)`, `.Require(&VkPhysicalDeviceFeatures::pipelineStatisticsQuery)`.
 *          The default, every field off, needs neither. ValidateInheritedQueries checks the other half: a query active
 *          in the primary where the secondary runs.
 */
struct InheritedQueries final
{
    bool                          occlusion{false};      ///< occlusionQueryEnable: it may run inside an occlusion query
    VkQueryControlFlags           occlusionFlags{0u};    ///< queryFlags: PRECISE when the primary's query may be precise
    VkQueryPipelineStatisticFlags statistics{0u};        ///< the pipeline statistics it may run inside
};

/// The queries a primary has active where it executes its secondaries.
struct ActiveQueries final
{
    bool                          occlusion{false};
    VkQueryControlFlags           occlusionFlags{0u};    ///< the flags its occlusion query was begun with
    VkQueryPipelineStatisticFlags statistics{0u};        ///< the statistics of its active pipeline-statistics query's pool
};

/// @brief   The VkCommandBufferInheritanceRenderingInfo @p rendering describes: its count, formats, samples and view
///          mask. pColorAttachmentFormats points into @p rendering: keep it alive.
[[nodiscard]] VkCommandBufferInheritanceRenderingInfo MakeInheritanceRendering(const InheritedRendering& rendering) noexcept;

/// @brief   The VkCommandBufferInheritanceInfo of @p queries, with @p rendering (null outside rendering) as its pNext.
///          Its render pass, subpass and framebuffer stay null: the engine draws with dynamic rendering (Lesson 21).
[[nodiscard]] VkCommandBufferInheritanceInfo MakeInheritanceInfo(const InheritedQueries& queries,
                                                                 const VkCommandBufferInheritanceRenderingInfo* rendering) noexcept;

/**
 * @brief   Begins @p cb, a secondary command buffer, with what it inherits.
 * @details Where the buffer comes from: CommandPool::AllocateSecondary. A secondary recorded once and run frame after
 *          frame is allocated from a pool the app makes for it in Setup (CommandPool::Create with
 *          Device().GraphicsQueue().FamilyIndex(), and CommandPoolDesc's default RESET_COMMAND_BUFFER, so each buffer
 *          can be recorded again on its own), and kept as long as its buffers: one pool per thread that records
 *          (Lesson 60). SetupPool is not that pool: it is for ImmediateSubmit's one-off work in Setup.
 *          The usage: ONE_TIME_SUBMIT, the default, is for a secondary recorded again for each primary it runs in;
 *          once that primary has run, the secondary is invalid. A secondary kept and run again is begun without it
 *          (0). One that is pending in one primary while another records it (frames in flight), named twice in one
 *          vkCmdExecuteCommands, or recorded twice into the same primary needs VK_COMMAND_BUFFER_USAGE_SIMULTANEOUS_USE_BIT
 *          (VUID-vkCmdExecuteCommands-pCommandBuffers-00091, -00093, -00092). Lesson 61, Step 3 measured the one named twice.
 *
 * @par What must hold
 * @p cb is begun with @p usage, plus RENDER_PASS_CONTINUE when @p rendering is given, since a secondary run inside
 * rendering must be begun with it, and must not otherwise; and with the inheritance MakeInheritanceInfo gives for
 * @p queries, with MakeInheritanceRendering's for @p rendering chained when it is given. Both structures need live only
 * during the call, since vkBeginCommandBuffer reads them then: the stack will do.
 */
[[nodiscard]] Core::Result<void> BeginSecondary(CommandBuffer& cb, const InheritedRendering* rendering,
                                          const InheritedQueries& queries = {},
                                          VkCommandBufferUsageFlags usage = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);

/**
 * @brief   The inheritance for a secondary that runs inside subpass @p pass.subpass of @p pass.renderPass: what
 *          MakeInheritanceInfo gives for @p queries, with renderPass, subpass and framebuffer set from @p pass.
 */
[[nodiscard]] VkCommandBufferInheritanceInfo MakeInheritanceInfo(const InheritedQueries& queries,
                                                                 const InheritedRenderPass& pass) noexcept;

/**
 * @brief   Begins @p cb, a secondary, to run inside a render pass's subpass (Lesson 67).
 * @par What must hold
 * The usage gets VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT added: a secondary run inside a render pass must have
 * it. The inheritance is MakeInheritanceInfo(@p queries, @p pass). A null renderPass is a bug: AssertionFailed("a render
 * pass to inherit", ...), and the buffer is not begun (InvalidArgument).
 */
[[nodiscard]] Core::Result<void> BeginSecondary(CommandBuffer& cb, const InheritedRenderPass& pass,
                                                const InheritedQueries& queries = {},
                                                VkCommandBufferUsageFlags usage = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);

/**
 * @brief   Every way a secondary begun for @p secondary may not run where the primary is: subpass @p primary.subpass of
 *          @p primary.renderPass, a render pass of @p subpassCount subpasses (RenderPass::SubpassCount), with
 *          @p primary.framebuffer.
 *
 * @par What to check
 * In this order, each message naming its VUID: @p secondary with no render pass (it was begun for dynamic rendering,
 * or for work outside any: VUID-vkCmdExecuteCommands-pBeginInfo-06020), then stop; a render pass other than the
 * primary's (06020 asks for a compatible one; two handles say nothing of how their render passes were made, so the
 * check accepts only the same one); a subpass not below @p subpassCount (VUID-VkCommandBufferBeginInfo-flags-06001:
 * @p subpassCount is the primary's render pass's count, so for another render pass the subpass is compared with that
 * count), then stop; a subpass other than the primary's (VUID-vkCmdExecuteCommands-pCommandBuffers-06019); a framebuffer that
 * is not null and not the primary's (VUID-vkCmdExecuteCommands-pCommandBuffers-00099).
 */
[[nodiscard]] std::vector<std::string> ValidateSecondaryInRenderPass(const InheritedRenderPass& primary, uint32_t subpassCount,
                                                                     const InheritedRenderPass& secondary);

/**
 * @brief   Every way a secondary recorded for @p secondary disagrees with the rendering it is to run in, the
 *          primary's: @p primaryFlags and @p primary, as its vkCmdBeginRendering had them.
 *
 * @par What to check
 * In this order, each message naming its VUID of vkCmdExecuteCommands: @p primaryFlags without
 * CONTENTS_SECONDARY_COMMAND_BUFFERS (flags-06024); @p primaryFlags with any other flag (flags-06026: the secondary's
 * flags must equal the rendering's, CONTENTS aside, and MakeInheritanceRendering tells every secondary 0); the colour
 * attachment counts (colorAttachmentCount-06027); then, for each colour attachment the primary has a format for, the
 * formats (imageView-06028); the depth format, when the primary has one (pDepthAttachment-06029); the stencil format,
 * likewise (pStencilAttachment-06030); the samples, when the primary has any attachment, in one message naming the
 * rule of each kind it has: colour pNext-06035, depth pNext-06036, stencil pNext-06037; the view masks
 * (viewMask-06031). A count that differs stops the per-attachment comparison: there is nothing to pair.
 */
[[nodiscard]] std::vector<std::string> ValidateSecondaryInRendering(VkRenderingFlags primaryFlags, const InheritedRendering& primary,
                                                                    const InheritedRendering& secondary);

/**
 * @brief   Every way a secondary recorded with @p secondary may not run where the primary has @p active queries, on a
 *          device with or without the inheritedQueries feature.
 *
 * @par What to check
 * In this order, each message naming its VUID of vkCmdExecuteCommands: any query active without the feature
 * (commandBuffer-00101), then stop (the validation layer goes on, and reports 00102 too for an occlusion query, which
 * a secondary cannot meet without the feature: Lesson 61 measured it); an occlusion query active and the secondary without @c occlusion (00102); an
 * occlusion query whose flags the secondary's do not all include (00103); statistics of the active query that the
 * secondary's do not all include (00104).
 */
[[nodiscard]] std::vector<std::string> ValidateInheritedQueries(const ActiveQueries& active, const InheritedQueries& secondary,
                                                                bool inheritedQueriesFeature);

/// @brief   vkCmdExecuteCommands(primary, the secondaries). An empty list is refused, InvalidArgument, with no call:
///          Vulkan requires at least one (commandBufferCount-arraylength).
[[nodiscard]] Core::Result<void> ExecuteSecondaries(VkCommandBuffer primary, std::span<const VkCommandBuffer> secondaries);

} // namespace FRG::Commands