#include "Clear.hpp"

#include <Framework/Steps.hpp>
#include <Resources/Image.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{
Clear::Clear() : App("Clear", "Clears the target to a colour")
{
    AddChoiceOption("colour", "The colour", ChoiceTable<Common::Colour>{{"plum", Common::Colours::Plum},
                                                                      {"green", Common::Colours::Green}},
                    colour_, "plum");
    AddOption("fail_at", "Fail at this step of Setup (to see a failure)", failAt_);
    AddOption("wrong_layout", "Leave the target in GENERAL (to see the validation layer fail a run)", wrongLayout_);
}

Result<void> Clear::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] { return CreateDevice(Devices::DeviceFeatureSet{}); }},
        {"nothing", [&] { return failAt_ == 2u ? Failed(ErrorCode::NotSupported, "asked to fail") : Ok(); }},
    });
}

Result<void> Clear::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
    // The target starts every frame in UNDEFINED, and must end it in Target().FinalLayout().
    const VkImage image = frame.Target().Image();
    Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue clear = colour_.AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear, 1u, &all);
    const VkImageLayout last = wrongLayout_ ? VK_IMAGE_LAYOUT_GENERAL : frame.Target().FinalLayout();
    Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, last);
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}
} // namespace Apps
