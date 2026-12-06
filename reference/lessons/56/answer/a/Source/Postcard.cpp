//@@ step 8
#include "Postcard.hpp"

#include <Common/Colour.hpp>
//@@ step 11
#include <Core/Log.hpp>
//@@ step 8
#include <Framework/Steps.hpp>
//@@ step 11
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 12
#include <Sync/Sync.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 9
constexpr uint32_t kCardWidth  = 481u;   // not a multiple of 8: the last group of each row is mostly empty
constexpr uint32_t kCardHeight = 321u;
//@@ step 11
constexpr uint32_t kGroup      = 8u;     // the shader's local size, 8 x 8
//@@ step 9
// The palette as a designer writes it: sRGB bytes, from far outside the set (t = 0) to its edge (t = 1).
constexpr std::array<uint32_t, 5> kPalette{0x0B1E3Fu, 0x1F6E8Cu, 0xF2E3B3u, 0xF29D35u, 0xB23A1Eu};
//@@ step 8
constexpr uint32_t kTable = 0x2E3440u;   // the table the card lies on, stored as it is (the target is UNORM)
} // namespace

Postcard::Postcard() : App("Postcard", "A Mandelbrot postcard, drawn by a compute shader")
{
//@@ step 9
    AddOption("centre_x", "The real part at the middle of the picture", centreX_);
    AddOption("centre_y", "The imaginary part at the middle of the picture", centreY_);
    AddOption("zoom", "How far in: 1 shows 3.2 units across", zoom_);
    AddOption("iterations", "The most iterations before a point counts as inside the set", iterations_);
//@@ step 8
}

Result<void> Postcard::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
//@@ step 9
        {"card", [&] { return MakeCard(); }},
        {"view", [&] { return MakeView(); }},
//@@ step 11
        {"set", [&] { return MakeSet(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 8
    });
}
//@@ step 9

Result<void> Postcard::MakeCard()
{
    if (TargetWidth() < kCardWidth || TargetHeight() < kCardHeight)
        return Failed(ErrorCode::InvalidArgument, "the target must be at least " + std::to_string(kCardWidth) + " x " +
                                                      std::to_string(kCardHeight) + " to hold the card");
    return Resources::ImageBuilder()
        .SetExtent(kCardWidth, kCardHeight)
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("card")
        .Build(Device(), Allocator())
        .MoveInto(card_);
}

Result<void> Postcard::MakeView()
{
    View view{};
    view.centre     = {centreX_, centreY_};
    view.scale      = 3.2f / (zoom_ * static_cast<float>(kCardWidth - 1u));
    view.iterations = iterations_;
    for (size_t i = 0; i < kPalette.size(); ++i)
    {
        const Common::Colour c = Common::Colour::FromHex(kPalette[i]);   // the stored sRGB values
        view.stops[i] = {Common::SrgbToLinear(c.r), Common::SrgbToLinear(c.g), Common::SrgbToLinear(c.b), 1.f};
    }
    return Resources::HostBuffer(Device(), Allocator(), std::span<const View>(&view, 1u), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,
                                 "view")
        .MoveInto(view_);
}
//@@ step 11

Result<void> Postcard::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, card_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteBuffer(1, view_->Handle(), 0, sizeof(View), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Postcard::MakePipeline()
{
    groups_ = Pipelines::DispatchFor({kCardWidth, kCardHeight, 1u}, {kGroup, kGroup, 1u});
    const auto problems =
        Pipelines::ValidateDispatch(groups_, {kGroup, kGroup, 1u}, Pipelines::QueryComputeLimits(Device().PhysicalHandle()));
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << "the card: " << groups_.x << " x " << groups_.y << " groups of 8 x 8" << End();
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/postcard.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .Build(Device())
        .MoveInto(pipeline_);
}
//@@ step 8

Result<void> Postcard::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 12

    // The shader writes the card: in GENERAL, the layout a storage image is written in.
    const VkImage card = card_->Handle();
    Resources::TransitionImage(cb, card, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    Resources::TransitionImage(cb, card, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 8

//@@ step 8 until 12
    // The target: cleared to the table, then left as the framework expects.
//@@ step 12
    // The target: cleared to the table, then the card blitted onto its middle, then left as the framework expects.
//@@ step 8
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue table = Common::Colour::FromHex(kTable).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &table, 1u, &all);
//@@ step 12
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_BLIT_BIT,
                              VK_ACCESS_2_TRANSFER_WRITE_BIT);
    const int32_t x0 = static_cast<int32_t>((TargetWidth() - kCardWidth) / 2u);
    const int32_t y0 = static_cast<int32_t>((TargetHeight() - kCardHeight) / 2u);
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = {static_cast<int32_t>(kCardWidth), static_cast<int32_t>(kCardHeight), 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[0]  = {x0, y0, 0};
    blit.dstOffsets[1]  = {x0 + static_cast<int32_t>(kCardWidth), y0 + static_cast<int32_t>(kCardHeight), 1};
    vkCmdBlitImage(cb, card, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit,
                   VK_FILTER_NEAREST);
//@@ step 8
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
