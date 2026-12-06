//@@ step 17
#include "Poster.hpp"

//@@ step 19
#include <Commands/Command.hpp>
//@@ step 17
#include <Common/Colour.hpp>
//@@ step 19
#include <Core/Log.hpp>
//@@ step 17
#include <Framework/Steps.hpp>
//@@ step 19
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Sync/Sync.hpp>
//@@ step 17

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 19
constexpr uint32_t kWidth  = 470u;   // the picture: neither side a multiple of the group's 16
constexpr uint32_t kHeight = 250u;
constexpr uint32_t kGroup  = 16u;    // paint.comp's and histogram.comp's local size, 16 x 16
//@@ step 21
constexpr uint32_t kBins   = 64u;
//@@ step 19
constexpr VkRect2D kPicture{{21, 16}, {kWidth, kHeight}};   // where the picture goes on the poster
//@@ step 23
constexpr VkRect2D kPanel{{21, 280}, {470u, 160u}};         // the chart's dark panel
constexpr VkRect2D kChart{{32, 285}, {448u, 150u}};         // the bars' viewport: 64 bars of 7 pixels, 150 high
//@@ step 24
// The sweep: sizes at the edges of a group, and the picture's own.
constexpr std::array<VkExtent2D, 8> kCases{{{1u, 1u}, {15u, 15u}, {16u, 16u}, {17u, 17u}, {1u, 250u}, {470u, 1u},
                                            {33u, 47u}, {470u, 250u}}};
//@@ step 17
constexpr uint32_t kPaper      = 0xEDE3D0u;
//@@ step 23
constexpr uint32_t kPanelInk   = 0x1B1E2Bu;
//@@ step 24
constexpr uint32_t kNotChecked = 0x4C566Au;
constexpr uint32_t kMatch      = 0x2E9E5Bu;
constexpr uint32_t kMismatch   = 0xD62828u;

VkRect2D TileOf(size_t c) { return {{static_cast<int32_t>(21u + 60u * c), 452}, {50u, 36u}}; }
//@@ step 23

/// One rendering into the target over @p area, cleared to @p colour first: a draw may follow before it ends.
void BeginTargetRendering(VkCommandBuffer cb, VkImageView target, VkRect2D area, uint32_t colour)
{
    VkRenderingAttachmentInfo attachment{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    attachment.imageView   = target;
    attachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    attachment.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;     // clears the render area, and only it
    attachment.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    attachment.clearValue  = Common::Colour::FromHex(colour).AsClearValue();
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = area;
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &attachment;
    vkCmdBeginRendering(cb, &rendering);
}
//@@ step 17
} // namespace

Poster::Poster() : App("Poster", "A painted picture, its histogram counted in shared memory, and a sweep of sizes") {}
//@@ step 24

std::array<uint32_t, 64> Poster::Count(const std::vector<std::byte>& rgba, uint32_t stride, uint32_t width,
                                       uint32_t height)
{
    std::array<uint32_t, 64> bins{};
    for (uint32_t y = 0; y < height; ++y)
        for (uint32_t x = 0; x < width; ++x)
        {
            const size_t at = (static_cast<size_t>(y) * stride + x) * 4u;
            const uint32_t sum = static_cast<uint32_t>(rgba[at]) + static_cast<uint32_t>(rgba[at + 1u]) +
                                 static_cast<uint32_t>(rgba[at + 2u]);
            ++bins[sum / 12u];
        }
    return bins;
}
//@@ step 17

Result<void> Poster::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
//@@ step 19
        {"picture", [&] { return MakePicture(); }},
        {"paint", [&] { return Paint(); }},
//@@ step 21
        {"counting", [&] { return MakeCounting(); }},
//@@ step 23
        {"bars", [&] { return MakeBars(); }},
//@@ step 24
        {"sweep", [&] { return Sweep(); }},
//@@ step 17
    });
}
//@@ step 19

Result<void> Poster::MakePicture()
{
    if (TargetWidth() < 512u || TargetHeight() < 512u)
        return Failed(ErrorCode::InvalidArgument, "the poster is 512 x 512: the target must be at least that");
    // The groups of 16 x 16 that paint and count it, checked before any pipeline is made or anything recorded.
    const auto groups = Pipelines::DispatchFor({kWidth, kHeight, 1u}, {kGroup, kGroup, 1u});
    const auto problems =
        Pipelines::ValidateDispatch(groups, {kGroup, kGroup, 1u}, Pipelines::QueryComputeLimits(Device().PhysicalHandle()));
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << "the picture: " << groups.x << " x " << groups.y << " groups of 16 x 16" << End();
    return Resources::ImageBuilder()
        .SetExtent(kWidth, kHeight)
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> Poster::Paint()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(paintLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*paintLayout_).MoveInto(paintSet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .Update(Device(), paintSet_);
    if (auto made = Pipelines::ComputePipelineBuilder()
                        .SetShader(ShaderPath("Shaders/paint.comp"))
                        .AddDescriptorSetLayout(*paintLayout_)
                        .Build(Device())
                        .MoveInto(paintPipeline_);
        !made)
        return made;
    // Painted once: the picture never changes, and stays in GENERAL, where the counting reads it and the blit copies it.
    const Pipelines::DispatchSize groups = Pipelines::DispatchFor({kWidth, kHeight, 1u}, {kGroup, kGroup, 1u});
    const VkImage picture = picture_->Handle();
    return Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
        Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
        paintPipeline_->Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, paintPipeline_->Layout(), 0, 1, &paintSet_, 0, nullptr);
        vkCmdDispatch(cb, groups.x, groups.y, groups.z);
        // What the paint wrote, made visible to every later reader of it: the counts, the read-back, every frame's blit.
        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                  VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT);
    });
}
//@@ step 21

Result<void> Poster::MakeCounting()
{
    const std::array<uint32_t, kBins> zeros{};
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(zeros),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT |
                                              VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                                          "counts")
                        .MoveInto(counts_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(countLayout_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*countLayout_).MoveInto(countSet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteBuffer(1, counts_->Handle(), 0, kBins * sizeof(uint32_t), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), countSet_);
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/histogram.comp"))
        .AddDescriptorSetLayout(*countLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, 2u * sizeof(uint32_t))
        .Build(Device())
        .MoveInto(countPipeline_);
}

void Poster::RecordCount(VkCommandBuffer cb, uint32_t width, uint32_t height) const
{
    // The bins start at 0 for every count; the shader adds to them.
    vkCmdFillBuffer(cb, counts_->Handle(), 0u, VK_WHOLE_SIZE, 0u);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    countPipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, countPipeline_->Layout(), 0, 1, &countSet_, 0, nullptr);
    const uint32_t size[2]{width, height};
    vkCmdPushConstants(cb, countPipeline_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(size), size);
    const Pipelines::DispatchSize groups = Pipelines::DispatchFor({width, height, 1u}, {kGroup, kGroup, 1u});
    vkCmdDispatch(cb, groups.x, groups.y, groups.z);
}
//@@ step 23

Result<void> Poster::MakeBars()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/bars.vert"))
        .AddShader(ShaderPath("Shaders/bars.frag"))
        .AddVertexBinding(0u, sizeof(uint32_t), VK_VERTEX_INPUT_RATE_INSTANCE)   // one count a bar
        .AddVertexAttribute(0u, 0u, VK_FORMAT_R32_UINT, 0u)
        .SetCullMode(Pipelines::CullMode::None)
        .AddColorAttachment(TargetFormat())
        .Build(Device())
        .MoveInto(barsPipeline_);
}
//@@ step 24

Result<void> Poster::Sweep()
{
    // The picture's bytes, once: every case's reference is counted from them on the CPU.
    std::vector<std::byte> rgba;
    if (auto made = Resources::ReadBack(Device(), Allocator(), SetupPool(), picture_->Handle(), VK_IMAGE_LAYOUT_GENERAL,
                                        {kWidth, kHeight}, 4u)
                        .MoveInto(rgba);
        !made)
        return made;
    uint32_t matched = 0u;
    for (const VkExtent2D size : kCases)
    {
        if (auto counted = Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
                RecordCount(cb, size.width, size.height);
                Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                                 VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
            });
            !counted)
            return counted;
        if (auto seen = counts_->Invalidate(); !seen)
            return seen;
        std::array<uint32_t, kBins> gpu{};
        std::memcpy(gpu.data(), counts_->MappedData(), sizeof(gpu));
        const std::array<uint32_t, kBins> cpu = Count(rgba, kWidth, size.width, size.height);
        uint32_t differ = 0u, total = 0u;
        for (uint32_t b = 0; b < kBins; ++b)
        {
            differ += gpu[b] != cpu[b] ? 1u : 0u;
            total += gpu[b];
        }
        verdicts_.push_back(differ == 0u ? Verdict::Match : Verdict::Mismatch);
        matched += differ == 0u ? 1u : 0u;
        LogInfo() << LogCategory() << "case " << size.width << " x " << size.height << ": counted " << total << " of "
                  << size.width * size.height << ", " << differ << " of 64 bins differ" << End();
    }
    LogInfo() << LogCategory() << "the sweep: " << matched << " of " << kCases.size() << " cases match" << End();
    return Ok();
}
//@@ step 17

Result<void> Poster::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 21 until 23

    // The histogram of the whole picture, counted this frame: the bars will read it (Step 23).
    RecordCount(cb, kWidth, kHeight);
//@@ step 23

    // The histogram of the whole picture, counted this frame; the bars read it as their vertex input.
    RecordCount(cb, kWidth, kHeight);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT, VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT);
//@@ step 17 until 19

    // The paper.
//@@ step 19

    // The paper, and the picture on it.
//@@ step 17
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue paper = Common::Colour::FromHex(kPaper).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &paper, 1u, &all);
//@@ step 19
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_BLIT_BIT,
                              VK_ACCESS_2_TRANSFER_WRITE_BIT);
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = {static_cast<int32_t>(kWidth), static_cast<int32_t>(kHeight), 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[0]  = {kPicture.offset.x, kPicture.offset.y, 0};
    blit.dstOffsets[1]  = {kPicture.offset.x + static_cast<int32_t>(kWidth), kPicture.offset.y + static_cast<int32_t>(kHeight), 1};
    vkCmdBlitImage(cb, picture_->Handle(), VK_IMAGE_LAYOUT_GENERAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit,
                   VK_FILTER_NEAREST);
//@@ step 17 until 23
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 23

    // The chart: the panel cleared by its rendering, and 64 bars, one instance a bin, drawn in the chart's viewport.
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    BeginTargetRendering(cb, frame.Target().View(), kPanel, kPanelInk);
    barsPipeline_->Bind(cb);
    const VkViewport chart{static_cast<float>(kChart.offset.x), static_cast<float>(kChart.offset.y),
                           static_cast<float>(kChart.extent.width), static_cast<float>(kChart.extent.height), 0.f, 1.f};
    vkCmdSetViewport(cb, 0u, 1u, &chart);
    vkCmdSetScissor(cb, 0u, 1u, &kChart);
    counts_->BindAsVertexBuffer(cb, 0u);
    vkCmdDraw(cb, 6u, kBins, 0u, 0u);
    vkCmdEndRendering(cb);
//@@ step 24

    // The sweep's verdicts: a tile a case, each cleared by a rendering of its own area.
    for (size_t c = 0; c < kCases.size(); ++c)
    {
        const Verdict v = c < verdicts_.size() ? verdicts_[c] : Verdict::NotChecked;
        BeginTargetRendering(cb, frame.Target().View(), TileOf(c),
                             v == Verdict::Match ? kMatch : v == Verdict::Mismatch ? kMismatch : kNotChecked);
        vkCmdEndRendering(cb);
    }
//@@ step 23
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 17

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
