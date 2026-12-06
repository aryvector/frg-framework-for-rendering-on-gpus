#include "Blur.hpp"

#include <Commands/Command.hpp>
#include <Common/Colour.hpp>
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Sync/Sync.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kSize    = 1024u;   // the plaid, 1024 x 1024 texels
constexpr uint32_t kLine    = 64u;     // both blur shaders' local size: 64 texels of one row or one column
constexpr uint32_t kRadius  = 8u;      // the blur: each texel the average of the 17 along its row, or its column
constexpr uint32_t kTile    = kLine + 2u * kRadius;   // tiled.comp's tile: 64 texels and 8 each side, 80
constexpr uint32_t kGroup   = 8u;      // show.comp's local size, 8 x 8
constexpr uint32_t kPicture = 512u;
constexpr float    kBarMax  = 240.f;   // the longest bar, in pixels
constexpr uint32_t kTable   = 0x1E222Au;

constexpr std::array<const char*, 4> kWays{"rows, straight", "columns, straight", "rows, tiled", "columns, tiled"};

// The plaid: stripes every 64 texels each way, the later over the earlier. Stored bytes, as they are (UNORM).
uint32_t PlaidAt(uint32_t x, uint32_t y)
{
    const uint32_t u = x % 64u, v = y % 64u;
    uint32_t c = 0x141828u;                 // the cloth
    if (v >= 28u && v < 36u) c = 0x6E3C8Cu; // a purple band across
    if (u >= 28u && u < 36u) c = 0x287878u; // a teal band down
    if (v < 4u) c = 0x3C5ADCu;              // a blue stripe across
    if (u < 4u) c = 0xC83C3Cu;              // a red stripe down
    if (v == 62u) c = 0xF0DC50u;            // a yellow thread across
    if (u == 62u) c = 0xFFFFFFu;            // a white thread down
    return c;
}

// Numbers into words, as printf writes them.
std::string Text(const char* format, double a, double b)
{
    char line[160];
    std::snprintf(line, sizeof(line), format, a, b);
    return line;
}
} // namespace

Blur::Blur() : App("Blur", "A plaid blurred along its rows and its columns, straight and through a tile, timed")
{
    AddOption("runs", "Timed runs of each way; the median is shown", runs_);
}

Result<void> Blur::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
        {"source", [&] { return MakeSource(); }},
        {"results", [&] { return MakeResults(); }},
        {"blurs", [&] { return MakeBlurs(); }},
        {"measure", [&] { return Measure(); }},
        {"picture", [&] { return MakePicture(); }},
    });
}

Result<void> Blur::MakeSource()
{
    std::vector<std::byte> texels(kSize * kSize * 4u);
    for (uint32_t y = 0; y < kSize; ++y)
        for (uint32_t x = 0; x < kSize; ++x)
        {
            const uint32_t c = PlaidAt(x, y);
            std::byte* t = texels.data() + 4u * (y * kSize + x);
            t[0] = static_cast<std::byte>(c >> 16);
            t[1] = static_cast<std::byte>(c >> 8);
            t[2] = static_cast<std::byte>(c);
            t[3] = std::byte{255};
        }
    Resources::ImageBuilder builder;
    builder.SetExtent(kSize, kSize)
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
        .SetDebugName("plaid");
    if (auto made = builder.Build(Device(), Allocator()).MoveInto(source_); !made)
        return made;
    std::optional<Resources::Buffer> staging;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const std::byte>(texels),
                                          VK_BUFFER_USAGE_TRANSFER_SRC_BIT, "staging")
                        .MoveInto(staging);
        !made)
        return made;
    const VkBufferImageCopy region = Resources::MakeBufferImageCopy(builder.Desc(), 0u, 0u, 1u);
    const VkImage image = source_->Handle();
    if (auto copied = Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
            Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                       VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(cb, staging->Handle(), image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &region);
            Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                       VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
        !copied)
        return copied;
    return Resources::SamplerBuilder()
        .SetFilter(Resources::Filter::Nearest)
        .SetAddressMode(Resources::AddressMode::ClampToEdge)
        .SetDebugName("texels")
        .Build(Device())
        .MoveInto(sampler_);
}

Result<void> Blur::MakeResults()
{
    // One image of four layers, one a way; its own view sees all four (a 2D array, for show.comp), and a 2D view of
    // each layer is what a blur writes.
    Resources::ImageBuilder builder;
    builder.SetExtent(kSize, kSize)
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .SetArrayLayers(4u)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)
        .SetDebugName("results");
    resultsDesc_ = builder.Desc();
    if (auto made = builder.Build(Device(), Allocator()).MoveInto(results_); !made)
        return made;
    for (uint32_t way = 0; way < 4u; ++way)
    {
        Resources::ImageViewDesc view;
        view.type      = VK_IMAGE_VIEW_TYPE_2D;
        view.range     = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, way, 1u};
        view.debugName = std::string("layer ") + std::to_string(way);
        if (auto made = Resources::ImageView::Create(Device(), results_->Handle(), resultsDesc_, view).MoveInto(layers_[way]);
            !made)
            return made;
    }
    return Resources::BufferBuilder()
        .SetSize(4u * sizeof(uint32_t))
        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT)
        .SetMemory(GpuMemory::MemoryUsage::HostCached)
        .SetDebugName("reads")
        .Build(Device(), Allocator())
        .MoveInto(reads_);
}

Result<void> Blur::MakeBlurs()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(blurLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(5)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    for (uint32_t way = 0; way < 4u; ++way)
    {
        if (auto made = sets_->Allocate(*blurLayout_).MoveInto(blurSets_[way]); !made)
            return made;
        Descriptors::DescriptorWriter()
            .WriteImage(0, source_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
            .WriteImage(1, layers_[way]->Handle(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .WriteBuffer(2, reads_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
            .Update(Device(), blurSets_[way]);
    }
    if (auto made = Pipelines::ComputePipelineBuilder()
                        .SetShader(ShaderPath("Shaders/direct.comp"))
                        .AddDescriptorSetLayout(*blurLayout_)
                        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Pass))
                        .Build(Device())
                        .MoveInto(direct_);
        !made)
        return made;
    // The tile: 80 vec4s of shared memory a group, which a device must have room for (Lesson 57).
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    const uint32_t tileBytes = kTile * 16u;   // tiled.comp's tile: 80 vec4s
    if (!Pipelines::SharedMemoryFits(tileBytes, limits))
        return Failed(ErrorCode::NotSupported, "the tile, " + std::to_string(tileBytes) + " bytes, is more shared memory "
                                               "than a group may have here, " + std::to_string(limits.maxSharedMemorySize));
    LogInfo() << LogCategory() << "the tile: " << kTile << " texels, " << tileBytes << " bytes of shared memory a group"
              << End();
    if (auto made = Pipelines::ComputePipelineBuilder()
                        .SetShader(ShaderPath("Shaders/tiled.comp"))
                        .AddDescriptorSetLayout(*blurLayout_)
                        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Pass))
                        .Build(Device())
                        .MoveInto(tiled_);
        !made)
        return made;
    return Ok();
}

Result<void> Blur::Measure()
{
    if (runs_ == 0u)
        return Failed(ErrorCode::InvalidArgument, "--runs must be at least 1");
    using Clock = std::chrono::steady_clock;
    const VkImage results = results_->Handle();
    const VkBuffer reads = reads_->Handle();
    // Every counter 0, and all four layers to GENERAL, where a storage image is written.
    if (auto ran = Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
            vkCmdFillBuffer(cb, reads, 0u, VK_WHOLE_SIZE, 0u);
            Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                                      VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                      VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
            Resources::TransitionImage(cb, results, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                       VK_IMAGE_LAYOUT_GENERAL);
        });
        !ran)
        return ran;

    for (uint32_t way = 0; way < 4u; ++way)
    {
        const bool rows = way % 2u == 0u;
        const Pipelines::Pipeline& pipeline = way < 2u ? *direct_ : *tiled_;
        const Pipelines::DispatchSize groups = rows ? Pipelines::DispatchSize{kSize / kLine, kSize, 1u}
                                                    : Pipelines::DispatchSize{kSize, kSize / kLine, 1u};
        const auto record = [&](VkCommandBuffer cb, uint32_t count) {
            const Pass pass{rows ? 1 : 0, rows ? 0 : 1, count, way};
            pipeline.Bind(cb);
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &blurSets_[way], 0,
                                    nullptr);
            vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Pass), &pass);
            vkCmdDispatch(cb, groups.x, groups.y, groups.z);
            Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                      VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
        };
        // The first run counts the reads, and is not timed: the counting is extra work, which the timed runs leave out.
        if (auto ran = Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) { record(cb, 1u); }); !ran)
            return ran;
        std::vector<double> times;
        for (uint32_t r = 0; r < runs_; ++r)
        {
            const Clock::time_point start = Clock::now();
            if (auto ran = Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) { record(cb, 0u); });
                !ran)
                return ran;
            times.push_back(std::chrono::duration<double, std::milli>(Clock::now() - start).count());
        }
        std::sort(times.begin(), times.end());
        milliseconds_[way] = times[times.size() / 2u];
    }

    // The counters, read once every way has run.
    if (auto read = reads_->Invalidate(); !read)
        return read;
    const uint32_t* counted = static_cast<const uint32_t*>(reads_->MappedData());
    for (uint32_t way = 0; way < 4u; ++way)
    {
        readsPerTexel_[way] = static_cast<double>(counted[way]) / (static_cast<double>(kSize) * kSize);
        LogInfo() << LogCategory() << kWays[way] << ": " << counted[way] << " reads, "
                  << Text("%.2f reads a texel; median of the runs %.2f ms", readsPerTexel_[way], milliseconds_[way])
                  << End();
    }
    // All four layers, from now on only read.
    return Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
        Resources::TransitionImage(cb, results, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                                   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    });
}

Result<void> Blur::MakePicture()
{
    if (TargetWidth() < kPicture || TargetHeight() < kPicture)
        return Failed(ErrorCode::InvalidArgument, "the target must be at least " + std::to_string(kPicture) + " x " +
                                                      std::to_string(kPicture) + " to hold the picture");
    Report report{};
    const double slowest = *std::max_element(milliseconds_.begin(), milliseconds_.end());
    for (uint32_t way = 0; way < 4u; ++way)
    {
        report.readsBar[way] = static_cast<float>(kBarMax * readsPerTexel_[way] / (2.0 * kRadius + 1.0));
        report.timeBar[way]  = slowest > 0.0 ? static_cast<float>(kBarMax * milliseconds_[way] / slowest) : 0.f;
    }
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Report>(&report, 1u),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "report")
                        .MoveInto(report_);
        !made)
        return made;
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(kPicture, kPicture)
                        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                        .SetDebugName("picture")
                        .Build(Device(), Allocator())
                        .MoveInto(picture_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(showLayout_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*showLayout_).MoveInto(showSet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, results_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
        .WriteImage(1, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteBuffer(2, report_->Handle(), 0, sizeof(Report), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), showSet_);
    showGroups_ = Pipelines::DispatchFor({kPicture, kPicture, 1u}, {kGroup, kGroup, 1u});
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/show.comp"))
        .AddDescriptorSetLayout(*showLayout_)
        .Build(Device())
        .MoveInto(shower_);
}

Result<void> Blur::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    // The picture: written by show.comp in GENERAL, then read by the blit.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    shower_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, shower_->Layout(), 0, 1, &showSet_, 0, nullptr);
    vkCmdDispatch(cb, showGroups_.x, showGroups_.y, showGroups_.z);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

    // The target: cleared to the background, the picture blitted onto its middle, then left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue table = Common::Colour::FromHex(kTable).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &table, 1u, &all);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_BLIT_BIT,
                              VK_ACCESS_2_TRANSFER_WRITE_BIT);
    const int32_t x0 = static_cast<int32_t>((TargetWidth() - kPicture) / 2u);
    const int32_t y0 = static_cast<int32_t>((TargetHeight() - kPicture) / 2u);
    const int32_t n  = static_cast<int32_t>(kPicture);
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = {n, n, 1};
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[0]  = {x0, y0, 0};
    blit.dstOffsets[1]  = {x0 + n, y0 + n, 1};
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit,
                   VK_FILTER_NEAREST);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
