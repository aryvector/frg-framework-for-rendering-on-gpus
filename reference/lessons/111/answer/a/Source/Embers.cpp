//@@ step 7
#include "Embers.hpp"

#include <Common/Colour.hpp>
//@@ step 9
#include <Common/CpuRandom.hpp>
//@@ step 8
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Common/Vertices.hpp>
//@@ step 9
#include <Core/Log.hpp>
#include <Devices/PhysicalDevice.hpp>
//@@ step 7
#include <Framework/Steps.hpp>
//@@ step 9
#include <Pipelines/Compute.hpp>
//@@ step 8
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 9
#include <Sync/Sync.hpp>
//@@ step 7

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kSky     = 0x0B0E1Au;   // the clear colour, stored as it is (the target is UNORM)
//@@ step 9
constexpr uint32_t kEmbers  = 256u;        // one group of 256 sorts them: one invocation an ember
//@@ step 8
constexpr uint32_t kSceneHeight = 480u;    // the scene's viewport: the rows above the strip
constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;
const glm::vec3    kEye{0.f, 2.2f, 9.f};
const glm::vec3    kLookAt{0.f, 1.0f, 0.f};
//@@ step 9
const glm::vec3    kPillar{2.3f, 0.9f, 1.8f};   // the pillar's centre (stone.vert has it too)

// The vortex (given in the README): six embers by hand, then a funnel of 250 from the seed. Ember 0 is near and ember 1
// far behind it, both still, left of the funnel; embers 2 and 3 turn together under the funnel, 3 further out, and pass
// behind the axis at frame 59; ember 4 hangs in front of the pillar and ember 5 behind it.
std::vector<Embers::Ember> MakeVortex(uint32_t seed)
{
    constexpr std::array<uint32_t, 6> palette{0xFF7A2Eu, 0xFFC24Au, 0xF2463Cu, 0x5AB4FFu, 0xB46CFFu, 0x7CF0A0u};
    std::vector<Embers::Ember> embers;
    const auto still = [&](glm::vec3 p, uint32_t colour, float size) {
        embers.push_back({glm::length(glm::vec2(p.x, p.z)), std::atan2(p.z, p.x), p.y, 0.f,
                          Common::Colour::FromHex(colour).AsVec3(), size});
    };
    const glm::vec3 near{-2.8f, 3.f, 1.f};
    still(near, 0x3C8CFFu, 0.3f);
    still(kEye + 1.25f * (near - kEye), 0xFF5030u, 0.7f);
    const float turned = -0.5f * Common::kPi - 59.f * 0.05f;   // at frame 59: -90 degrees, behind the axis
    embers.push_back({0.8f, turned, -1.6f, 0.05f, Common::Colour::FromHex(0x40E070u).AsVec3(), 0.3f});
    embers.push_back({1.8f, turned, -1.6f, 0.05f, Common::Colour::FromHex(0xE040C0u).AsVec3(), 0.45f});
    still({2.3f, 1.9f, 2.6f}, 0xFFD040u, 0.22f);
    still(kEye + 1.6f * (kPillar + glm::vec3{0.f, 0.1f, 0.f} - kEye), 0xF0F4FFu, 0.3f);
    Common::CpuRandom random(seed);
    while (embers.size() < kEmbers)
    {
        const float    height = random.Range(-0.4f, 3.4f);
        const float    radius = 0.5f + 0.45f * (height + 0.4f) + random.Range(-0.3f, 0.3f);
        const float    angle  = random.Range(0.f, 2.f * Common::kPi);
        const float    spin   = random.Range(0.02f, 0.04f);
        const float    size   = random.Range(0.08f, 0.2f);
        const uint32_t colour = palette[random.Below(6u)];
        embers.push_back({radius, angle, height, spin, Common::Colour::FromHex(colour).AsVec3(), size});
    }
    return embers;
}
//@@ step 7
} // namespace

Embers::Embers() : App("Embers", "A vortex of see-through embers, sorted far to near on the GPU every frame")
{
//@@ step 9
    AddOption("seed", "Which vortex: the embers' places, sizes and colours come from this", seed_);
//@@ step 7
}

Result<void> Embers::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.GraphicsOperations().ComputeOperations();
             return CreateDevice(std::move(features));
         }},
//@@ step 9
        {"subgroups", [&] {
             const Devices::DeviceDescription gpu =
                 Devices::DescribePhysicalDevice(Device().PhysicalHandle(), VK_NULL_HANDLE);
             if (!gpu.subgroupOps.Contains(Devices::SubgroupOp::Basic | Devices::SubgroupOp::Ballot))
                 return Failed(ErrorCode::NotSupported, "this GPU's subgroups cannot take a ballot");
             LogInfo() << LogCategory() << "subgroups of " << gpu.subgroupSize << ": " << kEmbers / gpu.subgroupSize
                       << " in the group of 256" << End();
             return Ok();
         }},
//@@ step 8
        {"scene", [&] { return MakeScene(); }},
//@@ step 9
        {"set", [&] { return MakeSet(); }},
        {"sort", [&] { return MakeSort(); }},
//@@ step 8
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 7
    });
}
//@@ step 8

Result<void> Embers::MakeScene()
{
    if (TargetWidth() != 512u || TargetHeight() != 512u)
        return Failed(ErrorCode::InvalidArgument, "the picture is 512 x 512: leave --width and --height alone");
    // The pillar: one cube of side 1, which stone.vert scales and moves.
    const Common::Mesh cube = Common::MakeCube(1.f);
    stoneIndices_ = static_cast<uint32_t>(cube.indices.size());
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(cube.vertices),
                                          VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "pillar vertices")
                        .MoveInto(stoneVertices_);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(cube.indices),
                                          VK_BUFFER_USAGE_INDEX_BUFFER_BIT, "pillar indices")
                        .MoveInto(stoneIndexBuffer_);
        !made)
        return made;

    // The camera: its picture is the scene's viewport, 512 x 480, so that is its aspect.
    const float aspect = static_cast<float>(TargetWidth()) / static_cast<float>(kSceneHeight);
    drawPush_.view       = Common::LookAt(kEye, kLookAt);
    drawPush_.projection = Common::Perspective(glm::radians(45.f), aspect, 1.f, 30.f);
//@@ step 9
    // Row 2 of the view matrix: its z, which is minus the distance in front of the eye.
    sortPush_.depthRow = glm::transpose(drawPush_.view)[2];
//@@ step 8

    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(kDepthFormat)
        .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)
        .SetDebugName("depth")
        .Build(Device(), Allocator())
        .MoveInto(depth_);
}

//@@ step 9
Result<void> Embers::MakeSet()
{
    // The embers as given; where each is this frame (written by the sort, read by the draw); and the sorted list of
    // (key, ember) pairs.
    const std::vector<Ember> embers = MakeVortex(seed_);
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Ember>(embers),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "embers")
                        .MoveInto(embers_);
        !made)
        return made;
    if (auto made = Resources::BufferBuilder()
                        .SetSize(kEmbers * sizeof(glm::vec4))
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                        .SetDebugName("now")
                        .Build(Device(), Allocator())
                        .MoveInto(now_);
        !made)
        return made;
    if (auto made = Resources::BufferBuilder()
                        .SetSize(kEmbers * 2u * sizeof(uint32_t))
                        .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                        .SetDebugName("sorted")
                        .Build(Device(), Allocator())
                        .MoveInto(sorted_);
        !made)
        return made;

    const VkShaderStageFlags both = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_VERTEX_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, both)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, both)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, both)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 3)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, embers_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(1, now_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(2, sorted_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Embers::MakeSort()
{
    // One group of 256 invocations: more than the 128 Vulkan promises every GPU, so ask this one first.
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    const auto problems = Pipelines::ValidateDispatch({1u, 1u, 1u}, {kEmbers, 1u, 1u}, limits);
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/sort.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(SortPush))
        .SetDebugName("sort")
        .Build(Device())
        .MoveInto(sort_);
}

//@@ step 8
Result<void> Embers::MakePipelines()
{
    // The pillar: opaque, drawn first, depth tested and written.
    if (auto made = Pipelines::GraphicsPipelineBuilder()
                        .AddShader(ShaderPath("Shaders/stone.vert"))
                        .AddShader(ShaderPath("Shaders/colour.frag"))
                        .AddVertexBinding(0u, sizeof(Common::Vertex3D))
                        .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, position))
                        .AddVertexAttribute(1u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, normal))
                        .SetCullMode(Pipelines::CullMode::Back)
                        .SetFrontFace(Pipelines::FrontFace::CounterClockwise)
                        .SetColorFormat(TargetFormat())
                        .SetDepthFormat(kDepthFormat)
                        .SetDepthTest(true, VK_COMPARE_OP_LESS)
                        .SetDepthWrite(true)
                        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(DrawPush))
                        .SetDebugName("stone")
                        .Build(Device())
                        .MoveInto(stone_);
        !made)
        return made;
//@@ step 10
    // The embers: premultiplied colour put over what is there; depth tested against the pillar, never written.
    if (auto made = Pipelines::GraphicsPipelineBuilder()
                        .AddShader(ShaderPath("Shaders/spark.vert"))
                        .AddShader(ShaderPath("Shaders/spark.frag"))
                        .SetCullMode(Pipelines::CullMode::None)
                        .AddColorAttachment(TargetFormat(), Pipelines::BlendMode::PremultipliedAlpha)
                        .SetDepthFormat(kDepthFormat)
                        .SetDepthTest(true, VK_COMPARE_OP_LESS)
                        .SetDepthWrite(false)
                        .AddDescriptorSetLayout(*setLayout_)
                        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(DrawPush))
                        .SetDebugName("sparks")
                        .Build(Device())
                        .MoveInto(sparks_);
        !made)
        return made;
//@@ step 9
    // The strip: the sorted keys, opaque, over everything.
    if (auto made = Pipelines::GraphicsPipelineBuilder()
                        .AddShader(ShaderPath("Shaders/strip.vert"))
                        .AddShader(ShaderPath("Shaders/colour.frag"))
                        .SetCullMode(Pipelines::CullMode::None)
                        .SetColorFormat(TargetFormat())
                        .SetDepthFormat(kDepthFormat)
                        .SetDepthTest(false)
                        .SetDepthWrite(false)
                        .AddDescriptorSetLayout(*setLayout_)
                        .SetDebugName("strip")
                        .Build(Device())
                        .MoveInto(strip_);
        !made)
        return made;
//@@ step 8
    return Ok();
}

//@@ step 7
Result<void> Embers::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 9

    // The sort: one group of 256 moves the embers to this frame, keys them by depth and sorts the keys.
    sortPush_.frame = static_cast<uint32_t>(frame.Index());
    sort_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, sort_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, sort_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(SortPush), &sortPush_);
    vkCmdDispatch(cb, 1u, 1u, 1u);
    // The draws' vertex shaders read where each ember is and the sorted list.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
//@@ step 7

    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
//@@ step 8
    Resources::TransitionImage(cb, depth_->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
//@@ step 7
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = frame.Target().View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue  = Common::Colour::FromHex(kSky).AsClearValue();
//@@ step 8
    VkRenderingAttachmentInfo depth{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    depth.imageView               = depth_->View();
    depth.imageLayout             = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    depth.loadOp                  = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth.storeOp                 = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.clearValue.depthStencil = {1.f, 0u};
//@@ step 7
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
//@@ step 8
    rendering.pDepthAttachment     = &depth;
//@@ step 7
    vkCmdBeginRendering(cb, &rendering);
//@@ step 8

    // The scene's viewport: the 480 rows above the strip.
    const VkViewport viewport{0.f, 0.f, static_cast<float>(TargetWidth()), static_cast<float>(kSceneHeight), 0.f, 1.f};
    const VkRect2D   scissor{{0, 0}, {TargetWidth(), kSceneHeight}};
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &scissor);
    // The opaque pillar first; then the embers, one quad each, in the sorted order: instance k is slot k.
    stone_->Bind(cb);
    vkCmdPushConstants(cb, stone_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(DrawPush), &drawPush_);
    stoneVertices_->BindAsVertexBuffer(cb);
    stoneIndexBuffer_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);
    vkCmdDrawIndexed(cb, stoneIndices_, 1u, 0u, 0, 0u);
//@@ step 10
    sparks_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, sparks_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, sparks_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(DrawPush), &drawPush_);
    vkCmdDraw(cb, 6u, kEmbers, 0u, 0u);
//@@ step 9

    // The strip, through the whole target's viewport.
    frame.SetViewportAndScissor(cb);
    strip_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, strip_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDraw(cb, 6u, kEmbers, 0u, 0u);
//@@ step 7
    vkCmdEndRendering(cb);

    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
