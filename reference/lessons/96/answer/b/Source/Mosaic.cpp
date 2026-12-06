//@@ step 13
#include "Mosaic.hpp"

//@@ step 16
#include <Commands/Command.hpp>
//@@ step 14
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
#include <Core/Log.hpp>
//@@ step 16
#include <Formats/Compressed.hpp>
#include <Formats/FormatTable.hpp>
//@@ step 13
#include <Framework/Steps.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 16
#include <Resources/ImageView.hpp>
//@@ step 13

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr VkFormat kIdFormat    = VK_FORMAT_R32_UINT;
//@@ step 16
constexpr VkFormat kAtlasFormat = VK_FORMAT_BC1_RGB_UNORM_BLOCK;
//@@ step 14
static_assert(sizeof(Mosaic::Corner) == 16u, "a corner is 16 bytes, as the shaders read it");

// ---- The floor (given in the README). ----

constexpr uint32_t kGrid       = 40u;    // tesserae along each side of the floor
constexpr float    kTessera    = 0.86f;  // a tessera's side; its cell's is 1, the rest is grout

/// The stone of the tessera in cell (i, j) of the floor: a border of basalt and marble, then rings about the middle,
/// warm stones on six of twelve rays and cool ones on the other six.
uint32_t StoneOf(uint32_t i, uint32_t j)
{
    constexpr std::array<uint32_t, 7> kWarm{7u, 3u, 2u, 13u, 6u, 10u, 4u};
    constexpr std::array<uint32_t, 7> kCool{12u, 14u, 9u, 5u, 11u, 8u, 15u};
    if (i == 0u || j == 0u || i == kGrid - 1u || j == kGrid - 1u) return 0u;
    if (i == 1u || j == 1u || i == kGrid - 2u || j == kGrid - 2u) return 1u;
    const float x = static_cast<float>(i) - 19.5f, y = static_cast<float>(j) - 19.5f;
    const uint32_t ring = static_cast<uint32_t>(std::sqrt(x * x + y * y) / 2.f) % 7u;
    const uint32_t ray  = static_cast<uint32_t>((std::atan2(y, x) + Common::kPi) / (2.f * Common::kPi) * 12.f) % 2u;
    return ray == 0u ? kWarm[ring] : kCool[ring];
}

// ---- End of the given part. ----
//@@ step 16

// ---- The stones (given in the README). ----

constexpr uint32_t kStones     = 16u;    // four by four in the atlas
constexpr uint32_t kStoneSize  = 64u;    // texels across one stone, level 0
constexpr uint32_t kAtlasSize  = 256u;   // four stones across

struct StoneColours final { glm::vec3 a, b; };
constexpr std::array<StoneColours, kStones> kStoneColours{{
    {{0.08f, 0.08f, 0.09f}, {0.24f, 0.24f, 0.26f}},   //  0 basalt
    {{0.94f, 0.93f, 0.90f}, {0.68f, 0.68f, 0.71f}},   //  1 marble
    {{0.74f, 0.34f, 0.18f}, {0.50f, 0.21f, 0.11f}},   //  2 terracotta
    {{0.88f, 0.67f, 0.25f}, {0.62f, 0.43f, 0.14f}},   //  3 ochre
    {{0.12f, 0.24f, 0.66f}, {0.32f, 0.48f, 0.88f}},   //  4 lapis
    {{0.13f, 0.52f, 0.33f}, {0.36f, 0.76f, 0.52f}},   //  5 jade
    {{0.92f, 0.57f, 0.62f}, {0.69f, 0.34f, 0.41f}},   //  6 rose
    {{0.97f, 0.82f, 0.30f}, {0.74f, 0.54f, 0.09f}},   //  7 gold
    {{0.42f, 0.45f, 0.50f}, {0.24f, 0.26f, 0.30f}},   //  8 slate
    {{0.20f, 0.72f, 0.76f}, {0.09f, 0.44f, 0.53f}},   //  9 turquoise
    {{0.47f, 0.21f, 0.52f}, {0.29f, 0.10f, 0.34f}},   // 10 plum
    {{0.52f, 0.57f, 0.20f}, {0.34f, 0.39f, 0.11f}},   // 11 olive
    {{0.96f, 0.89f, 0.71f}, {0.79f, 0.70f, 0.53f}},   // 12 cream
    {{0.78f, 0.10f, 0.15f}, {0.49f, 0.05f, 0.09f}},   // 13 crimson
    {{0.57f, 0.77f, 0.96f}, {0.34f, 0.54f, 0.80f}},   // 14 sky
    {{0.72f, 0.46f, 0.30f}, {0.44f, 0.24f, 0.14f}},   // 15 copper
}};

/// A number from 0 to 1 for a lattice point of one stone: the same for the same point, every time.
float Lattice(uint32_t stone, int32_t x, int32_t y)
{
    uint32_t h = static_cast<uint32_t>(x & 63) * 0x8DA6B343u ^ static_cast<uint32_t>(y & 63) * 0xD8163841u ^
                 (stone + 1u) * 0xCB1AB31Fu;
    h ^= h >> 13u;
    h *= 0x5BD1E995u;
    h ^= h >> 15u;
    return static_cast<float>(h & 0xFFFFu) / 65535.f;
}

/// How far texel (x, y) of a stone is from its first colour towards its second, 0 to 1: veins of 8 texels, grain of 1.
float Grain(uint32_t stone, uint32_t x, uint32_t y)
{
    const int32_t cx = static_cast<int32_t>(x / 8u), cy = static_cast<int32_t>(y / 8u);
    const float   tx = static_cast<float>(x % 8u) / 8.f, ty = static_cast<float>(y % 8u) / 8.f;
    const float   a = Lattice(stone, cx, cy), b = Lattice(stone, cx + 1, cy);
    const float   c = Lattice(stone, cx, cy + 1), d = Lattice(stone, cx + 1, cy + 1);
    const float   veins = (a + (b - a) * tx) + ((c + (d - c) * tx) - (a + (b - a) * tx)) * ty;
    const float   grain = Lattice(stone + 16u, static_cast<int32_t>(x), static_cast<int32_t>(y));
    return std::clamp(1.6f * veins - 0.3f + 0.35f * (grain - 0.5f), 0.f, 1.f);
}

/// The atlas's level 0: stone s at texels (64 (s mod 4), 64 (s / 4)), as R8G8B8A8 texels, row by row.
std::vector<uint32_t> PaintAtlas()
{
    std::vector<uint32_t> texels(kAtlasSize * kAtlasSize);
    for (uint32_t y = 0u; y < kAtlasSize; ++y)
        for (uint32_t x = 0u; x < kAtlasSize; ++x)
        {
            const uint32_t stone = (y / kStoneSize) * 4u + x / kStoneSize;
            const float    t     = Grain(stone, x % kStoneSize, y % kStoneSize);
            const glm::vec3 c    = kStoneColours[stone].a + (kStoneColours[stone].b - kStoneColours[stone].a) * t;
            const auto byte = [](float value) { return static_cast<uint32_t>(value * 255.f + 0.5f); };
            texels[y * kAtlasSize + x] = byte(c.r) | (byte(c.g) << 8u) | (byte(c.b) << 16u) | 0xff000000u;
        }
    return texels;
}

/// The next mip level of a square level @p size texels across: each texel the average of the four above it.
std::vector<uint32_t> NextLevel(const std::vector<uint32_t>& level, uint32_t size)
{
    const uint32_t half = size / 2u;
    std::vector<uint32_t> next(half * half);
    for (uint32_t y = 0u; y < half; ++y)
        for (uint32_t x = 0u; x < half; ++x)
        {
            uint32_t out = 0u;
            for (uint32_t channel = 0u; channel < 32u; channel += 8u)
            {
                uint32_t sum = 0u;
                for (uint32_t k = 0u; k < 4u; ++k)
                    sum += (level[(2u * y + k / 2u) * size + 2u * x + k % 2u] >> channel) & 255u;
                out |= ((sum + 2u) / 4u) << channel;
            }
            next[y * half + x] = out;
        }
    return next;
}

// ---- End of the given part. ----

/// A colour of 8 bits a channel as R5G6B5, red in the top 5 bits; and back, each channel's top bits repeated below.
uint16_t To565(glm::uvec3 c)
{
    return static_cast<uint16_t>(((c.r >> 3u) << 11u) | ((c.g >> 2u) << 5u) | (c.b >> 3u));
}
glm::ivec3 From565(uint16_t c)
{
    const int r = (c >> 11u) & 31, g = (c >> 5u) & 63, b = c & 31;
    return {(r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)};
}

/// One level of the atlas, @p size texels across, as BC1 blocks, row by row: each block's two colours are its texels'
/// largest and smallest in each channel, the larger first (four colours, no black), and each texel the code of the
/// nearest of the four.
std::vector<std::byte> EncodeBc1(const std::vector<uint32_t>& level, uint32_t size)
{
    std::vector<std::byte> blocks;
    for (uint32_t by = 0u; by < size; by += 4u)
        for (uint32_t bx = 0u; bx < size; bx += 4u)
        {
            std::array<glm::ivec3, 16> texel;
            glm::uvec3 high{0u}, low{255u};
            for (uint32_t k = 0u; k < 16u; ++k)
            {
                const uint32_t t = level[(by + k / 4u) * size + bx + k % 4u];
                const glm::uvec3 c{t & 255u, (t >> 8u) & 255u, (t >> 16u) & 255u};
                texel[k] = glm::ivec3(c);
                high = glm::max(high, c);
                low  = glm::min(low, c);
            }
            const uint16_t   color0 = To565(high), color1 = To565(low);
            const glm::ivec3 c0 = From565(color0), c1 = From565(color1);
            const std::array<glm::ivec3, 4> palette{c0, c1, (2 * c0 + c1) / 3, (c0 + 2 * c1) / 3};
            std::array<uint8_t, 16> codes{};
            for (uint32_t k = 0u; k < 16u; ++k)
            {
                int best = 1 << 30;
                for (uint8_t code = 0u; code < 4u; ++code)
                {
                    const glm::ivec3 d = texel[k] - palette[code];
                    const int distance = d.x * d.x + d.y * d.y + d.z * d.z;
                    if (distance < best) { best = distance; codes[k] = code; }
                }
            }
            const std::array<std::byte, 8> block = Formats::PackBc1Block(color0, color1, codes);
            blocks.insert(blocks.end(), block.begin(), block.end());
        }
    return blocks;
}

//@@ step 13
VkRenderingAttachmentInfo Attachment(VkImageView view, VkImageLayout layout, VkAttachmentLoadOp load,
                                     VkAttachmentStoreOp store)
{
    VkRenderingAttachmentInfo attachment{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    attachment.imageView   = view;
    attachment.imageLayout = layout;
    attachment.loadOp      = load;
    attachment.storeOp     = store;
    return attachment;
}
} // namespace

Mosaic::Mosaic() : App("Mosaic", "A mosaic floor from a visibility buffer, textured from one BC1 atlas of sixteen stones")
{
}

Result<void> Mosaic::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] { return MakeDevice(); }},
//@@ step 16
        {"atlas", [&] { return MakeAtlas(); }},
//@@ step 14
        {"scene", [&] { return MakeScene(); }},
//@@ step 13
        {"ids", [&] { return MakeIds(); }},
//@@ step 14
        {"first pass", [&] { return MakeFirstPass(); }},
//@@ step 13
        {"resolve", [&] { return MakeResolve(); }},
    });
}

Result<void> Mosaic::MakeDevice()
{
    Devices::DeviceFeatureSet features;
    features.GraphicsOperations();
//@@ step 14
    // gl_PrimitiveID in a fragment shader declares SPIR-V's Geometry capability.
    features.Require(&VkPhysicalDeviceFeatures::geometryShader);
//@@ step 16
    // The atlas is a BC format.
    features.Require(&VkPhysicalDeviceFeatures::textureCompressionBC);
//@@ step 13
    return CreateDevice(std::move(features));
}
//@@ step 16

Result<void> Mosaic::MakeAtlas()
{
    // Down to the level where a stone is one block, 16 by 16: below it a block would hold four stones.
    constexpr uint32_t kLevels = 5u;
    Resources::ImageBuilder builder;
    builder.SetExtent(kAtlasSize, kAtlasSize)
        .SetFormat(kAtlasFormat)
        .SetMipLevels(kLevels)
        .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
        .SetDebugName("atlas");

    // Every level encoded on the CPU, one after another in one buffer: a BC image cannot be a blit's destination.
    const Formats::FormatInfo& bc1 = *Formats::FindFormat(kAtlasFormat);
    std::vector<std::byte>         bytes;
    std::vector<VkBufferImageCopy> regions;
    std::vector<uint32_t>          level = PaintAtlas();
    for (uint32_t k = 0u, size = kAtlasSize; k < kLevels; ++k, size /= 2u)
    {
        const std::vector<std::byte> blocks = EncodeBc1(level, size);
        if (blocks.size() != Formats::LevelBytes(bc1, {size, size, 1u}))
            return Failed(ErrorCode::InvalidArgument, "level " + std::to_string(k) + " is not a whole level of blocks");
        regions.push_back(Resources::MakeBufferImageCopy(builder.Desc(), k, 0u, 1u, bytes.size()));
        bytes.insert(bytes.end(), blocks.begin(), blocks.end());
        level = NextLevel(level, size);
    }
    auto made = builder.Build(Device(), Allocator());
    if (!made)
        return made.GetError();
    auto staging = Resources::HostBuffer(Device(), Allocator(), std::span<const std::byte>(bytes),
                                         VK_BUFFER_USAGE_TRANSFER_SRC_BIT, "staging");
    if (!staging)
        return staging.GetError();
    const VkImage image = made->Handle();
    if (auto copied = Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
            Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                       VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(cb, staging->Handle(), image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                   static_cast<uint32_t>(regions.size()), regions.data());
            Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                       VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
        !copied)
        return copied.GetError();
    atlas_.emplace(std::move(made).Value());
    LogInfo() << LogCategory() << kStones << " stones in a BC1 atlas of " << kAtlasSize << " x " << kAtlasSize << ", "
              << kLevels << " levels, " << bytes.size() << " bytes" << End();
    // Linear between texels and between levels; the coordinate never leaves its stone, so nothing repeats.
    return Resources::SamplerBuilder()
        .SetFilter(Resources::Filter::Linear)
        .SetMipmapMode(Resources::MipmapMode::Linear)
        .SetAddressMode(Resources::AddressMode::ClampToEdge)
        .SetDebugName("atlas")
        .Build(Device())
        .MoveInto(atlasSampler_);
}

//@@ step 14
Result<void> Mosaic::MakeScene()
{
    // The floor: kGrid x kGrid cells of side 1, centred on the origin, each a tessera turned a little, at random.
    std::vector<Corner>   corners;
    std::vector<uint32_t> indices;
    Common::CpuRandom     random{96u};
    for (uint32_t j = 0u; j < kGrid; ++j)
        for (uint32_t i = 0u; i < kGrid; ++i)
        {
            const glm::vec2 middle{static_cast<float>(i) - 19.5f, static_cast<float>(j) - 19.5f};
            const float     turn = glm::radians(random.Range(-8.f, 8.f));
            const glm::vec2 across{std::cos(turn), std::sin(turn)}, down{-std::sin(turn), std::cos(turn)};
            const uint32_t  first = static_cast<uint32_t>(corners.size()), stone = StoneOf(i, j);
            for (uint32_t k = 0u; k < 4u; ++k)   // corner k: u = bit 0, v = bit 1
            {
                const glm::vec2 at = middle + kTessera * ((static_cast<float>(k & 1u) - 0.5f) * across +
                                                          (static_cast<float>(k >> 1u) - 0.5f) * down);
                corners.push_back({{at.x, 0.f, at.y}, stone});
            }
            for (const uint32_t k : {0u, 1u, 2u, 2u, 1u, 3u})
                indices.push_back(first + k);
        }
    indexCount_ = static_cast<uint32_t>(indices.size());
    LogInfo() << LogCategory() << corners.size() / 4u << " tesserae, " << indexCount_ / 3u << " triangles" << End();

    const float aspect = static_cast<float>(TargetWidth()) / static_cast<float>(TargetHeight());
    viewProjection_ = Common::Perspective(glm::radians(50.f), aspect, 0.5f, 100.f) *
                      Common::LookAt({0.f, 10.f, 22.f}, {0.f, 0.f, 2.f});

    // Both passes read them: the first as vertices and indices, the second as storage buffers.
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Corner>(corners),
                                          VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "corners")
                        .MoveInto(corners_);
        !made)
        return made;
    return Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(indices),
                                 VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "indices")
        .MoveInto(indices_);
}

//@@ step 13
Result<void> Mosaic::MakeIds()
{
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(kIdFormat)
                        .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)
                        .SetDebugName("ids")
                        .Build(Device(), Allocator())
                        .MoveInto(ids_);
        !made)
        return made;
    if (auto made = Resources::SamplerBuilder()
                        .SetFilter(Resources::Filter::Nearest)
                        .SetMipmapMode(Resources::MipmapMode::Nearest)
                        .SetDebugName("ids")
                        .Build(Device())
                        .MoveInto(idSampler_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
//@@ step 16
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
//@@ step 13
                        .Build(Device())
                        .MoveInto(imageLayout_);
        !made)
        return made;
//@@ step 15
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .Build(Device())
                        .MoveInto(sceneLayout_);
        !made)
        return made;
//@@ step 13
    if (auto made = sets_->Allocate(*imageLayout_).MoveInto(imageSet_); !made)
        return made;
//@@ step 15
    if (auto made = sets_->Allocate(*sceneLayout_).MoveInto(sceneSet_); !made)
        return made;
//@@ step 13
    Descriptors::DescriptorWriter()
        .WriteImage(0, ids_->View(), idSampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
//@@ step 16
        .WriteImage(1, atlas_->View(), atlasSampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
//@@ step 13
        .Update(Device(), imageSet_);
//@@ step 15
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, corners_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(1, indices_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), sceneSet_);
//@@ step 13
    return Ok();
}

//@@ step 14
Result<void> Mosaic::MakeFirstPass()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/tessera.vert"))
        .AddShader(ShaderPath("Shaders/ids.frag"))
        .AddVertexBinding(0, sizeof(Corner))
        .AddVertexAttribute(0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Corner, position))
        .SetCullMode(Pipelines::CullMode::None)
        .AddColorAttachment(kIdFormat)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4))
        .SetDebugName("first pass")
        .Build(Device())
        .MoveInto(first_);
}

//@@ step 13
Result<void> Mosaic::MakeResolve()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/fullscreen.vert"))
        .AddShader(ShaderPath("Shaders/resolve.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .AddDescriptorSetLayout(*imageLayout_)
//@@ step 15
        .AddDescriptorSetLayout(*sceneLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(glm::mat4))
//@@ step 13
        .SetDebugName("resolve")
        .Build(Device())
        .MoveInto(resolve_);
}

// The first pass: the ids cleared to 0, which no triangle writes, every tessera drawn into them, and the hand-over.
void Mosaic::RecordFirstPass(VkCommandBuffer cb) const
{
    Resources::TransitionImage(cb, ids_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    const VkRenderingAttachmentInfo ids = Attachment(ids_->View(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                                                     VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE);
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = TargetScissor();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &ids;
    vkCmdBeginRendering(cb, &rendering);
//@@ step 14
    first_->Bind(cb);
    const VkViewport viewport = TargetViewport();
    const VkRect2D   scissor  = TargetScissor();
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &scissor);
    vkCmdPushConstants(cb, first_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4), &viewProjection_);
    corners_->BindAsVertexBuffer(cb);
    indices_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(cb, indexCount_, 1u, 0u, 0, 0u);
//@@ step 13
    vkCmdEndRendering(cb);
    // The hand-over: written as an attachment, read by the second pass.
    Resources::TransitionImage(cb, ids_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}

Result<void> Mosaic::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    RecordFirstPass(cb);

    // The second pass: one triangle over the whole target, every pixel rebuilt from its id and textured.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    const VkRenderingAttachmentInfo colour = Attachment(frame.Target().View(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                                                        VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_STORE);
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
    resolve_->Bind(cb);
    frame.SetViewportAndScissor(cb);
//@@ step 13 until 15
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, resolve_->Layout(), 0u, 1u, &imageSet_, 0u, nullptr);
//@@ step 15
    const std::array<VkDescriptorSet, 2> sets{imageSet_, sceneSet_};
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, resolve_->Layout(), 0u, 2u, sets.data(), 0u, nullptr);
    vkCmdPushConstants(cb, resolve_->Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(glm::mat4), &viewProjection_);
//@@ step 13
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
