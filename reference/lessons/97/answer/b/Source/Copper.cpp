//@@ step 14
#include "Copper.hpp"

#include <Common/Colour.hpp>
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
//@@ step 18
#include <Core/Log.hpp>
#include <Formats/Formats.hpp>
//@@ step 14
#include <FrameGraph/RenderTargets.hpp>
#include <Framework/Steps.hpp>
//@@ step 15
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 14

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr VkFormat kAlbedoFormat = VK_FORMAT_R8G8B8A8_UNORM;
constexpr Common::Colour kNight{0.020f, 0.030f, 0.050f, 1.f};   // where the ball is not
static_assert(sizeof(Copper::Scene) == 68u, "the shaders' Scene block is 68 bytes");
//@@ step 17
static_assert(sizeof(Copper::Bars) == 36u, "the shaders' Bars block is 36 bytes");
//@@ step 14

// One way of storing a normal: its target's format, whether the two numbers are octahedral, and the bits of each.
struct Way final
{
    const char* name;
    VkFormat    format;
    bool        octahedral;
    uint32_t    bits;   ///< 0: 16-bit floats
};
constexpr std::array<Way, 4> kWays{{
    {"x, y, z in 16-bit floats", VK_FORMAT_R16G16B16A16_SFLOAT, false, 0u},
    {"x, y, z in 8 bits", VK_FORMAT_R8G8B8A8_UNORM, false, 8u},
    {"octahedral in 8 bits", VK_FORMAT_R8G8_UNORM, true, 8u},
    {"octahedral in 16 bits", VK_FORMAT_R16G16_UNORM, true, 16u},
}};

//@@ step 18
// pack.frag's OctEncode and show.frag's OctDecode, on the CPU, in doubles.
glm::dvec2 OctEncode(glm::dvec3 n)
{
    n /= std::abs(n.x) + std::abs(n.y) + std::abs(n.z);
    if (n.z < 0.0)
        return {(1.0 - std::abs(n.y)) * (n.x >= 0.0 ? 1.0 : -1.0), (1.0 - std::abs(n.x)) * (n.y >= 0.0 ? 1.0 : -1.0)};
    return {n.x, n.y};
}

glm::dvec3 OctDecode(glm::dvec2 e)
{
    glm::dvec3 n{e.x, e.y, 1.0 - std::abs(e.x) - std::abs(e.y)};
    if (n.z < 0.0)
        n = {(1.0 - std::abs(e.y)) * (e.x >= 0.0 ? 1.0 : -1.0), (1.0 - std::abs(e.x)) * (e.y >= 0.0 ? 1.0 : -1.0), n.z};
    return glm::normalize(n);
}

// A number from -1 to 1 as an unsigned normalized number of `bits` bits holds it, read back: Lesson 49's two
// conversions, with the move from -1..1 to 0..1 before and its undoing after.
double ThroughUnorm(double value, uint32_t bits)
{
    const uint32_t stored = Formats::FloatToUnorm(static_cast<float>(value * 0.5 + 0.5), bits);
    return static_cast<double>(Formats::UnormToFloat(stored, bits)) * 2.0 - 1.0;
}

// A number as a 16-bit float holds it, read back: 5 bits of exponent, 10 of mantissa, a sign.
double ThroughHalf(double value)
{
    const uint32_t stored = Formats::FloatToSmallFloat(static_cast<float>(value), 5u, 10u, true);
    return static_cast<double>(Formats::SmallFloatToFloat(stored, 5u, 10u, true));
}

// The normal a shader reads back after `way` stored n.
glm::dvec3 Stored(glm::dvec3 n, const Way& way)
{
    if (way.octahedral)
    {
        const glm::dvec2 e = OctEncode(n);
        return OctDecode({ThroughUnorm(e.x, way.bits), ThroughUnorm(e.y, way.bits)});
    }
    if (way.bits == 0u)
        return glm::normalize(glm::dvec3{ThroughHalf(n.x), ThroughHalf(n.y), ThroughHalf(n.z)});
    return glm::normalize(glm::dvec3{ThroughUnorm(n.x, way.bits), ThroughUnorm(n.y, way.bits), ThroughUnorm(n.z, way.bits)});
}

// The angle between two unit vectors, in degrees. From atan2 of the cross product's length and the dot product: acos of
// the dot product alone cannot tell a small angle from none (the cosine of 0.01 degrees is 0.99999998).
double AngleBetween(glm::dvec3 a, glm::dvec3 b)
{
    return glm::degrees(std::atan2(glm::length(glm::cross(a, b)), glm::dot(a, b)));
}
//@@ step 14
} // namespace

Copper::Copper() : App("Copper", "A hammered copper ball, its normal stored four ways: the bytes, and what they cost")
{
    AddOption("dimples", "Dents around the ball", dimples_);
//@@ step 17
    AddOption("shine", "How sharp the copper's glint is", shine_);
//@@ step 18
    AddOption("directions", "Directions the measurement of each way's worst angle tries", directions_);
//@@ step 14
}

Result<void> Copper::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.GraphicsOperations();
             return CreateDevice(std::move(features));
         }},
        {"ball", [&] { return MakeBall(); }},
        {"targets", [&] { return MakeTargets(); }},
//@@ step 15
        {"first pass", [&] { return MakeFirstPass(); }},
//@@ step 17
        {"second pass", [&] { return MakeSecondPass(); }},
//@@ step 18
        {"measure", [&] { return Measure(); }},
//@@ step 14
    });
}

Result<void> Copper::MakeBall()
{
    if (dimples_ < 2u)
        return Failed(ErrorCode::InvalidArgument, "--dimples must be at least 2, got " + std::to_string(dimples_));
    // The camera stands to one side of the world's z axis, so that it sees normals with z above 0 and below.
    const glm::vec3 eye{3.6f, 1.1f, 0.9f};
    scene_.viewProjection = Common::Perspective(glm::radians(35.f), 1.f, 1.f, 10.f) * Common::LookAt(eye, {0.f, 0.f, 0.f});
    // The ball, turned about the line to the camera: its rows of dents then run aslant on the screen, and where u grows
    // is not where the screen's x grows.
    Common::Mesh ball = Common::MakeSphere(1.f, 64u, 32u);
    const glm::mat3 tilt{glm::rotate(glm::mat4{1.f}, 0.6f, glm::normalize(eye))};
    for (Common::Vertex3D& vertex : ball.vertices)
    {
        vertex.position = tilt * vertex.position;
        vertex.normal   = tilt * vertex.normal;
    }
    indexCount_ = static_cast<uint32_t>(ball.indices.size());
    scene_.dimples = static_cast<float>(dimples_);
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(ball.vertices),
                                          VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "ball vertices")
                        .MoveInto(vertices_);
        !made)
        return made;
    return Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(ball.indices),
                                 VK_BUFFER_USAGE_INDEX_BUFFER_BIT, "ball indices")
        .MoveInto(indices_);
}

Result<void> Copper::MakeTargets()
{
    // Four panels: each target is half the output's width and half its height.
    FrameGraph::TargetSize half;
    half.mode  = FrameGraph::TargetSize::Mode::RelativeToOutput;
    half.scale = 0.5f;
    extent_    = FrameGraph::ResolveExtent(half, TargetExtent());
    const VkImageUsageFlags usage =
        FrameGraph::RequiredUsage({FrameGraph::TargetUse::ColourWrite, FrameGraph::TargetUse::Sampled});
    const auto target = [&](VkFormat format, const char* name, std::optional<Resources::Image>& out) {
        return Resources::ImageBuilder()
            .SetExtent(extent_.width, extent_.height)
            .SetFormat(format)
            .AddUsage(usage)
            .SetDebugName(name)
            .Build(Device(), Allocator())
            .MoveInto(out);
    };
    if (auto made = target(kAlbedoFormat, "albedo", albedo_); !made)
        return made;
    for (size_t w = 0u; w < kWays.size(); ++w)
        if (auto made = target(kWays[w].format, kWays[w].name, normals_[w]); !made)
            return made;
    return Ok();
}

//@@ step 15
Result<void> Copper::MakeFirstPass()
{
    const Common::VertexLayout layout = Common::Vertex3D::Layout();
    Pipelines::GraphicsPipelineBuilder pack;
    pack.AddShader(ShaderPath("Shaders/ball.vert"))
        .AddShader(ShaderPath("Shaders/pack.frag"))
        .AddVertexBinding(0u, layout.stride)
        .AddColorAttachment(kAlbedoFormat)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Scene))
        .SetDebugName("pack");
    for (const Common::VertexAttribute& attribute : layout.attributes)
        pack.AddVertexAttribute(attribute.location, 0u, attribute.format, attribute.offset);
    // The colour attachments in the order of pack.frag's outputs: the albedo, then the four ways.
    for (const Way& way : kWays)
        pack.AddColorAttachment(way.format);
    return pack.Build(Device()).MoveInto(pack_);
}

//@@ step 17
Result<void> Copper::MakeSecondPass()
{
    bars_.shine = shine_;
    if (auto made = Resources::SamplerBuilder()
                        .SetFilter(Resources::Filter::Nearest)
                        .SetMipmapMode(Resources::MipmapMode::Nearest)
                        .SetDebugName("targets")
                        .Build(Device())
                        .MoveInto(sampler_);
        !made)
        return made;
    Descriptors::DescriptorSetLayoutBuilder layout;
    for (uint32_t binding = 0u; binding < 5u; ++binding)
        layout.AddBinding(binding, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT);
    if (auto made = layout.Build(Device()).MoveInto(setLayout_); !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 5)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter writer;
    writer.WriteImage(0, albedo_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    for (uint32_t w = 0u; w < 4u; ++w)
        writer.WriteImage(1u + w, normals_[w]->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    writer.Update(Device(), set_);
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/screen.vert"))
        .AddShader(ShaderPath("Shaders/show.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Bars))
        .SetDebugName("show")
        .Build(Device())
        .MoveInto(show_);
}

//@@ step 18
Result<void> Copper::Measure()
{
    if (directions_ < 1u)
        return Failed(ErrorCode::InvalidArgument, "--directions must be at least 1");
    // Directions spread evenly over the sphere: a spiral from one pole to the other, the golden angle between turns.
    const double golden = Common::kPi * (3.0 - std::sqrt(5.0));
    std::array<double, 4> worst{};
    for (uint32_t i = 0u; i < directions_; ++i)
    {
        const double z = 1.0 - (2.0 * i + 1.0) / directions_;
        const double r = std::sqrt(1.0 - z * z);
        const glm::dvec3 n{r * std::cos(golden * i), r * std::sin(golden * i), z};
        for (size_t w = 0u; w < kWays.size(); ++w)
            worst[w] = std::max(worst[w], AngleBetween(n, Stored(n, kWays[w])));
    }
    for (size_t w = 0u; w < kWays.size(); ++w)
    {
        bars_.bytes[w] = Formats::FindFormat(kWays[w].format)->blockBytes;
        bars_.worst[w] = static_cast<float>(worst[w]);
        LogInfo() << LogCategory() << kWays[w].name << ": " << bars_.bytes[w] << " bytes, worst "
                  << std::format("{:.4f}", worst[w]) << " degrees of " << directions_ << " directions" << End();
    }
    return Ok();
}

//@@ step 15
void Copper::RecordFirstPass(VkCommandBuffer cb) const
{
    // The ball once, into the albedo and the four normal targets together. Each is cleared to 0: an albedo whose alpha
    // is 0 is "nothing here".
    const VkImageLayout written = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    std::array<VkRenderingAttachmentInfo, 5> targets{};
    for (uint32_t t = 0u; t < 5u; ++t)
    {
        const Resources::Image& image = t == 0u ? *albedo_ : *normals_[t - 1u];
        Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, written);
        targets[t]             = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        targets[t].imageView   = image.View();
        targets[t].imageLayout = written;
        targets[t].loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
        targets[t].storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    }
    const VkRect2D   area{{0, 0}, extent_};
    const VkViewport viewport{0.f, 0.f, static_cast<float>(extent_.width), static_cast<float>(extent_.height), 0.f, 1.f};
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = area;
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = static_cast<uint32_t>(targets.size());
    rendering.pColorAttachments    = targets.data();
    vkCmdBeginRendering(cb, &rendering);
    pack_->Bind(cb);
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &area);
    vkCmdPushConstants(cb, pack_->Layout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Scene),
                       &scene_);
    const VkBuffer     vertices = vertices_->Handle();
    const VkDeviceSize offset   = 0u;
    vkCmdBindVertexBuffers(cb, 0u, 1u, &vertices, &offset);
    vkCmdBindIndexBuffer(cb, indices_->Handle(), 0u, VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(cb, indexCount_, 1u, 0u, 0, 0u);
    vkCmdEndRendering(cb);

    // The hand-over: written as attachments, read by the second pass.
    for (uint32_t t = 0u; t < 5u; ++t)
        Resources::TransitionImage(cb, (t == 0u ? *albedo_ : *normals_[t - 1u]).Handle(), VK_IMAGE_ASPECT_COLOR_BIT, written,
                                   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}

//@@ step 14
Result<void> Copper::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

//@@ step 15
    RecordFirstPass(cb);

//@@ step 14
    // The second pass draws into the frame's target, cleared to the night first.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView        = frame.Target().View();
    colour.imageLayout      = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp           = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp          = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue.color = kNight.AsClearColor();
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
//@@ step 17
    show_->Bind(cb);
    frame.SetViewportAndScissor(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, show_->Layout(), 0u, 1u, &set_, 0u, nullptr);
    vkCmdPushConstants(cb, show_->Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Bars), &bars_);
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
//@@ step 14
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
