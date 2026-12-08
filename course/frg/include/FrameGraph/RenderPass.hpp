/**
 * @file    RenderPass.hpp
 * @brief   Render pass objects: attachments, subpasses, and the dependencies between them.
 * @details Design discussion: lessons/67-render-passes-and-subpasses.html
 *
 * The course renders with dynamic rendering (Lesson 21's pipelines, Lesson 36's frames): a rendering names its
 * attachments when it begins. A render pass object is the older way, and still the way a tiled GPU is told that a
 * second subpass reads the first one's pixels where they are: everything about the rendering, its subpasses and the
 * dependencies between them, declared once, before any command is recorded.
 */
#pragma once

#include <FrameGraph/RenderGraph.hpp>
#include <Core/Result.hpp>
#include <Core/UniqueHandle.hpp>

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::FrameGraph
{

/// @brief One attachment of a render pass: an image the framebuffer gives, and what happens to it at the start and end.
struct AttachmentDesc final
{
    VkFormat              format{VK_FORMAT_UNDEFINED};
    VkSampleCountFlagBits samples{VK_SAMPLE_COUNT_1_BIT};
    VkAttachmentLoadOp    load{VK_ATTACHMENT_LOAD_OP_CLEAR};        ///< at its first use in the render pass
    VkAttachmentStoreOp   store{VK_ATTACHMENT_STORE_OP_STORE};      ///< at its last
    VkImageLayout         initialLayout{VK_IMAGE_LAYOUT_UNDEFINED}; ///< the layout it is in when the render pass begins
    VkImageLayout         finalLayout{VK_IMAGE_LAYOUT_UNDEFINED};   ///< the layout the render pass leaves it in
};

/// @brief One subpass: the attachments it writes and reads, by index into RenderPassDesc::attachments.
struct SubpassDesc final
{
    std::vector<uint32_t>   colour;   ///< written as colour, at fragment output locations 0, 1, ...
    std::vector<uint32_t>   input;    ///< read with subpassLoad, at input_attachment_index 0, 1, ...
    std::optional<uint32_t> depth;    ///< the depth attachment, tested and written
};

/// @brief One dependency: work of subpass @c src before work of subpass @c dst. VK_SUBPASS_EXTERNAL for what is
///        recorded before the render pass (as @c src) or after it (as @c dst).
struct DependencyDesc final
{
    uint32_t              src{0u};
    uint32_t              dst{0u};
    VkPipelineStageFlags2 srcStage{0u};
    VkAccessFlags2        srcAccess{0u};
    VkPipelineStageFlags2 dstStage{0u};
    VkAccessFlags2        dstAccess{0u};
    bool                  byRegion{false};   ///< VK_DEPENDENCY_BY_REGION_BIT: each pixel waits only for the same pixel
};

/// @brief A whole render pass, as data.
struct RenderPassDesc final
{
    std::vector<AttachmentDesc> attachments;
    std::vector<SubpassDesc>    subpasses;
    std::vector<DependencyDesc> dependencies;
};

/// @brief What a subpass does with one attachment.
enum class AttachmentUse
{
    None,
    Colour,
    Input,
    Depth,
};

/**
 * @brief   What @p subpass does with @p attachment.
 * @par What must hold
 * Colour when it is in @c colour, Input in @c input, Depth when it is @c depth; None otherwise. An attachment in two
 * of them is what ValidateRenderPass reports; here the first that holds, in that order.
 */
[[nodiscard]] AttachmentUse UseIn(const SubpassDesc& subpass, uint32_t attachment) noexcept;

/**
 * @brief   The dependencies a render pass needs, from what its subpasses do with each attachment.
 *
 * @details Lesson 65's idea again, inside one render pass: nobody declares a dependency; one exists because one
 *          subpass writes an attachment that a later one uses.
 *
 * @par What must hold
 * Between each use of an attachment and every earlier use of it, in subpass order, when either writes (a colour or a
 * depth use): a dependency from the earlier subpass to the later, by region. As Lesson 65's DependenciesOf, every
 * earlier use, so that no subpass relies on two dependencies lining up into a chain. Its source: the earlier use's
 * stage, and its access only if it writes. Its destination: the later use's stage and access. A colour use is
 * COLOR_ATTACHMENT_OUTPUT with COLOR_ATTACHMENT_READ and _WRITE; an input use FRAGMENT_SHADER with
 * INPUT_ATTACHMENT_READ; a depth use EARLY_FRAGMENT_TESTS and LATE_FRAGMENT_TESTS with DEPTH_STENCIL_ATTACHMENT_READ
 * and _WRITE. As in Lesson 66, a source access is only the writes.
 *
 * A store is a write of its own, in the last subpass that uses the attachment, whether it keeps the contents (STORE) or
 * not (DONT_CARE). STORE_OP_NONE writes nothing only while the render pass writes nothing to the attachment; once it
 * has, Vulkan says NONE "behaves identically to VK_ATTACHMENT_STORE_OP_DONT_CARE", so it writes too. Written means
 * here: some subpass uses the attachment as colour or depth, or its load is CLEAR or DONT_CARE (the two loads Vulkan
 * gives a write access; whether a load counts Vulkan does not say, so this is the cautious reading: one wait more).
 * The store is at COLOR_ATTACHMENT_OUTPUT with COLOR_ATTACHMENT_WRITE for a colour format, at LATE_FRAGMENT_TESTS with
 * DEPTH_STENCIL_ATTACHMENT_WRITE for a depth one (AspectFromFormat). So the
 * last use's masks include the store's: the dependency into that subpass waits with them too (Lesson 67 measured the
 * store after an input use, left out: a write-after-write hazard, for STORE and for DONT_CARE).
 *
 * Then, for each attachment whose store is STORE and that a subpass uses, a dependency from the last subpass that uses
 * it to VK_SUBPASS_EXTERNAL: the source as above, the destination @p after's stage and access (Lesson 66's
 * StageAccessFor), not by region: what comes after is not the render pass.
 *
 * Two dependencies with the same @c src and @c dst are one, their masks ORed, by region only if both were. The result
 * is in order of @c src, then @c dst, VK_SUBPASS_EXTERNAL last.
 *
 * @par What it does not derive: a dependency from VK_SUBPASS_EXTERNAL into the render pass
 * None is made. Vulkan then adds an implicit one, from VK_SUBPASS_EXTERNAL to the first subpass that uses an
 * attachment, but "only if there exists an automatic layout transition away from initialLayout": its source stage is
 * VK_PIPELINE_STAGE_NONE with no access, its destination VK_PIPELINE_STAGE_ALL_COMMANDS_BIT with the attachment reads
 * and writes. Its source waits for nothing: it orders the layout change, and nothing before the render pass. That is
 * enough when nothing before the render pass still uses the attachment, as when it starts in UNDEFINED, new or
 * fenced (every render pass of Lesson 67). An app adds one itself when work before the render pass wrote, or still
 * reads, an attachment the render pass uses (an attachment loaded with LOAD after other work, above all): from
 * VK_SUBPASS_EXTERNAL to the attachment's first subpass, its source the earlier work's stage and access (Lesson 66's
 * StageAccessFor of that work's usage), its destination the first use's stage and access as above.
 */
[[nodiscard]] std::vector<DependencyDesc> DeriveDependencies(const RenderPassDesc& desc, Usage after);

/**
 * @brief   What is wrong with a render pass description, before Vulkan sees it. Empty when nothing is.
 *
 * @par What must hold
 * In this order, each message naming the subpass and attachment:
 * - an attachment index that is not below @c attachments.size();
 * - a depth reference to an attachment whose format has no depth aspect (Lesson 26's AspectFromFormat), and a
 *   colour reference to one whose format has; an input reference may be to either (a later subpass reading depth as
 *   an input attachment is allowed: VUID-VkSubpassDescription2-pInputAttachments-02897 asks only for a format that
 *   can be a colour or a depth/stencil attachment);
 * - an attachment that is both colour and input in one subpass: a feedback loop, which this engine does not support;
 * - a dependency whose @c src is after its @c dst, neither external (VUID-VkSubpassDependency2-srcSubpass-03084);
 * - a dependency with an access its stages cannot do, for the attachment accesses: INPUT_ATTACHMENT_READ needs
 *   FRAGMENT_SHADER, COLOR_ATTACHMENT_* needs COLOR_ATTACHMENT_OUTPUT, DEPTH_STENCIL_ATTACHMENT_* needs one of the
 *   fragment test stages; ALL_GRAPHICS or ALL_COMMANDS does for all (VUID-VkSubpassDependency2-srcAccessMask-03088
 *   for the source, dstAccessMask-03089 for the destination);
 * - a subpass that reads an attachment as input that an earlier subpass wrote, with no dependency from that subpass to
 *   this one whose destination waits for the read: FRAGMENT_SHADER (or ALL_GRAPHICS, ALL_COMMANDS) and
 *   INPUT_ATTACHMENT_READ (or MEMORY_READ). The words of an older validation layer, of Vulkan 1.3 (layer 1.4.357 no
 *   longer reports a missing dependency): "A dependency between subpasses i and j must exist but one is not specified".
 */
[[nodiscard]] std::vector<std::string> ValidateRenderPass(const RenderPassDesc& desc);

/// @brief Everything VkRenderPassCreateInfo2 points at, kept alive beside it.
struct RenderPassStorage final
{
    std::vector<VkAttachmentDescription2> attachments;
    std::vector<VkAttachmentReference2>   references;
    std::vector<VkSubpassDescription2>    subpasses;
    std::vector<VkMemoryBarrier2>         barriers;
    std::vector<VkSubpassDependency2>     dependencies;
};

/**
 * @brief   The create info for @p desc, pointing into @p storage.
 *
 * @par What must hold
 * Every pointer in the result points into @p storage, which is filled anew, and stays valid as long as @p storage is
 * neither changed nor destroyed. A vector that grows after a pointer into it was taken leaves the pointer dangling, so
 * @c references holds its whole size (every subpass's colour, input and depth) before the first is taken. Each
 * reference's layout follows from its use: COLOR_ATTACHMENT_OPTIMAL, SHADER_READ_ONLY_OPTIMAL,
 * DEPTH_STENCIL_ATTACHMENT_OPTIMAL; its aspect from the format (AspectFromFormat). Each dependency's masks are in a
 * VkMemoryBarrier2 chained to it, the synchronization2 way, and BY_REGION is in its flags when @c byRegion.
 */
[[nodiscard]] VkRenderPassCreateInfo2 MakeRenderPassCreateInfo(const RenderPassDesc& desc, RenderPassStorage& storage);

/// @brief A VkRenderPass, owned.
class RenderPass final
{
public:
    /**
     * @brief   Creates the render pass @p desc describes.
     * @par What must hold
     * ValidateRenderPass is judged first: any message is one InvalidArgument error listing them all, and Vulkan never
     * sees the description. Otherwise the render pass is made from MakeRenderPassCreateInfo with vkCreateRenderPass2; a
     * failure is VulkanCallFailed. Either error is logged once.
     */
    [[nodiscard]] static Core::Result<RenderPass> Create(const Devices::Device& device, const RenderPassDesc& desc);

    ~RenderPass() = default;
    RenderPass(const RenderPass&)            = delete;
    RenderPass& operator=(const RenderPass&) = delete;
    RenderPass(RenderPass&&) noexcept        = default;
    RenderPass& operator=(RenderPass&&) noexcept = default;

    [[nodiscard]] VkRenderPass Handle() const noexcept;
    [[nodiscard]] uint32_t     SubpassCount() const noexcept;

private:
    RenderPass() = default;

    struct RenderPassDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkRenderPass handle) const noexcept;
    };

    Core::UniqueHandle<VkRenderPass, RenderPassDeleter> pass_;
    uint32_t subpasses_{0u};
};

/// @brief A VkFramebuffer: the image views a render pass's attachments are, owned.
class Framebuffer final
{
public:
    /**
     * @brief   A framebuffer of @p views, one for each attachment, in order, all @p extent large.
     * @par What must hold
     * The framebuffer is of the render pass, the views, the extent and one layer. A failure of vkCreateFramebuffer is
     * VulkanCallFailed, logged once.
     */
    [[nodiscard]] static Core::Result<Framebuffer> Create(const Devices::Device& device, const RenderPass& pass,
                                                    std::span<const VkImageView> views, VkExtent2D extent);

    ~Framebuffer() = default;
    Framebuffer(const Framebuffer&)            = delete;
    Framebuffer& operator=(const Framebuffer&) = delete;
    Framebuffer(Framebuffer&&) noexcept        = default;
    Framebuffer& operator=(Framebuffer&&) noexcept = default;

    [[nodiscard]] VkFramebuffer Handle() const noexcept;

private:
    Framebuffer() = default;

    struct FramebufferDeleter final
    {
        VkDevice owner{VK_NULL_HANDLE};
        void operator()(VkFramebuffer handle) const noexcept;
    };

    Core::UniqueHandle<VkFramebuffer, FramebufferDeleter> framebuffer_;
};

/**
 * @brief   Begins @p pass on @p framebuffer over @p area (vkCmdBeginRenderPass2), its first subpass's commands
 *          @p contents: INLINE, or SECONDARY_COMMAND_BUFFERS when they come from secondaries (Lesson 61).
 * @par What must hold
 * @p clears are the clear values, by attachment index (an attachment that does not load CLEAR ignores its value), and
 * all of them reach Vulkan: pClearValues is @p clears, clearValueCount its size.
 */
void BeginRenderPass(VkCommandBuffer commandBuffer, const RenderPass& pass, const Framebuffer& framebuffer, VkRect2D area,
                     std::span<const VkClearValue> clears, VkSubpassContents contents = VK_SUBPASS_CONTENTS_INLINE);

/// @brief  On to the next subpass, its commands @p contents: vkCmdNextSubpass2.
void NextSubpass(VkCommandBuffer commandBuffer, VkSubpassContents contents = VK_SUBPASS_CONTENTS_INLINE);

/// @brief  Ends the render pass: vkCmdEndRenderPass2.
void EndRenderPass(VkCommandBuffer commandBuffer);

} // namespace FRG::FrameGraph