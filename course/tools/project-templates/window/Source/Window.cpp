#include "Window.hpp"

#include <Framework/Steps.hpp>
#include <Resources/Image.hpp>

#include <cmath>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

Window::Window() : App("Window", "An empty window: a colour that drifts, frame by frame")
{
    AddOption("speed", "How fast the colour drifts", speed_);
}

Result<void> Window::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] { return CreateDevice(Devices::DeviceFeatureSet{}); }},
    });
}

Result<void> Window::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    // The colour of this frame: three waves a third of a turn apart, one for each of red, green and blue.
    const float t = 0.02f * speed_ * static_cast<float>(frame.Index());
    const VkClearColorValue colour{{0.5f + 0.4f * std::sin(t), 0.5f + 0.4f * std::sin(t + 2.1f), 0.5f + 0.4f * std::sin(t + 4.2f), 1.f}};

    // The target: cleared, then left in the layout the framework expects (it presents or captures it).
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &colour, 1u, &all);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
