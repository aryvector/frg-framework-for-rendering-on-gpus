#include "Pch.hpp"   // the standard library, for this module (frg/src/Commands/Pch.hpp)
#include <Commands/Secondary.hpp>
#include <Core/Log.hpp>

using namespace FRG::Core;

namespace FRG::Commands
{
//@@ step 14
VkCommandBufferInheritanceInfo MakeInheritanceInfo(const InheritedQueries& queries, const InheritedRenderPass& pass) noexcept
{
    VkCommandBufferInheritanceInfo info = MakeInheritanceInfo(queries, nullptr);   // the queries, as Lesson 61 made them
    info.renderPass = pass.renderPass;
    info.subpass = pass.subpass;
    info.framebuffer = pass.framebuffer;
    return info;
}

Result<void> BeginSecondary(CommandBuffer& cb, const InheritedRenderPass& pass, const InheritedQueries& queries,
                            VkCommandBufferUsageFlags usage)
{
    if (pass.renderPass == VK_NULL_HANDLE)
    {
        AssertionFailed("a render pass to inherit", "BeginSecondary for a render pass was given none");
        return Error{ErrorCode::InvalidArgument, "BeginSecondary for a render pass was given none"};
    }
    const VkCommandBufferInheritanceInfo inheritance = MakeInheritanceInfo(queries, pass);
    return cb.Begin(usage | VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT, &inheritance);   // run inside a render pass
}

std::vector<std::string> ValidateSecondaryInRenderPass(const InheritedRenderPass& primary, uint32_t subpassCount,
                                                       const InheritedRenderPass& secondary)
{
    std::vector<std::string> problems;
    if (secondary.renderPass == VK_NULL_HANDLE)
    {
        problems.push_back("the secondary was begun for no render pass: it cannot run inside one "
                           "(VUID-vkCmdExecuteCommands-pBeginInfo-06020)");
        return problems;   // nothing else to compare
    }
    if (secondary.renderPass != primary.renderPass)
        problems.push_back("the secondary was begun for another render pass than the primary's, which the check cannot "
                           "show to be compatible (VUID-vkCmdExecuteCommands-pBeginInfo-06020)");
    if (secondary.subpass >= subpassCount)
    {
        problems.push_back("the secondary was begun for subpass " + std::to_string(secondary.subpass) + " of a render pass of " +
                           std::to_string(subpassCount) + " (VUID-VkCommandBufferBeginInfo-flags-06001)");
        return problems;   // no such subpass to compare with the primary's
    }
    if (secondary.subpass != primary.subpass)
        problems.push_back("the secondary was begun for subpass " + std::to_string(secondary.subpass) + ", and runs in subpass " +
                           std::to_string(primary.subpass) + " (VUID-vkCmdExecuteCommands-pCommandBuffers-06019)");
    if (secondary.framebuffer != VK_NULL_HANDLE && secondary.framebuffer != primary.framebuffer)
        problems.push_back("the secondary was begun for another framebuffer than the primary's "
                           "(VUID-vkCmdExecuteCommands-pCommandBuffers-00099)");
    return problems;
}
//@@ end
} // namespace FRG::Commands
