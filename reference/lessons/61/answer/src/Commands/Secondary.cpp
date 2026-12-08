#include "Pch.hpp"   // the standard library, for this module (frg/src/Commands/Pch.hpp)
#include <Commands/Secondary.hpp>
#include <Commands/Command.hpp>
#include <Core/VkNames.hpp>

using namespace FRG::Core;

namespace FRG::Commands
{
//@@ step 7
VkCommandBufferInheritanceRenderingInfo MakeInheritanceRendering(const InheritedRendering& rendering) noexcept
{
    VkCommandBufferInheritanceRenderingInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_RENDERING_INFO;
    info.colorAttachmentCount = static_cast<uint32_t>(rendering.colorFormats.size());
    info.pColorAttachmentFormats = rendering.colorFormats.data();          // points into rendering: keep it alive
    info.depthAttachmentFormat = rendering.depthFormat;
    info.stencilAttachmentFormat = rendering.stencilFormat;
    info.rasterizationSamples = rendering.samples;
    info.viewMask = rendering.viewMask;
    return info;
}

VkCommandBufferInheritanceInfo MakeInheritanceInfo(const InheritedQueries& queries,
                                                   const VkCommandBufferInheritanceRenderingInfo* rendering) noexcept
{
    VkCommandBufferInheritanceInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO;
    info.pNext = rendering;                                                 // null outside rendering
    info.occlusionQueryEnable = queries.occlusion ? VK_TRUE : VK_FALSE;
    info.queryFlags = queries.occlusionFlags;
    info.pipelineStatistics = queries.statistics;
    return info;                                                            // no render pass: dynamic rendering
}
//@@ end

//@@ step 8
Result<void> BeginSecondary(CommandBuffer& cb, const InheritedRendering* rendering, const InheritedQueries& queries,
                            VkCommandBufferUsageFlags usage)
{
    VkCommandBufferInheritanceRenderingInfo inheritedRendering{};          // both read during the call: the stack will do
    if (rendering)
        inheritedRendering = MakeInheritanceRendering(*rendering);
    const VkCommandBufferInheritanceInfo info = MakeInheritanceInfo(queries, rendering ? &inheritedRendering : nullptr);
    if (rendering)
        usage |= VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT;          // inside rendering: required; outside: wrong
    return cb.Begin(usage, &info);
}
//@@ end

//@@ step 9
namespace
{
std::string FormatName(VkFormat format)
{
    const std::string_view name = NameOf(format);
    return name.empty() ? "format " + std::to_string(static_cast<int>(format)) : std::string(name);
}
} // namespace

std::vector<std::string> ValidateSecondaryInRendering(VkRenderingFlags primaryFlags, const InheritedRendering& primary,
                                                      const InheritedRendering& secondary)
{
    std::vector<std::string> messages;
    if (!(primaryFlags & VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT))
        messages.push_back("the rendering was begun without VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT"
                           " (VUID-vkCmdExecuteCommands-flags-06024)");
    const VkRenderingFlags otherFlags =
        primaryFlags & ~VkRenderingFlags(VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT);
    if (otherFlags != 0u)                                                   // every secondary here is told flags 0
        messages.push_back("the rendering was begun with flags " + std::to_string(otherFlags) +
                           " besides CONTENTS_SECONDARY_COMMAND_BUFFERS, and a secondary is told none"
                           " (VUID-vkCmdExecuteCommands-flags-06026)");
    if (primary.colorFormats.size() != secondary.colorFormats.size())       // nothing to pair the formats with
        messages.push_back("the secondary was told " + std::to_string(secondary.colorFormats.size()) +
                           " colour attachments, the rendering has " + std::to_string(primary.colorFormats.size()) +
                           " (VUID-vkCmdExecuteCommands-colorAttachmentCount-06027)");
    else
        for (size_t i = 0; i < primary.colorFormats.size(); ++i)
            if (primary.colorFormats[i] != VK_FORMAT_UNDEFINED && primary.colorFormats[i] != secondary.colorFormats[i])
                messages.push_back("colour attachment " + std::to_string(i) + ": the secondary was told " +
                                   FormatName(secondary.colorFormats[i]) + ", the rendering has " +
                                   FormatName(primary.colorFormats[i]) + " (VUID-vkCmdExecuteCommands-imageView-06028)");
    if (primary.depthFormat != VK_FORMAT_UNDEFINED && primary.depthFormat != secondary.depthFormat)
        messages.push_back("depth: the secondary was told " + FormatName(secondary.depthFormat) + ", the rendering has " +
                           FormatName(primary.depthFormat) + " (VUID-vkCmdExecuteCommands-pDepthAttachment-06029)");
    if (primary.stencilFormat != VK_FORMAT_UNDEFINED && primary.stencilFormat != secondary.stencilFormat)
        messages.push_back("stencil: the secondary was told " + FormatName(secondary.stencilFormat) + ", the rendering has " +
                           FormatName(primary.stencilFormat) + " (VUID-vkCmdExecuteCommands-pStencilAttachment-06030)");
    bool anyColour = false;
    for (VkFormat format : primary.colorFormats)
        anyColour = anyColour || format != VK_FORMAT_UNDEFINED;
    std::string sampleRules;                                                // the rule of each kind of attachment it has
    if (anyColour)
        sampleRules = "VUID-vkCmdExecuteCommands-pNext-06035";
    if (primary.depthFormat != VK_FORMAT_UNDEFINED)
        sampleRules += (sampleRules.empty() ? "" : ", ") + std::string("VUID-vkCmdExecuteCommands-pNext-06036");
    if (primary.stencilFormat != VK_FORMAT_UNDEFINED)
        sampleRules += (sampleRules.empty() ? "" : ", ") + std::string("VUID-vkCmdExecuteCommands-pNext-06037");
    if (!sampleRules.empty() && primary.samples != secondary.samples)      // no attachment, no samples to compare
        messages.push_back("the secondary was told " + std::to_string(static_cast<int>(secondary.samples)) +
                           " samples, the attachments have " + std::to_string(static_cast<int>(primary.samples)) +
                           " (" + sampleRules + ")");
    if (primary.viewMask != secondary.viewMask)
        messages.push_back("the secondary was told view mask " + std::to_string(secondary.viewMask) + ", the rendering has " +
                           std::to_string(primary.viewMask) + " (VUID-vkCmdExecuteCommands-viewMask-06031)");
    return messages;
}
//@@ end

//@@ step 10
std::vector<std::string> ValidateInheritedQueries(const ActiveQueries& active, const InheritedQueries& secondary,
                                                  bool inheritedQueriesFeature)
{
    std::vector<std::string> messages;
    if (!active.occlusion && active.statistics == 0u)                       // no query active: nothing to inherit
        return messages;
    if (!inheritedQueriesFeature)                                           // 00101 fails, whatever the secondary was told
    {
        messages.push_back("a query is active, and the device has no inheritedQueries"
                           " (VUID-vkCmdExecuteCommands-commandBuffer-00101)");
        return messages;
    }
    if (active.occlusion && !secondary.occlusion)
        messages.push_back("an occlusion query is active, and the secondary was begun without occlusionQueryEnable"
                           " (VUID-vkCmdExecuteCommands-commandBuffer-00102)");
    if (active.occlusion && (active.occlusionFlags & ~secondary.occlusionFlags) != 0u)
        messages.push_back("the occlusion query's flags are not all in the secondary's queryFlags"
                           " (VUID-vkCmdExecuteCommands-commandBuffer-00103)");
    if ((active.statistics & ~secondary.statistics) != 0u)
        messages.push_back("the pipeline statistics query's statistics are not all in the secondary's"
                           " (VUID-vkCmdExecuteCommands-commandBuffer-00104)");
    return messages;
}
//@@ end

//@@ step 11
Result<void> ExecuteSecondaries(VkCommandBuffer primary, std::span<const VkCommandBuffer> secondaries)
{
    if (secondaries.empty())
        return Error(ErrorCode::InvalidArgument, "ExecuteSecondaries with no secondaries: Vulkan requires at least one");
    vkCmdExecuteCommands(primary, static_cast<uint32_t>(secondaries.size()), secondaries.data());
    return {};
}
//@@ end
} // namespace FRG::Commands
