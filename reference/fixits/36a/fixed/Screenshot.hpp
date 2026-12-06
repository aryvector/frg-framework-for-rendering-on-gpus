// fixit 36a - the colleague's screenshot: one pixel of the frame's image, copied into a buffer the CPU can read.
#pragma once
#include <Resources/Buffer.hpp>
#include <Resources/Image.hpp>
#include <Presentation/Swapchain.hpp>

// Records, into the frame's command buffer, a copy of pixel (x, y) of the frame's colour image into `into` (4 bytes),
// and the barrier that lets the CPU read it once the frame's fence is signalled. Call it after drawing, before
// EndFrame.
inline void RecordScreenshot(const FRG::Presentation::FrameContext& frame, const FRG::Resources::Buffer& into, int32_t x, int32_t y)
{
    const VkCommandBuffer cb = frame.commandBuffer;
    FRG::Resources::TransitionImage(cb, frame.colorImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                         VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    VkBufferImageCopy copy{};
    copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    copy.imageOffset = {x, y, 0};
    copy.imageExtent = {1u, 1u, 1u};
    vkCmdCopyImageToBuffer(cb, frame.colorImage, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, into.Handle(), 1u, &copy);
    FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    // Back to where BeginFrame left it: EndFrame's barrier moves it from COLOR_ATTACHMENT_OPTIMAL, and only from there.
    FRG::Resources::TransitionImage(cb, frame.colorImage, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                         VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
}
