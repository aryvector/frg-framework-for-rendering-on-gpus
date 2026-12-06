#include "Pch.hpp"   // the standard library, for this module (frg/src/Framework/Pch.hpp)
#include <Framework/App.hpp>

using namespace FRG::Core;

namespace FRG::Framework
{
//@@ step 12
void Frame::SetViewportAndScissor(VkCommandBuffer commandBuffer) const
{
    const VkExtent2D extent = target_->Extent();
    const VkViewport viewport{0.f, 0.f, static_cast<float>(extent.width), static_cast<float>(extent.height), 0.f, 1.f};
    const VkRect2D scissor{{0, 0}, extent};
    vkCmdSetViewport(commandBuffer, 0u, 1u, &viewport);
    vkCmdSetScissor(commandBuffer, 0u, 1u, &scissor);
}

Result<void> Frame::Submit(VkCommandBuffer commandBuffer)
{
    if (submits_ > 0u)                                    // the fence is already on its way: a second signal is invalid
        return Error{ErrorCode::InvalidArgument,
                     "Frame::Submit called twice in frame " + std::to_string(index_) + ": a frame submits once"};
    VkCommandBufferSubmitInfo commands{};
    commands.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
    commands.commandBuffer = commandBuffer;
    VkSemaphoreSubmitInfo wait{};                         // with a window: the image is the presentation engine's until then
    wait.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
    wait.semaphore = acquired_;
    wait.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    VkSemaphoreSubmitInfo signal{};                       // with a window: presenting waits for this
    signal.sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
    signal.semaphore = readyToPresent_;
    signal.stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
    VkSubmitInfo2 submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
    submit.waitSemaphoreInfoCount = acquired_ != VK_NULL_HANDLE ? 1u : 0u;
    submit.pWaitSemaphoreInfos = &wait;
    submit.commandBufferInfoCount = 1u;
    submit.pCommandBufferInfos = &commands;
    submit.signalSemaphoreInfoCount = readyToPresent_ != VK_NULL_HANDLE ? 1u : 0u;
    submit.pSignalSemaphoreInfos = &signal;
    FRG_CHECK(vkQueueSubmit2(queue_, 1u, &submit, fence_));
    ++submits_;
    return Ok();
}
//@@ end
} // namespace FRG::Framework
