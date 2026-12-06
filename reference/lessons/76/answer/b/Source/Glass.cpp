//@@ step 13
#include "Glass.hpp"

//@@ step 14
#include <Common/CpuRandom.hpp>
#include <Core/Log.hpp>
#include <Formats/Formats.hpp>
//@@ step 13
#include <Framework/Steps.hpp>
//@@ step 16
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 13

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{
//@@ step 14

namespace
{
constexpr uint32_t kSide   = 1024u;                           // level 0 is 1024 x 1024 texels
constexpr uint32_t kLevels = 11u;                             // 1024 down to 1
constexpr VkFormat kFormat = VK_FORMAT_R5G6B5_UNORM_PACK16;   // two bytes a texel: half the bytes of RGBA8 to stream

// ---- The glass (given in the README): level 0, as colours from 0 to 1. ----

constexpr uint32_t kCells = 8u;    // 8 x 8 cells, one seed each
constexpr float    kLead  = 7.f;   // texels of lead between two cells
constexpr std::array<uint32_t, 8> kGlass{0xB22234u, 0x1E46A0u, 0xE6961Eu, 0x148250u,
                                         0x6E328Cu, 0x148C96u, 0xF0C83Cu, 0xC8503Cu};
constexpr uint32_t kLeadColour = 0x1A1714u;

struct Rgb final { float r, g, b; };

Rgb HexToRgb(uint32_t hex)
{
    return {static_cast<float>((hex >> 16u) & 0xFFu) / 255.f, static_cast<float>((hex >> 8u) & 0xFFu) / 255.f,
            static_cast<float>(hex & 0xFFu) / 255.f};
}

// Each texel takes the colour of its nearest seed, or lead where the two nearest seeds are almost as near. One seed in
// each cell of an 8 x 8 grid, placed at random inside it; distances wrap round the edges, so copies meet without a seam.
std::vector<Rgb> PaintGlass(uint32_t seed)
{
    Common::CpuRandom random(seed);
    const float cell = static_cast<float>(kSide) / static_cast<float>(kCells);
    std::array<std::array<float, 2>, kCells * kCells> seeds{};
    std::array<uint32_t, kCells * kCells>             colourOf{};   // each cell's colour, an index into kGlass
    for (uint32_t i = 0u; i < kCells * kCells; ++i)
    {
        seeds[i] = {(static_cast<float>(i % kCells) + random.Range(0.15f, 0.85f)) * cell,
                    (static_cast<float>(i / kCells) + random.Range(0.15f, 0.85f)) * cell};
        colourOf[i] = random.Below(static_cast<uint32_t>(kGlass.size()));
    }
    std::vector<Rgb> texels(static_cast<size_t>(kSide) * kSide);
    for (uint32_t y = 0u; y < kSide; ++y)
        for (uint32_t x = 0u; x < kSide; ++x)
        {
            const float px = static_cast<float>(x) + 0.5f, py = static_cast<float>(y) + 0.5f;
            const int   cx = static_cast<int>(px / cell), cy = static_cast<int>(py / cell);
            float    nearest = 1e9f, second = 1e9f;
            uint32_t owner   = 0u;
            for (int dy = -1; dy <= 1; ++dy)
                for (int dx = -1; dx <= 1; ++dx)
                {
                    const int gx = cx + dx, gy = cy + dy;
                    const int wx = (gx + static_cast<int>(kCells)) % static_cast<int>(kCells);
                    const int wy = (gy + static_cast<int>(kCells)) % static_cast<int>(kCells);
                    const uint32_t i = static_cast<uint32_t>(wy) * kCells + static_cast<uint32_t>(wx);
                    const float sx = seeds[i][0] + static_cast<float>(gx - wx) * cell;   // the seed's copy beside us
                    const float sy = seeds[i][1] + static_cast<float>(gy - wy) * cell;
                    const float d  = std::hypot(px - sx, py - sy);
                    if (d < nearest) { second = nearest; nearest = d; owner = i; }
                    else if (d < second) { second = d; }
                }
            texels[static_cast<size_t>(y) * kSide + x] =
                second - nearest < kLead ? HexToRgb(kLeadColour) : HexToRgb(kGlass[colourOf[owner]]);
        }
    return texels;
}
} // namespace
//@@ step 13

Glass::Glass() : App("Glass", "A stained-glass floor whose texture streams in, its smallest levels first")
{
//@@ step 14
    AddOption("seed", "Which glass", seed_);
//@@ step 17
    AddOption("levels_per_frame", "How many levels arrive each frame", levelsPerFrame_);
//@@ step 13
}

Result<void> Glass::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.GraphicsOperations()
                 .Require(&VkPhysicalDeviceFeatures::sparseBinding)
                 .Require(&VkPhysicalDeviceFeatures::sparseResidencyImage2D);
             return CreateDevice(std::move(features));
         }},
//@@ step 14
        {"levels", [&] { return PaintLevels(); }},
//@@ step 15
        {"texture", [&] { return MakeTexture(); }},
//@@ step 16
        {"set", [&] { return MakeSet(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 13
    });
}
//@@ step 14

// Level 0 painted, each smaller level the mean of four texels of the one before, and every level encoded as R5G6B5.
Result<void> Glass::PaintLevels()
{
    std::vector<std::vector<Rgb>> levels(kLevels);
    levels[0] = PaintGlass(seed_);

    // Each level from the one before: the mean of the four texels it covers (Lesson 29, Step 1).
    for (uint32_t level = 1u; level < kLevels; ++level)
    {
        const uint32_t from = kSide >> (level - 1u), to = kSide >> level;
        levels[level].resize(static_cast<size_t>(to) * to);
        for (uint32_t y = 0u; y < to; ++y)
            for (uint32_t x = 0u; x < to; ++x)
            {
                Rgb sum{0.f, 0.f, 0.f};
                for (uint32_t k = 0u; k < 4u; ++k)
                {
                    const Rgb& t = levels[level - 1u][static_cast<size_t>(2u * y + k / 2u) * from + 2u * x + k % 2u];
                    sum = {sum.r + t.r, sum.g + t.g, sum.b + t.b};
                }
                levels[level][static_cast<size_t>(y) * to + x] = {sum.r / 4.f, sum.g / 4.f, sum.b / 4.f};
            }
    }

    // Every texel as the format stores it (Lesson 49): EncodeTexel gives its bytes, two for R5G6B5.
    encoded_.resize(kLevels);
    size_t total = 0u;
    for (uint32_t level = 0u; level < kLevels; ++level)
    {
        for (const Rgb& t : levels[level])
        {
            std::vector<std::byte> bytes;
            if (auto made = Formats::EncodeTexel(kFormat, Formats::TexelValue{{t.r, t.g, t.b, 1.0}}).MoveInto(bytes); !made)
                return made;
            encoded_[level].insert(encoded_[level].end(), bytes.begin(), bytes.end());
        }
        total += encoded_[level].size();
    }
    LogInfo() << LogCategory() << "the glass: " << kLevels << " levels from " << kSide << " x " << kSide << ", "
              << total / 1024u << " KiB as R5G6B5" << End();
    return Ok();
}
//@@ step 15

Result<void> Glass::MakeTexture()
{
//@@ step 17
    if (levelsPerFrame_ < 1u)
        return Failed(ErrorCode::InvalidArgument, "--levels_per_frame must be at least 1");
//@@ step 15
    textureDesc_.extent    = {kSide, kSide};
    textureDesc_.format    = kFormat;
    textureDesc_.mipLevels = kLevels;
    textureDesc_.usage     = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    textureDesc_.flags     = VK_IMAGE_CREATE_SPARSE_BINDING_BIT | VK_IMAGE_CREATE_SPARSE_RESIDENCY_BIT;
    textureDesc_.debugName = "glass";
    const VkImageCreateInfo info = Resources::MakeImageCreateInfo(textureDesc_);
    if (vkCreateImage(Device().Handle(), &info, nullptr, &texture_) != VK_SUCCESS)
        return Failed(ErrorCode::VulkanCallFailed, "vkCreateImage of the sparse texture failed");
    if (auto asked = GpuMemory::QuerySparseLayout(Device(), texture_, textureDesc_.extent, kLevels).MoveInto(layout_);
        !asked)
        return asked;
    firstResident_ = kLevels;   // nothing has memory yet
    LogInfo() << LogCategory() << "the texture: " << kSide << " x " << kSide << ", " << kLevels << " levels, tiles of "
              << layout_.tile.width << " x " << layout_.tile.height << ", " << GpuMemory::TileCount(layout_)
              << " tiles, mip tail from level " << layout_.mipTailFirstLevel << End();
    Resources::ImageViewDesc view;
    view.range     = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, kLevels, 0u, 1u};
    view.debugName = "glass";
    return Resources::ImageView::Create(Device(), texture_, textureDesc_, view).MoveInto(textureView_);
}
//@@ step 16

Result<void> Glass::MakeSet()
{
    if (auto made = Resources::SamplerBuilder()
                        .SetFilter(Resources::Filter::Linear)
                        .SetMipmapMode(Resources::MipmapMode::Linear)
                        .SetAddressMode(Resources::AddressMode::Repeat)
                        .SetDebugName("glass sampler")
                        .Build(Device())
                        .MoveInto(sampler_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, textureView_->Handle(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Glass::MakePipeline()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/floor.vert"))
        .AddShader(ShaderPath("Shaders/floor.frag"))
        .AddColorAttachment(TargetFormat())
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Residency))
        .Build(Device())
        .MoveInto(pipeline_);
}

//@@ step 17
// One level arrives: memory of its own, bound to every tile of the level, then its texels through a staging buffer.
Result<void> Glass::StreamLevel(uint32_t level, VkCommandBuffer cb)
{
    const VkExtent2D tiles = GpuMemory::TilesInLevel(layout_, level);
    const uint32_t   count = tiles.width * tiles.height;
    VkMemoryAllocateInfo info{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    info.allocationSize  = layout_.pageBytes * count;
    info.memoryTypeIndex = static_cast<uint32_t>(std::countr_zero(layout_.memoryTypeBits));
    VkDeviceMemory memory = VK_NULL_HANDLE;
    if (vkAllocateMemory(Device().Handle(), &info, nullptr, &memory) != VK_SUCCESS)
        return Failed(ErrorCode::VulkanCallFailed, "vkAllocateMemory for level " + std::to_string(level) + " failed");
    levelMemory_.push_back(memory);

    std::vector<GpuMemory::TileBinding>  plan;
    std::vector<VkSparseImageMemoryBind> binds;
    for (uint32_t y = 0u; y < tiles.height; ++y)
        for (uint32_t x = 0u; x < tiles.width; ++x)
        {
            const VkDeviceSize page = static_cast<VkDeviceSize>(y * tiles.width + x) * layout_.pageBytes;
            plan.push_back({{x, y, level}, page});
            binds.push_back(GpuMemory::MakeTileBind(layout_, {x, y, level}, memory, page));
        }
    const std::vector<std::string> problems = GpuMemory::ValidateTileBindings(layout_, plan, info.allocationSize, false);
    if (!problems.empty())
        return Failed(ErrorCode::InvalidArgument, problems.front());
    if (auto bound = GpuMemory::BindSparse(Device(), texture_, binds, {}); !bound)
        return bound;
    firstResident_ = level;
    LogInfo() << LogCategory() << "level " << level << ": " << tiles.width << " x " << tiles.height << " tiles, "
              << info.allocationSize / 1024u << " KiB; levels " << firstResident_ << " to " << kLevels - 1u
              << " resident" << End();
//@@ step 17 until 18
    return Ok();
//@@ step 18
    return Upload(level, level + 1u, cb);
//@@ step 17
}

// The mip tail arrives whole: one memory object, one bind through the image's opaque range, every level in it. Lesson
// 73, Step 3: a level in the tail cannot be bound tile by tile. Not run on the course's GPU, which has no tail.
Result<void> Glass::StreamTail(VkCommandBuffer cb)
{
    VkMemoryAllocateInfo info{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
    info.allocationSize  = layout_.mipTailBytes;
    info.memoryTypeIndex = static_cast<uint32_t>(std::countr_zero(layout_.memoryTypeBits));
    VkDeviceMemory memory = VK_NULL_HANDLE;
    if (vkAllocateMemory(Device().Handle(), &info, nullptr, &memory) != VK_SUCCESS)
        return Failed(ErrorCode::VulkanCallFailed, "vkAllocateMemory for the mip tail failed");
    levelMemory_.push_back(memory);
    const VkSparseMemoryBind tail = GpuMemory::MakeMipTailBind(layout_, memory, 0u);
    if (auto bound = GpuMemory::BindSparse(Device(), texture_, {}, std::span(&tail, 1u)); !bound)
        return bound;
    firstResident_ = layout_.mipTailFirstLevel;
    LogInfo() << LogCategory() << "the mip tail: levels " << firstResident_ << " to " << kLevels - 1u << ", "
              << info.allocationSize / 1024u << " KiB" << End();
//@@ step 17 until 18
    return Ok();
//@@ step 18
    return Upload(layout_.mipTailFirstLevel, kLevels, cb);
//@@ step 17
}
//@@ step 18

// The texels of levels first to last - 1: one staging buffer, kept until the frame has run, and one copy a level.
Result<void> Glass::Upload(uint32_t first, uint32_t last, VkCommandBuffer cb)
{
    std::vector<std::byte>         bytes;
    std::vector<VkBufferImageCopy> copies;
    for (uint32_t level = first; level < last; ++level)
    {
        copies.push_back(Resources::MakeBufferImageCopy(textureDesc_, level, 0u, 1u, bytes.size()));
        bytes.insert(bytes.end(), encoded_[level].begin(), encoded_[level].end());
    }
    std::optional<Resources::Buffer> staging;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const std::byte>(bytes),
                                          VK_BUFFER_USAGE_TRANSFER_SRC_BIT, "staging")
                        .MoveInto(staging);
        !made)
        return made;
    Resources::TransitionImage(cb, texture_, VK_IMAGE_ASPECT_COLOR_BIT, textureLayout_, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    vkCmdCopyBufferToImage(cb, staging->Handle(), texture_, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                           static_cast<uint32_t>(copies.size()), copies.data());
    Resources::TransitionImage(cb, texture_, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    textureLayout_ = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    staging_.push_back(std::move(*staging));
    return Ok();
}

//@@ step 13
Result<void> Glass::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 13 until 16

    // The target, cleared to the colour of the horizon, then left as the framework expects.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue horizon{{0.86f, 0.80f, 0.70f, 1.f}};
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &horizon, 1u, &all);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 18

    // Last frame's uploads have run (the framework waited for its fence): their staging buffers can go.
    staging_.clear();
//@@ step 17
    // The levels due by this frame, the coarsest missing one first: levelsPerFrame_ more each frame, from the last.
    const uint64_t due = std::min<uint64_t>(kLevels, (frame.Index() + 1u) * levelsPerFrame_);
    while (firstResident_ > kLevels - due)
    {
        const uint32_t next = firstResident_ - 1u;
        auto streamed = GpuMemory::IsInMipTail(layout_, next) ? StreamTail(cb) : StreamLevel(next, cb);
        if (!streamed)
            return streamed;
    }
//@@ step 16
    // The shader reads the texture in SHADER_READ_ONLY_OPTIMAL: until an upload has moved it there, move it now.
    if (textureLayout_ == VK_IMAGE_LAYOUT_UNDEFINED)
    {
        Resources::TransitionImage(cb, texture_, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        textureLayout_ = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    }

    // The floor over the whole target: one triangle, the fragment shader.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_DONT_CARE;   // the triangle covers every pixel
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
    pipeline_->Bind(cb);
    frame.SetViewportAndScissor(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    const Residency residency{static_cast<float>(firstResident_), static_cast<float>(kLevels)};
    vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Residency), &residency);
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 13

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}
//@@ step 15

// The texture and its levels' memory are the app's own Vulkan objects: the framework calls this with the device idle.
Result<void> Glass::Cleanup()
{
    textureView_.reset();
    if (texture_ != VK_NULL_HANDLE)
        vkDestroyImage(Device().Handle(), texture_, nullptr);
    texture_ = VK_NULL_HANDLE;
//@@ step 17
    for (const VkDeviceMemory memory : levelMemory_)
        vkFreeMemory(Device().Handle(), memory, nullptr);
    levelMemory_.clear();
//@@ step 15
    return Ok();
}
//@@ step 13

} // namespace Apps
//@@ end
