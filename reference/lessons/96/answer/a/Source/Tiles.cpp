//@@ step 8
#include "Tiles.hpp"

//@@ step 11
#include <Commands/Command.hpp>
//@@ step 10
#include <Common/Maths.hpp>
#include <Core/Log.hpp>
//@@ step 11
#include <Descriptors/BindlessTable.hpp>
//@@ step 8
#include <Framework/Steps.hpp>
//@@ step 9
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 11
#include <Resources/ImageView.hpp>
//@@ step 8 until 9
#include <Resources/Image.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 8 until 9
constexpr VkClearColorValue kHorizon{{0.80f, 0.88f, 0.97f, 1.f}};   // the sky's colour at the bottom of the picture
//@@ step 9
constexpr VkFormat kUvFormat    = VK_FORMAT_R32G32_SFLOAT;
constexpr VkFormat kRateFormat  = VK_FORMAT_R16G16B16A16_SFLOAT;
constexpr VkFormat kPlaceFormat = VK_FORMAT_R32_UINT;
//@@ step 10
static_assert(sizeof(Tiles::TileVertex) == 24u, "scene.vert reads 24 bytes a corner");
//@@ step 11

// ---- The materials (given in the README). ----

constexpr uint32_t kMaterials   = 6u;    // the tiles' six
constexpr uint32_t kMissing     = 6u;    // the texture of a mistake: what a tile with no material shows
constexpr uint32_t kTextureSize = 64u;   // texels across, level 0; 7 levels, 64 down to 1

/// The colour of material @p material at texel (x, y) of level 0. Every pattern repeats from one edge to the other.
glm::vec3 MaterialColour(uint32_t material, uint32_t x, uint32_t y)
{
    switch (material)
    {
    case 0u:   // slate: a checker of 4-texel squares, two blues
        return ((x / 4u + y / 4u) % 2u) ? glm::vec3{0.10f, 0.20f, 0.45f} : glm::vec3{0.55f, 0.70f, 0.90f};
    case 1u:   // candy: diagonal stripes, red and white, 8 texels a pair
        return ((x + y) % 8u < 4u) ? glm::vec3{0.85f, 0.10f, 0.15f} : glm::vec3{0.97f, 0.95f, 0.92f};
    case 2u:   // brick: courses of 16 by 8, every other course half a brick along, in mortar 1 texel wide
    {
        const uint32_t row = y / 8u, along = (x + (row % 2u) * 8u) % 16u;
        if (y % 8u == 0u || along == 0u) return {0.85f, 0.82f, 0.74f};
        return {0.70f, 0.30f, 0.16f};
    }
    case 3u:   // lime: a grid of green lines 3 texels wide, every 16, on yellow
        return (y % 16u < 3u || x % 16u < 3u) ? glm::vec3{0.15f, 0.45f, 0.10f} : glm::vec3{0.90f, 0.92f, 0.35f};
    case 4u:   // plum: one-texel lines, purple on pink, every 4 texels down
        return (y % 4u == 0u) ? glm::vec3{0.35f, 0.08f, 0.45f} : glm::vec3{0.95f, 0.65f, 0.80f};
    case 5u:   // teal: a fine checker of single texels, teal and cream
        return ((x + y) % 2u) ? glm::vec3{0.05f, 0.45f, 0.45f} : glm::vec3{0.95f, 0.92f, 0.80f};
    default:   // the missing material: squares of magenta and black
        return ((x / 16u + y / 16u) % 2u) ? glm::vec3{0.f, 0.f, 0.f} : glm::vec3{1.f, 0.f, 1.f};
    }
}

/// Level 0 of material @p material: kTextureSize x kTextureSize texels of R8G8B8A8_UNORM, row by row.
std::vector<uint32_t> PaintMaterial(uint32_t material)
{
    std::vector<uint32_t> texels(kTextureSize * kTextureSize);
    for (uint32_t y = 0u; y < kTextureSize; ++y)
        for (uint32_t x = 0u; x < kTextureSize; ++x)
        {
            const glm::vec3 c = MaterialColour(material, x, y);
            const auto byte = [](float value) { return static_cast<uint32_t>(value * 255.f + 0.5f); };
            texels[y * kTextureSize + x] = byte(c.r) | (byte(c.g) << 8u) | (byte(c.b) << 16u) | 0xff000000u;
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
//@@ step 9

VkRenderingAttachmentInfo Attachment(VkImageView view, VkImageLayout layout, VkAttachmentLoadOp load,
                                     VkAttachmentStoreOp store, VkClearValue clear = {})
{
    VkRenderingAttachmentInfo attachment{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    attachment.imageView   = view;
    attachment.imageLayout = layout;
    attachment.loadOp      = load;
    attachment.storeOp     = store;
    attachment.clearValue  = clear;
    return attachment;
}
//@@ step 8
} // namespace

Tiles::Tiles() : App("Tiles", "A corridor of tiles, textured late: coordinates and rates stored, textures sampled after")
{
//@@ step 12
    AddOption("taps", "the most samples the resolve takes along a pixel's long side (1: no anisotropic filtering)", taps_);
//@@ step 8
}

Result<void> Tiles::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] { return MakeDevice(); }},
//@@ step 11
        {"materials", [&] { return MakeMaterials(); }},
//@@ step 10
        {"scene", [&] { return MakeScene(); }},
//@@ step 9
        {"g-buffer", [&] { return MakeGBuffer(); }},
//@@ step 10
        {"first pass", [&] { return MakeFirstPass(); }},
//@@ step 9
        {"resolve", [&] { return MakeResolve(); }},
//@@ step 8
    });
}

Result<void> Tiles::MakeDevice()
{
    Devices::DeviceFeatureSet features;
    features.GraphicsOperations();
//@@ step 11
    // The table of every texture: an array of no fixed size, indexed by a number that differs from pixel to pixel,
    // with the four flags' features.
    features.Require(&VkPhysicalDeviceVulkan12Features::runtimeDescriptorArray)
        .Require(&VkPhysicalDeviceVulkan12Features::shaderSampledImageArrayNonUniformIndexing)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingPartiallyBound)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingSampledImageUpdateAfterBind)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingUpdateUnusedWhilePending)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingVariableDescriptorCount);
//@@ step 8
    return CreateDevice(std::move(features));
}
//@@ step 11

// One texture: painted, its levels made, filled through one staging buffer, and given a place in the table.
Result<uint32_t> Tiles::AddTexture(uint32_t material)
{
    Resources::ImageBuilder builder;
    builder.SetExtent(kTextureSize, kTextureSize)
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .SetFullMipChain()
        .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
        .SetDebugName("material " + std::to_string(material));
    const uint32_t levels = Resources::MipLevelCount({kTextureSize, kTextureSize});

    // Every level, one after another in one buffer; a copy for each, from its own offset.
    std::vector<uint32_t>          texels;
    std::vector<VkBufferImageCopy> regions;
    std::vector<uint32_t>          level = PaintMaterial(material);
    for (uint32_t k = 0u, size = kTextureSize; k < levels; ++k, size /= 2u)
    {
        regions.push_back(Resources::MakeBufferImageCopy(builder.Desc(), k, 0u, 1u, texels.size() * sizeof(uint32_t)));
        texels.insert(texels.end(), level.begin(), level.end());
        if (size > 1u)
            level = NextLevel(level, size);
    }
    auto texture = builder.Build(Device(), Allocator());
    if (!texture)
        return texture.GetError();
    auto staging = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(texels),
                                         VK_BUFFER_USAGE_TRANSFER_SRC_BIT, "staging");
    if (!staging)
        return staging.GetError();
    const VkImage image = texture->Handle();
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
    const std::optional<uint32_t> slot = slots_.Acquire();
    if (!slot)
        return Error{ErrorCode::OutOfMemory, "the table of " + std::to_string(kTableCapacity) + " textures is full"};
    Descriptors::DescriptorWriter()
        .WriteImage(0, texture->View(), textureSampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, *slot)
        .Update(Device(), tableSet_);
    textures_.push_back(std::move(texture).Value());
    return *slot;
}

Result<void> Tiles::MakeMaterials()
{
    // Linear between texels and between levels, repeating. Its own anisotropy stays off: the resolve takes the samples.
    if (auto made = Resources::SamplerBuilder()
                        .SetFilter(Resources::Filter::Linear)
                        .SetMipmapMode(Resources::MipmapMode::Linear)
                        .SetAddressMode(Resources::AddressMode::Repeat)
                        .SetDebugName("materials")
                        .Build(Device())
                        .MoveInto(textureSampler_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, kTableCapacity)
                        .SetBindingFlags(Descriptors::RequiredBindingFlags())
                        .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT)
                        .Build(Device())
                        .MoveInto(tableLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, kTableCapacity)
                        .AddFlags(VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT)
                        .Build(Device())
                        .MoveInto(tableSets_);
        !made)
        return made;
    if (auto made = tableSets_->Allocate(*tableLayout_, kTableCapacity).MoveInto(tableSet_); !made)
        return made;
    // The first place, 0, goes to the missing material: a tile whose place was never set shows it.
    if (auto missing = AddTexture(kMissing); !missing)
        return missing.GetError();
    for (uint32_t material = 0u; material < kMaterials; ++material)
    {
        auto slot = AddTexture(material);
        if (!slot)
            return slot.GetError();
        materialSlots_.push_back(*slot);
    }
    LogInfo() << LogCategory() << kMaterials << " materials and the missing one in a table of " << kTableCapacity << End();
    return Ok();
}

//@@ step 10
Result<void> Tiles::MakeScene()
{
    // The corridor: a floor 4 tiles wide and two walls 3 tiles high, 24 tiles deep, each tile a square metre.
    std::vector<TileVertex> vertices;
    std::vector<uint32_t>   indices;
    const auto add = [&](glm::vec3 corner, glm::vec3 along, glm::vec3 up, uint32_t material) {
        const uint32_t first = static_cast<uint32_t>(vertices.size());
//@@ step 10 until 11
        const uint32_t place = material;
//@@ step 11
        const uint32_t place = materialSlots_[material];
//@@ step 10
        vertices.push_back({corner, {0.f, 0.f}, place});
        vertices.push_back({corner + along, {1.f, 0.f}, place});
        vertices.push_back({corner + up, {0.f, 1.f}, place});
        vertices.push_back({corner + along + up, {1.f, 1.f}, place});
        for (const uint32_t k : {0u, 1u, 2u, 2u, 1u, 3u})
            indices.push_back(first + k);
    };
    constexpr uint32_t kDeep = 24u;
    for (uint32_t row = 0u; row < kDeep; ++row)
    {
        const float z = -static_cast<float>(row);
        for (uint32_t column = 0u; column < 4u; ++column)   // the floor, left to right
            add({-2.f + static_cast<float>(column), 0.f, z}, {1.f, 0.f, 0.f}, {0.f, 0.f, -1.f}, (column + row) % 2u);
        for (uint32_t course = 0u; course < 3u; ++course)    // the walls, from the floor up
        {
            const float y = static_cast<float>(course);
            add({-2.f, y, z}, {0.f, 0.f, -1.f}, {0.f, 1.f, 0.f}, 2u + (row + course) % 2u);
            add({2.f, y, z}, {0.f, 0.f, -1.f}, {0.f, 1.f, 0.f}, 4u + (row + course) % 2u);
        }
    }
    indexCount_ = static_cast<uint32_t>(indices.size());
    LogInfo() << LogCategory() << vertices.size() / 4u << " tiles, " << indexCount_ / 3u << " triangles" << End();

    const float aspect = static_cast<float>(TargetWidth()) / static_cast<float>(TargetHeight());
    viewProjection_ = Common::Perspective(glm::radians(60.f), aspect, 0.1f, 100.f) *
                      Common::LookAt({0.f, 1.f, 1.5f}, {0.f, 0.8f, -10.f});

    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const TileVertex>(vertices),
                                          VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "vertices")
                        .MoveInto(vertices_);
        !made)
        return made;
    return Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(indices),
                                 VK_BUFFER_USAGE_INDEX_BUFFER_BIT, "indices")
        .MoveInto(indices_);
}

//@@ step 9
Result<void> Tiles::MakeGBuffer()
{
    const auto target = [&](VkFormat format, const char* name, std::optional<Resources::Image>& image) {
        return Resources::ImageBuilder()
            .SetExtent(TargetWidth(), TargetHeight())
            .SetFormat(format)
            .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)
            .SetDebugName(name)
            .Build(Device(), Allocator())
            .MoveInto(image);
    };
    if (auto made = target(kUvFormat, "uvs", uvs_); !made)
        return made;
    if (auto made = target(kRateFormat, "rates", rates_); !made)
        return made;
    if (auto made = target(kPlaceFormat, "places", places_); !made)
        return made;
    // texelFetch reads a texel by its address: the sampler filters nothing, and an integer format allows nearest only.
    if (auto made = Resources::SamplerBuilder()
                        .SetFilter(Resources::Filter::Nearest)
                        .SetMipmapMode(Resources::MipmapMode::Nearest)
                        .SetDebugName("g-buffer")
                        .Build(Device())
                        .MoveInto(gbufferSampler_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 3)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .Build(Device())
                        .MoveInto(gbufferLayout_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*gbufferLayout_).MoveInto(gbufferSet_); !made)
        return made;
    const VkSampler nearest = gbufferSampler_->Handle();
    Descriptors::DescriptorWriter()
        .WriteImage(0, uvs_->View(), nearest, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
        .WriteImage(1, rates_->View(), nearest, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
        .WriteImage(2, places_->View(), nearest, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
        .Update(Device(), gbufferSet_);
    return Ok();
}

//@@ step 10
Result<void> Tiles::MakeFirstPass()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/scene.vert"))
        .AddShader(ShaderPath("Shaders/gbuffer.frag"))
        .AddVertexBinding(0, sizeof(TileVertex))
        .AddVertexAttribute(0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(TileVertex, position))
        .AddVertexAttribute(1, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(TileVertex, uv))
        .AddVertexAttribute(2, 0, VK_FORMAT_R32_UINT, offsetof(TileVertex, place))
        .SetCullMode(Pipelines::CullMode::None)
        .AddColorAttachment(kUvFormat)
        .AddColorAttachment(kRateFormat)
        .AddColorAttachment(kPlaceFormat)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4))
        .SetDebugName("first pass")
        .Build(Device())
        .MoveInto(first_);
}

//@@ step 9
Result<void> Tiles::MakeResolve()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/fullscreen.vert"))
        .AddShader(ShaderPath("Shaders/resolve.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .AddDescriptorSetLayout(*gbufferLayout_)
//@@ step 11
        .AddDescriptorSetLayout(*tableLayout_)
//@@ step 12
        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(uint32_t))
//@@ step 9
        .SetDebugName("resolve")
        .Build(Device())
        .MoveInto(resolve_);
}

// The first pass: the G-buffer cleared (a place of 0 is the sky), every tile drawn into it, and the hand-over.
void Tiles::RecordFirstPass(VkCommandBuffer cb) const
{
    const std::array<VkImage, 3> images{uvs_->Handle(), rates_->Handle(), places_->Handle()};
    for (const VkImage image : images)
        Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                   VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    const std::array<VkRenderingAttachmentInfo, 3> attachments{
        Attachment(uvs_->View(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_ATTACHMENT_LOAD_OP_CLEAR,
                   VK_ATTACHMENT_STORE_OP_STORE),
        Attachment(rates_->View(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_ATTACHMENT_LOAD_OP_CLEAR,
                   VK_ATTACHMENT_STORE_OP_STORE),
        Attachment(places_->View(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_ATTACHMENT_LOAD_OP_CLEAR,
                   VK_ATTACHMENT_STORE_OP_STORE)};
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = TargetScissor();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = static_cast<uint32_t>(attachments.size());
    rendering.pColorAttachments    = attachments.data();
    vkCmdBeginRendering(cb, &rendering);
//@@ step 10
    first_->Bind(cb);
    const VkViewport viewport = TargetViewport();
    const VkRect2D   scissor  = TargetScissor();
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &scissor);
    vkCmdPushConstants(cb, first_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4), &viewProjection_);
    vertices_->BindAsVertexBuffer(cb);
    indices_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(cb, indexCount_, 1u, 0u, 0, 0u);
//@@ step 9
    vkCmdEndRendering(cb);
    // The hand-over: written as attachments, read by the second pass.
    for (const VkImage image : images)
        Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                                   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}

//@@ step 8
Result<void> Tiles::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

//@@ step 9
    RecordFirstPass(cb);

    // The second pass: one triangle over the whole target, every pixel textured from what was stored.
//@@ step 8
    const VkImage target = frame.Target().Image();
//@@ step 8 until 9
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kHorizon, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 9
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
//@@ step 9 until 11
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, resolve_->Layout(), 0u, 1u, &gbufferSet_, 0u, nullptr);
//@@ step 11
    const std::array<VkDescriptorSet, 2> sets{gbufferSet_, tableSet_};
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, resolve_->Layout(), 0u, 2u, sets.data(), 0u, nullptr);
//@@ step 12
    vkCmdPushConstants(cb, resolve_->Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(uint32_t), &taps_);
//@@ step 9
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 8

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
