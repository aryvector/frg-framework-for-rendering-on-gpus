//@@ step 14
#include "Life.hpp"

//@@ step 16
#include <Commands/Command.hpp>
//@@ step 14
#include <Common/Colour.hpp>
//@@ step 16
#include <Common/CpuRandom.hpp>
//@@ step 18
#include <Core/Log.hpp>
//@@ step 14
#include <Framework/Steps.hpp>
//@@ step 18
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 16
#include <Resources/Buffer.hpp>
//@@ step 19
#include <Sync/Sync.hpp>
//@@ step 14

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 15
constexpr uint32_t kSize  = 121u;   // cells a side: not a multiple of 8, so the last group of a row is mostly empty
constexpr uint32_t kCell  = 4u;     // pixels a cell, on the target
//@@ step 18
constexpr uint32_t kGroup = 8u;     // the shader's local size, 8 x 8
//@@ step 14
// The frame around the board says what the check found: grey before it runs, green for a match, red for a mismatch.
constexpr uint32_t kNotChecked = 0x4C566Au;
//@@ step 20
constexpr uint32_t kMatch      = 0x2E9E5Bu;
constexpr uint32_t kMismatch   = 0xD62828u;
//@@ step 14
} // namespace

Life::Life() : App("Life", "The Game of Life on a torus, checked against the CPU")
{
//@@ step 16
    AddOption("generations", "The generation checked against the CPU's (even: it is read from layer 0)", generations_);
    AddOption("seed", "The random seed of generation 0", seed_);
    AddOption("density", "Percent of cells alive in generation 0", density_);
//@@ step 14
}
//@@ step 16

std::vector<uint32_t> Life::Step(const std::vector<uint32_t>& now, uint32_t size)
{
    std::vector<uint32_t> next(now.size(), 0u);
    for (uint32_t y = 0; y < size; ++y)
        for (uint32_t x = 0; x < size; ++x)
        {
            uint32_t neighbours = 0u;
            for (uint32_t dy = size - 1u; dy <= size + 1u; ++dy)      // -1, 0, +1, kept unsigned by adding size
                for (uint32_t dx = size - 1u; dx <= size + 1u; ++dx)
                    if ((dx != size || dy != size) && now[((y + dy) % size) * size + (x + dx) % size] > 0u)
                        ++neighbours;
            const uint32_t age = now[y * size + x];
            if (age > 0u)
                next[y * size + x] = (neighbours == 2u || neighbours == 3u) ? age + 1u : 0u;
            else
                next[y * size + x] = neighbours == 3u ? 1u : 0u;
        }
    return next;
}
//@@ step 14

Result<void> Life::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
//@@ step 15
        {"images", [&] { return MakeImages(); }},
//@@ step 16
        {"seed", [&] { return MakeSeed(); }},
//@@ step 18
        {"sets", [&] { return MakeSets(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 14
    });
}
//@@ step 15

Result<void> Life::MakeImages()
{
    if (TargetWidth() < kSize * kCell || TargetHeight() < kSize * kCell)
        return Failed(ErrorCode::InvalidArgument, "the target must be at least " + std::to_string(kSize * kCell) +
                                                      " pixels each way to hold the board");
    // The state: one image, two layers, a cell's age in each texel.
    Resources::ImageBuilder state;
    state.SetExtent(kSize, kSize)
        .SetFormat(VK_FORMAT_R32_UINT)
        .SetArrayLayers(2u)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
        .SetDebugName("state");
    stateDesc_ = state.Desc();
    if (auto made = state.Build(Device(), Allocator()).MoveInto(state_); !made)
        return made;
    for (uint32_t layer = 0; layer < 2u; ++layer)
    {
        Resources::ImageViewDesc view;
        view.type      = VK_IMAGE_VIEW_TYPE_2D;
        view.range     = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, layer, 1u};
        view.debugName = "state layer " + std::to_string(layer);
        if (auto made = Resources::ImageView::Create(Device(), state_->Handle(), stateDesc_, view).MoveInto(layer_[layer]);
            !made)
            return made;
    }
    return Resources::ImageBuilder()
        .SetExtent(kSize, kSize)
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}
//@@ step 16

Result<void> Life::MakeSeed()
{
    if (generations_ % 2u != 0u)
        return Failed(ErrorCode::InvalidArgument, "--generations must be even: generation k is in layer k % 2, and "
                                                  "ReadBack reads layer 0");
    // Generation 0, the same every run: a fixed seed, cells row after row.
    Common::CpuRandom random(seed_);
    start_.assign(kSize * kSize, 0u);
    for (uint32_t& cell : start_)
        cell = random.Below(100u) < density_ ? 1u : 0u;
    // The CPU's run, the reference: a different program from the shader, computing the same rule.
    expected_ = start_;
    for (uint32_t g = 0; g < generations_; ++g)
        expected_ = Step(expected_, kSize);

    // Generation 0 into layer 0; both layers then wait in GENERAL, where the shader reads and writes them.
    std::optional<Resources::Buffer> upload;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(start_),
                                          VK_BUFFER_USAGE_TRANSFER_SRC_BIT, "generation 0")
                        .MoveInto(upload);
        !made)
        return made;
    const VkImage image = state_->Handle();
    const VkBufferImageCopy copy = Resources::MakeBufferImageCopy(stateDesc_, 0u, 0u, 1u);
    return Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
        Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                   VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        vkCmdCopyBufferToImage(cb, upload->Handle(), image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &copy);
        Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                   VK_IMAGE_LAYOUT_GENERAL);
    });
}
//@@ step 18

Result<void> Life::MakeSets()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 3)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    for (uint32_t s = 0; s < 2u; ++s)
    {
        if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_[s]); !made)
            return made;
        Descriptors::DescriptorWriter()
            .WriteImage(0, layer_[s]->Handle(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .WriteImage(1, layer_[1u - s]->Handle(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL,
                        VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .WriteImage(2, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .Update(Device(), set_[s]);
    }
    return Ok();
}

Result<void> Life::MakePipeline()
{
    groups_ = Pipelines::DispatchFor({kSize, kSize, 1u}, {kGroup, kGroup, 1u});
    const auto problems =
        Pipelines::ValidateDispatch(groups_, {kGroup, kGroup, 1u}, Pipelines::QueryComputeLimits(Device().PhysicalHandle()));
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    LogInfo() << LogCategory() << "the board: " << groups_.x << " x " << groups_.y << " groups of 8 x 8" << End();
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/life.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .Build(Device())
        .MoveInto(pipeline_);
}
//@@ step 20

Result<void> Life::Check()
{
    // Generation `generations_` is in layer 0 (it is even), and the frame before wrote it: its fence has been waited.
    std::vector<std::byte> bytes;
    if (auto made = Resources::ReadBack(Device(), Allocator(), SetupPool(), state_->Handle(), VK_IMAGE_LAYOUT_GENERAL,
                                        {kSize, kSize}, 4u)
                        .MoveInto(bytes);
        !made)
        return made;
    std::vector<uint32_t> gpu(kSize * kSize);
    std::memcpy(gpu.data(), bytes.data(), gpu.size() * sizeof(uint32_t));
    uint32_t differ = 0u, aliveGpu = 0u, aliveCpu = 0u;
    for (size_t i = 0; i < gpu.size(); ++i)
    {
        differ += gpu[i] != expected_[i] ? 1u : 0u;
        aliveGpu += gpu[i] > 0u ? 1u : 0u;
        aliveCpu += expected_[i] > 0u ? 1u : 0u;
    }
    verdict_ = differ == 0u ? Verdict::Match : Verdict::Mismatch;
    LogInfo() << LogCategory() << "generation " << generations_ << ": " << aliveGpu << " cells alive on the GPU, "
              << aliveCpu << " on the CPU, " << differ << " cells differ" << End();
    return Ok();
}
//@@ step 14

Result<void> Life::ExecuteIteration(Frame& frame)
{
//@@ step 19
    // Frame k shows generation k, and computes generation k + 1.
//@@ step 20
    if (frame.Index() == generations_)
        if (auto checked = Check(); !checked)
            return checked;
//@@ step 19

//@@ step 14
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 19

    // One dispatch: generation k from layer k % 2 into the other layer, and generation k painted into the picture.
    const uint32_t slot = ring_.SlotFor(frame.Index());
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_->Layout(), 0, 1, &set_[slot], 0, nullptr);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    // The next frame's dispatch reads what this one wrote.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 14

//@@ step 14 until 19
    // The target: cleared to grey, the colour of "not checked yet", then left as the framework expects.
//@@ step 19
    // The target: cleared to the verdict's colour, then the board blitted onto it, each cell kCell pixels wide.
//@@ step 14
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 14 until 20
    const uint32_t frameColour = kNotChecked;
//@@ step 20
    const uint32_t frameColour = verdict_ == Verdict::Match ? kMatch : verdict_ == Verdict::Mismatch ? kMismatch : kNotChecked;
//@@ step 14
    const VkClearColorValue clear = Common::Colour::FromHex(frameColour).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &clear, 1u, &all);
//@@ step 19
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_BLIT_BIT,
                              VK_ACCESS_2_TRANSFER_WRITE_BIT);
    const int32_t side = static_cast<int32_t>(kSize * kCell);
    const int32_t x0 = (static_cast<int32_t>(TargetWidth()) - side) / 2;
    const int32_t y0 = (static_cast<int32_t>(TargetHeight()) - side) / 2;
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = {static_cast<int32_t>(kSize), static_cast<int32_t>(kSize), 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[0]  = {x0, y0, 0};
    blit.dstOffsets[1]  = {x0 + side, y0 + side, 1};
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u,
                   &blit, VK_FILTER_NEAREST);
//@@ step 14
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
