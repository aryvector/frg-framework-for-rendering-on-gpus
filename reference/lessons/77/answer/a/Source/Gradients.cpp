//@@ step 8
#include "Gradients.hpp"

//@@ step 9
#include <Commands/Command.hpp>
//@@ step 8
#include <Common/Colour.hpp>
//@@ step 9
#include <Core/Log.hpp>
#include <Formats/Compressed.hpp>
#include <Formats/FormatTable.hpp>
#include <Formats/Formats.hpp>
//@@ step 8
#include <Framework/Steps.hpp>
//@@ step 10
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 9
#include <Resources/ImageView.hpp>
//@@ step 11
#include <Sync/Sync.hpp>
//@@ step 9

#include <glm/glm.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 9
constexpr uint32_t kSize    = 2048u;   // each source is 2048 x 2048 texels
constexpr uint32_t kCell    = 8u;      // read.comp: one invocation sums a cell of 8 x 8 texels
constexpr uint32_t kCells   = kSize / kCell;   // 256 cells a side, 65536 sums
//@@ step 10
constexpr uint32_t kGroup   = 8u;      // both shaders' local size, 8 x 8
//@@ step 11
constexpr uint32_t kPicture = 512u;    // the picture show.comp draws, blitted onto the middle of the target
constexpr float    kBarMax  = 448.f;   // the longest bar, in pixels
//@@ step 8
constexpr uint32_t kTable   = 0x1E222Au;   // the background, stored as it is (the target is UNORM)
//@@ step 9

// The three formats, in the picture's order: 16 bytes a texel, 4, and half of one.
constexpr std::array<VkFormat, 3> kFormats{VK_FORMAT_R32G32B32A32_SFLOAT, VK_FORMAT_R8G8B8A8_UNORM,
                                           VK_FORMAT_BC1_RGB_UNORM_BLOCK};
constexpr std::array<const char*, 3> kNames{"R32G32B32A32_SFLOAT", "R8G8B8A8_UNORM", "BC1_RGB_UNORM_BLOCK"};

// The gradient: three slow waves, one a channel, between 0.05 and 0.95. Texel (x, y), x and y from 0 to 2047.
glm::vec3 GradientAt(uint32_t x, uint32_t y)
{
    constexpr float kTau = 6.28318531f;
    const float u = static_cast<float>(x) / static_cast<float>(kSize - 1u);
    const float v = static_cast<float>(y) / static_cast<float>(kSize - 1u);
    return {0.5f + 0.45f * std::sin(kTau * (1.5f * u + 0.3f * v)),
            0.5f + 0.45f * std::sin(kTau * (1.0f * v + 0.2f * u) + 1.0f),
            0.5f + 0.45f * std::sin(kTau * (0.8f * u - 0.6f * v) + 2.0f)};
}

// A colour as R5G6B5, the red in the top 5 bits: each channel rounded to its bits as a UNORM is (Lesson 49).
uint16_t Pack565(const glm::vec3& c)
{
    return static_cast<uint16_t>((Formats::FloatToUnorm(c.r, 5u) << 11) | (Formats::FloatToUnorm(c.g, 6u) << 5) |
                                 Formats::FloatToUnorm(c.b, 5u));
}

// One BC1 block of 16 texels (texel 4y + x): the brightest and darkest corners of their box as the two colours, so
// color0 > color1 and the block has four colours; each texel the code of the nearest of the four.
std::array<std::byte, 8> EncodeBc1(const std::array<glm::vec3, 16>& texels)
{
    glm::vec3 low{1.f}, high{0.f};
    for (const glm::vec3& t : texels)
    {
        low  = glm::min(low, t);
        high = glm::max(high, t);
    }
    const uint16_t color0 = Pack565(high);
    const uint16_t color1 = Pack565(low);
    std::array<uint8_t, 16> codes{};
    if (color0 == color1)
        return Formats::PackBc1Block(color0, color1, codes);   // one colour: every code 0
    // The four colours the codes stand for, as Lesson 51's decoder makes them: texels 0 to 3 given codes 0 to 3.
    const std::array<std::byte, 8> probe = Formats::PackBc1Block(color0, color1, {0, 1, 2, 3});
    const auto palette = Formats::DecodeBc1Block(std::span<const std::byte, 8>(probe), false);
    for (size_t i = 0; i < 16; ++i)
    {
        double best = 1e9;
        for (uint8_t code = 0; code < 4; ++code)
        {
            double d = 0.0;
            for (int c = 0; c < 3; ++c)
            {
                const double e = palette[code].rgba[c] - texels[i][c];
                d += e * e;
            }
            if (d < best)
            {
                best     = d;
                codes[i] = code;
            }
        }
    }
    return Formats::PackBc1Block(color0, color1, codes);
}

// The sum read.comp works out for each cell, in its order (rows of the cell, then texels of a row, r + g + b), in
// floats, from the texels as the CPU believes the image holds them.
std::vector<float> CellSums(const std::vector<glm::vec3>& texels)
{
    std::vector<float> sums(kCells * kCells);
    for (uint32_t cy = 0; cy < kCells; ++cy)
        for (uint32_t cx = 0; cx < kCells; ++cx)
        {
            float s = 0.f;
            for (uint32_t dy = 0; dy < kCell; ++dy)
                for (uint32_t dx = 0; dx < kCell; ++dx)
                {
                    const glm::vec3& t = texels[(cy * kCell + dy) * kSize + cx * kCell + dx];
                    s += t.r + t.g + t.b;
                }
            sums[cy * kCells + cx] = s;
        }
    return sums;
}

// Numbers into words, as printf writes them.
std::string Text(const char* format, double a, double b = 0.0, double c = 0.0)
{
    char line[160];
    std::snprintf(line, sizeof(line), format, a, b, c);
    return line;
}
//@@ step 8
} // namespace

Gradients::Gradients() : App("Gradients", "One gradient in three formats, each read whole, timed and checked")
{
//@@ step 12
    AddOption("runs", "Timed runs of each format's read; the median is shown", runs_);
//@@ step 8
}

Result<void> Gradients::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
//@@ step 9
        {"sources", [&] { return MakeSources(); }},
//@@ step 10
        {"sets", [&] { return MakeSets(); }},
        {"reader", [&] { return MakeReader(); }},
//@@ step 12
        {"measure", [&] { return Measure(); }},
//@@ step 11
        {"report", [&] { return MakeReport(); }},
        {"picture", [&] { return MakePicture(); }},
//@@ step 8
    });
}
//@@ step 9

Result<void> Gradients::MakeSources()
{
    // BC1 is of a family of formats a device need not have (Lesson 51, Step 10): asked before any image is made.
    if (!Formats::HasFamily(Device().PhysicalHandle(), Formats::CompressionFamily::Bc))
        return Failed(ErrorCode::NotSupported, "this GPU has no BC formats, so the BC1 image cannot be made");

    // The gradient, once, as floats: what every format is made from.
    std::vector<glm::vec3> exact(kSize * kSize);
    for (uint32_t y = 0; y < kSize; ++y)
        for (uint32_t x = 0; x < kSize; ++x)
            exact[y * kSize + x] = GradientAt(x, y);

    for (size_t k = 0; k < kFormats.size(); ++k)
    {
        const Formats::FormatInfo& info = *Formats::FindFormat(kFormats[k]);
        const VkDeviceSize bytes = Formats::LevelBytes(info, {kSize, kSize, 1u});
        bytesPerTexel_[k] = static_cast<double>(bytes) / (static_cast<double>(kSize) * kSize);

        // The bytes the image holds, and the texels as a shader will read them back.
        std::vector<std::byte>  data(bytes);
        std::vector<glm::vec3>  readBack(kSize * kSize);
        if (kFormats[k] == VK_FORMAT_R32G32B32A32_SFLOAT)
        {
            for (size_t i = 0; i < exact.size(); ++i)
            {
                const float texel[4] = {exact[i].r, exact[i].g, exact[i].b, 1.f};
                std::memcpy(data.data() + 16u * i, texel, 16u);
                readBack[i] = exact[i];
            }
        }
        else if (kFormats[k] == VK_FORMAT_R8G8B8A8_UNORM)
        {
            for (size_t i = 0; i < exact.size(); ++i)
            {
                for (int c = 0; c < 3; ++c)
                {
                    const uint32_t stored = Formats::FloatToUnorm(exact[i][c], 8u);
                    data[4u * i + c]      = static_cast<std::byte>(stored);
                    readBack[i][c]        = Formats::UnormToFloat(stored, 8u);
                }
                data[4u * i + 3] = std::byte{255};
            }
        }
        else
        {
            // BC1: blocks of 4 x 4 texels, row after row of blocks, 8 bytes each.
            const uint32_t blocks = kSize / 4u;
            for (uint32_t by = 0; by < blocks; ++by)
                for (uint32_t bx = 0; bx < blocks; ++bx)
                {
                    std::array<glm::vec3, 16> texels;
                    for (uint32_t i = 0; i < 16u; ++i)
                        texels[i] = exact[(4u * by + i / 4u) * kSize + 4u * bx + i % 4u];
                    const std::array<std::byte, 8> block = EncodeBc1(texels);
                    std::memcpy(data.data() + 8u * (by * blocks + bx), block.data(), 8u);
                    const auto decoded = Formats::DecodeBc1Block(std::span<const std::byte, 8>(block), false);
                    for (uint32_t i = 0; i < 16u; ++i)
                        readBack[(4u * by + i / 4u) * kSize + 4u * bx + i % 4u] =
                            glm::vec3(decoded[i].rgba[0], decoded[i].rgba[1], decoded[i].rgba[2]);
                }
        }
        expected_[k] = CellSums(readBack);   // what Step 12's check compares the shader's sums with

        // The image, and its bytes copied in through a staging buffer.
        Resources::ImageBuilder builder;
        builder.SetExtent(kSize, kSize)
            .SetFormat(kFormats[k])
            .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
            .SetDebugName(kNames[k]);
        if (auto made = builder.Build(Device(), Allocator()).MoveInto(sources_[k]); !made)
            return made;
        std::optional<Resources::Buffer> staging;
        if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const std::byte>(data),
                                              VK_BUFFER_USAGE_TRANSFER_SRC_BIT, "staging")
                            .MoveInto(staging);
            !made)
            return made;
        const VkBufferImageCopy region = Resources::MakeBufferImageCopy(builder.Desc(), 0u, 0u, 1u);
        const VkImage image = sources_[k]->Handle();
        if (auto copied = Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
                Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                vkCmdCopyBufferToImage(cb, staging->Handle(), image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &region);
                Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                           VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            });
            !copied)
            return copied;
        LogInfo() << LogCategory() << kNames[k] << ": " << bytes << " bytes, " << Text("%.1f bytes a texel", bytesPerTexel_[k])
                  << End();
    }
    return Ok();
}
//@@ step 10

Result<void> Gradients::MakeSets()
{
    if (auto made = Resources::SamplerBuilder()
                        .SetFilter(Resources::Filter::Nearest)
                        .SetAddressMode(Resources::AddressMode::ClampToEdge)
                        .SetDebugName("texels")
                        .Build(Device())
                        .MoveInto(sampler_);
        !made)
        return made;
    if (auto made = Resources::BufferBuilder()
                        .SetSize(kCells * kCells * sizeof(float))
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::HostCached)
                        .SetDebugName("sums")
                        .Build(Device(), Allocator())
                        .MoveInto(sums_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(readLayout_);
        !made)
        return made;
    // Room for four sets: the three reads' and, from Step 11, the picture's, the largest (three sources, the picture,
    // the report).
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(4)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 3)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    for (size_t k = 0; k < kFormats.size(); ++k)
    {
        if (auto made = sets_->Allocate(*readLayout_).MoveInto(readSets_[k]); !made)
            return made;
        Descriptors::DescriptorWriter()
            .WriteImage(0, sources_[k]->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                        VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
            .WriteBuffer(1, sums_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
            .Update(Device(), readSets_[k]);
    }
    return Ok();
}

Result<void> Gradients::MakeReader()
{
    readGroups_ = Pipelines::DispatchFor({kCells, kCells, 1u}, {kGroup, kGroup, 1u});
    const auto problems =
        Pipelines::ValidateDispatch(readGroups_, {kGroup, kGroup, 1u}, Pipelines::QueryComputeLimits(Device().PhysicalHandle()));
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/read.comp"))
        .AddDescriptorSetLayout(*readLayout_)
        .Build(Device())
        .MoveInto(reader_);
}
//@@ step 12

Result<void> Gradients::Measure()
{
    if (runs_ == 0u)
        return Failed(ErrorCode::InvalidArgument, "--runs must be at least 1");
    using Clock = std::chrono::steady_clock;
    for (size_t k = 0; k < kFormats.size(); ++k)
    {
        const VkDescriptorSet set = readSets_[k];
        const auto record = [&](VkCommandBuffer cb) {
            reader_->Bind(cb);
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, reader_->Layout(), 0, 1, &set, 0, nullptr);
            vkCmdDispatch(cb, readGroups_.x, readGroups_.y, readGroups_.z);
            Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                      VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
        };
        // One run first, not timed: a format's first run was measured longer than the runs after it. Before it, every
        // sum is made NaN, so a cell no run writes cannot pass the check with what another format left there.
        const VkBuffer sums = sums_->Handle();
        if (auto ran = Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
                vkCmdFillBuffer(cb, sums, 0u, VK_WHOLE_SIZE, 0xFFFFFFFFu);
                Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                                          VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
                record(cb);
            });
            !ran)
            return ran;
        std::vector<double> times;
        for (uint32_t r = 0; r < runs_; ++r)
        {
            const Clock::time_point start = Clock::now();
            if (auto ran = Commands::ImmediateSubmit(Device(), SetupPool(), record); !ran)
                return ran;
            times.push_back(std::chrono::duration<double, std::milli>(Clock::now() - start).count());
        }
        std::sort(times.begin(), times.end());
        milliseconds_[k] = times[times.size() / 2u];

        // The check: every sum the shader wrote against the CPU's. Each of a sum's 192 values may differ by 2 of 255 in
        // BC1, whose decoding a GPU rounds its own way (Lesson 51, Step 5), and by 1e-4 in the others, whose values
        // the CPU knows exactly. A NaN, a sum no run wrote, is wrong.
        if (auto read = sums_->Invalidate(); !read)
            return read;
        const double allowed = 3.0 * kCell * kCell * (Formats::FindFormat(kFormats[k])->compressed ? 2.0 / 255.0 : 1e-4);
        const float* got = static_cast<const float*>(sums_->MappedData());
        uint32_t wrong = 0u;
        double   worst = 0.0;
        for (size_t i = 0; i < expected_[k].size(); ++i)
        {
            const double d = std::fabs(static_cast<double>(got[i]) - expected_[k][i]);
            worst = std::max(worst, d);
            if (!(d <= allowed))
                ++wrong;
        }
        verdicts_[k] = wrong == 0u ? 1u : 2u;
        const double megabytes = bytesPerTexel_[k] * kSize * kSize / (1024.0 * 1024.0);
        LogInfo() << LogCategory() << kNames[k] << ": "
                  << Text("%.1f MiB read a pass, median of the runs %.2f ms, %.2f GB/s", megabytes, milliseconds_[k],
                          bytesPerTexel_[k] * kSize * kSize / (milliseconds_[k] * 1e6))
                  << End();
        if (wrong == 0u)
            LogInfo() << LogCategory() << kNames[k] << ": " << expected_[k].size() << " sums right, "
                      << Text("the largest difference %.4f", worst) << End();
        else
            LogError() << LogCategory() << kNames[k] << ": " << wrong << " of " << expected_[k].size()
                       << " sums wrong" << End();
    }
    return Ok();
}
//@@ step 11

Result<void> Gradients::MakeReport()
{
    Report report{};
    const double slowest = *std::max_element(milliseconds_.begin(), milliseconds_.end());
    for (size_t k = 0; k < kFormats.size(); ++k)
    {
        report.rows[k].bytesBar = static_cast<float>(kBarMax * bytesPerTexel_[k] / 16.0);
        report.rows[k].timeBar  = slowest > 0.0 ? static_cast<float>(kBarMax * milliseconds_[k] / slowest) : 0.f;
        report.rows[k].verdict  = verdicts_[k];
    }
    return Resources::HostBuffer(Device(), Allocator(), std::span<const Report>(&report, 1u),
                                 VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "report")
        .MoveInto(report_);
}

Result<void> Gradients::MakePicture()
{
    if (TargetWidth() < kPicture || TargetHeight() < kPicture)
        return Failed(ErrorCode::InvalidArgument, "the target must be at least " + std::to_string(kPicture) + " x " +
                                                      std::to_string(kPicture) + " to hold the picture");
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
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(showLayout_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*showLayout_).MoveInto(showSet_); !made)
        return made;
    Descriptors::DescriptorWriter writer;
    for (uint32_t k = 0; k < 3u; ++k)
        writer.WriteImage(k, sources_[k]->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                          VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER);
    writer.WriteImage(3, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteBuffer(4, report_->Handle(), 0, sizeof(Report), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), showSet_);
    showGroups_ = Pipelines::DispatchFor({kPicture, kPicture, 1u}, {kGroup, kGroup, 1u});
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/show.comp"))
        .AddDescriptorSetLayout(*showLayout_)
        .Build(Device())
        .MoveInto(shower_);
}
//@@ step 8

Result<void> Gradients::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 11

    // The picture: written by show.comp in GENERAL, then read by the blit.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    shower_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, shower_->Layout(), 0, 1, &showSet_, 0, nullptr);
    vkCmdDispatch(cb, showGroups_.x, showGroups_.y, showGroups_.z);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 8

//@@ step 8 until 11
    // The target: cleared to the background, then left as the framework expects.
//@@ step 11
    // The target: cleared to the background, the picture blitted onto its middle, then left as the framework expects.
//@@ step 8
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue table = Common::Colour::FromHex(kTable).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &table, 1u, &all);
//@@ step 11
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
//@@ step 8
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
