//@@ step 15
#include "Picker.hpp"

//@@ step 17
#include <Commands/IndirectCommands.hpp>
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Core/Log.hpp>
//@@ step 15
#include <Framework/Steps.hpp>
//@@ step 16
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 15 until 16
#include <Resources/Image.hpp>
//@@ step 17

#include <glm/gtc/matrix_transform.hpp>
//@@ step 15

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr VkClearColorValue kWall{{0.075f, 0.085f, 0.130f, 1.f}};   // where no toy is
//@@ step 16
constexpr VkFormat kIdFormat    = VK_FORMAT_R32_UINT;
//@@ step 17
constexpr uint32_t kToys        = 12u;
constexpr uint32_t kStride      = sizeof(VkDrawIndexedIndirectCommand);   // 20 bytes

// ---- The toys (given in the README). ----

/// Whether toy @p toy is a die (a cube) or a mirror ball (a sphere): they alternate, like a chessboard's squares.
constexpr bool IsDie(uint32_t toy) { return (toy % 4u + toy / 4u) % 2u == 0u; }

/// Where toy @p toy stands: four in a row, three rows, the first at the top left; each turned its own way.
glm::mat4 ToyModel(uint32_t toy)
{
    const glm::vec3 place{-3.3f + 2.2f * static_cast<float>(toy % 4u), 2.3f - 2.1f * static_cast<float>(toy / 4u), 0.f};
    const glm::mat4 model = glm::translate(glm::mat4{1.f}, place);
    return glm::rotate(model, glm::radians(20.f + 27.f * static_cast<float>(toy)), glm::normalize(glm::vec3{1.f, 0.6f, 0.3f}));
}

// ---- End of the given part. ----
//@@ step 16

// An attachment of a rendering. Its clear value is left at 0: for the ids, "nothing here".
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
//@@ step 15
} // namespace

Picker::Picker() : App("Picker", "A wall of toys and one picked pixel: the ids read back, and what they say shown")
{
//@@ step 19
    AddOption("pick_x", "The picked pixel's column, from the left", pickX_);
    AddOption("pick_y", "The picked pixel's row, from the top", pickY_);
//@@ step 15
}

Result<void> Picker::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] { return MakeDevice(); }},
//@@ step 16
        {"ids", [&] { return MakeIds(); }},
        {"show", [&] { return MakeShow(); }},
//@@ step 17
        {"toys", [&] { return MakeToys(); }},
        {"commands", [&] { return MakeCommands(); }},
//@@ step 18
        {"first pass", [&] { return MakeFirstPass(); }},
//@@ step 15
    });
}

Result<void> Picker::MakeDevice()
{
    Devices::DeviceFeatureSet features;
    features.GraphicsOperations();
//@@ step 17
    // One call that draws every command of a buffer, each command saying which toy it draws.
    features.Require(&VkPhysicalDeviceFeatures::multiDrawIndirect)
        .Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);
//@@ step 18
    // gl_PrimitiveID read in a fragment shader declares SPIR-V's Geometry capability.
    features.Require(&VkPhysicalDeviceFeatures::geometryShader);
//@@ step 15
    return CreateDevice(std::move(features));
}
//@@ step 16

Result<void> Picker::MakeIds()
{
//@@ step 19
    if (pickX_ >= TargetWidth() || pickY_ >= TargetHeight())
        return Failed(ErrorCode::InvalidArgument, "the picked pixel (" + std::to_string(pickX_) + ", " + std::to_string(pickY_) +
                                                      ") is outside the " + std::to_string(TargetWidth()) + " x " +
                                                      std::to_string(TargetHeight()) + " target");
//@@ step 16 until 19
    // The ids: drawn into by the first pass, read by the second.
//@@ step 19
    // The ids: drawn into by the first pass, read by the second, and copied out to be read on the CPU.
//@@ step 16
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(kIdFormat)
//@@ step 16 until 19
        .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)
//@@ step 19
        .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
//@@ step 16
        .SetDebugName("ids")
        .Build(Device(), Allocator())
        .MoveInto(ids_);
}

Result<void> Picker::MakeShow()
{
    // texelFetch reads a texel by its address: the sampler filters nothing, and an integer format allows nearest only.
    if (auto made = Resources::SamplerBuilder()
                        .SetFilter(Resources::Filter::Nearest)
                        .SetMipmapMode(Resources::MipmapMode::Nearest)
                        .SetDebugName("ids")
                        .Build(Device())
                        .MoveInto(idSampler_);
        !made)
        return made;
    // Room for the two sets the app will have: the ids, and the toys' matrices.
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .Build(Device())
                        .MoveInto(idLayout_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*idLayout_).MoveInto(idSet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, ids_->View(), idSampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
        .Update(Device(), idSet_);
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/fullscreen.vert"))
        .AddShader(ShaderPath("Shaders/show.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .AddDescriptorSetLayout(*idLayout_)
//@@ step 19
        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(uint32_t))
//@@ step 16
        .SetDebugName("show")
        .Build(Device())
        .MoveInto(show_);
}
//@@ step 17

Result<void> Picker::MakeToys()
{
    std::vector<glm::mat4> models;
    for (uint32_t toy = 0u; toy < kToys; ++toy)
        models.push_back(ToyModel(toy));
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const glm::mat4>(models),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "models")
                        .MoveInto(models_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_VERTEX_BIT)
                        .Build(Device())
                        .MoveInto(toyLayout_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*toyLayout_).MoveInto(toySet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, models_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), toySet_);
    const float aspect = static_cast<float>(TargetWidth()) / static_cast<float>(TargetHeight());
    viewProjection_ = Common::Perspective(glm::radians(40.f), aspect, 0.5f, 40.f) *
                      Common::LookAt({1.6f, 0.9f, 12.6f}, {0.f, -0.25f, 0.f});
    return Ok();
}

Result<void> Picker::MakeCommands()
{
    // One pool: the die's vertices and indices, then the ball's. A command says where its mesh starts in both.
    const Common::Mesh die  = Common::MakeCube(1.3f);
    const Common::Mesh ball = Common::MakeSphere(0.85f, 16u, 8u);
    std::vector<Common::Vertex3D> vertices = die.vertices;
    std::vector<uint32_t>         indices  = die.indices;
    vertices.insert(vertices.end(), ball.vertices.begin(), ball.vertices.end());
    indices.insert(indices.end(), ball.indices.begin(), ball.indices.end());
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(vertices),
                                          VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "vertices")
                        .MoveInto(vertices_);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(indices),
                                          VK_BUFFER_USAGE_INDEX_BUFFER_BIT, "indices")
                        .MoveInto(indices_);
        !made)
        return made;

    // One command a toy: its mesh, and firstInstance its number, which the vertex shader reads as gl_InstanceIndex.
    const uint32_t dieIndices  = static_cast<uint32_t>(die.indices.size());
    const uint32_t ballIndices = static_cast<uint32_t>(ball.indices.size());
    const int32_t  ballVertex  = static_cast<int32_t>(die.vertices.size());
    std::vector<VkDrawIndexedIndirectCommand> commands;
    for (uint32_t toy = 0u; toy < kToys; ++toy)
        commands.push_back(IsDie(toy) ? VkDrawIndexedIndirectCommand{dieIndices, 1u, 0u, 0, toy}
                                      : VkDrawIndexedIndirectCommand{ballIndices, 1u, dieIndices, ballVertex, toy});
    drawCount_ = static_cast<uint32_t>(commands.size());
    // The one call checked as it will be recorded: every command from offset 0, 20 bytes apart. The GPU's limits, with
    // each feature only if this device was made with it.
    Commands::IndirectLimits limits = Commands::QueryIndirectLimits(Device().PhysicalHandle());
    limits.multiDrawIndirect =
        limits.multiDrawIndirect && Features().IsEnabled(&VkPhysicalDeviceFeatures::multiDrawIndirect);
    limits.drawIndirectFirstInstance =
        limits.drawIndirectFirstInstance && Features().IsEnabled(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);
    const VkBufferUsageFlags usage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;
    const auto problems =
        Commands::ValidateIndirectDraw(drawCount_ * kStride, usage, 0u, drawCount_, kStride, kStride, limits);
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    if (!limits.drawIndirectFirstInstance)
        return Failed(ErrorCode::NotSupported, "the commands' firstInstance is not 0, and the device was made without "
                                               "drawIndirectFirstInstance");
    LogInfo() << LogCategory() << drawCount_ << " draws in one call, " << drawCount_ * kStride << " bytes of commands"
              << End();
    return Resources::HostBuffer(Device(), Allocator(), std::span<const VkDrawIndexedIndirectCommand>(commands), usage,
                                 "commands")
        .MoveInto(commands_);
}
//@@ step 18

Result<void> Picker::MakeFirstPass()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/toy.vert"))
        .AddShader(ShaderPath("Shaders/ids.frag"))
        .AddVertexBinding(0u, sizeof(Common::Vertex3D))
        .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Common::Vertex3D, position))
        // No depth target: no toy hides another, and each is convex, so with its back faces culled a pixel is covered
        // once at most.
        .SetCullMode(Pipelines::CullMode::Back)
        .SetFrontFace(Pipelines::FrontFace::CounterClockwise)
        .AddColorAttachment(kIdFormat)
        .AddDescriptorSetLayout(*toyLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4))
        .SetDebugName("first pass")
        .Build(Device())
        .MoveInto(first_);
}
//@@ step 16

// The first pass: the ids cleared to 0, which no triangle writes, every toy drawn into them, and the hand-over.
void Picker::RecordFirstPass(VkCommandBuffer cb) const
{
    Resources::TransitionImage(cb, ids_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
//@@ step 16 until 19
    // The ids are stored: the second pass reads them.
//@@ step 19
    // The ids are stored: the second pass and the read-back read them.
//@@ step 16
    const VkRenderingAttachmentInfo ids = Attachment(ids_->View(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                                                     VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE);
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = TargetScissor();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &ids;
    vkCmdBeginRendering(cb, &rendering);
//@@ step 18
    first_->Bind(cb);
    const VkViewport viewport = TargetViewport();
    const VkRect2D   scissor  = TargetScissor();
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &scissor);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, first_->Layout(), 0u, 1u, &toySet_, 0u, nullptr);
    vkCmdPushConstants(cb, first_->Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0u, sizeof(glm::mat4), &viewProjection_);
    vertices_->BindAsVertexBuffer(cb);
    indices_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);
    // Every toy in one call: twelve commands, 20 bytes apart.
    vkCmdDrawIndexedIndirect(cb, commands_->Handle(), 0u, drawCount_, kStride);
//@@ step 16
    vkCmdEndRendering(cb);
    // The hand-over: written as an attachment, read by the second pass.
    Resources::TransitionImage(cb, ids_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}
//@@ step 19

// The ids of the frame just submitted, read back; the one under the picked pixel is what the next frame shows.
Result<void> Picker::Pick(uint64_t frame)
{
    std::vector<std::byte> texels;
    if (auto read = Resources::ReadBack(Device(), Allocator(), SetupPool(), ids_->Handle(),
                                        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, TargetExtent(), sizeof(uint32_t))
                        .MoveInto(texels);
        !read)
        return read;
    // Rows of the target's width, four bytes a texel, the top row first.
    std::memcpy(&picked_, texels.data() + sizeof(uint32_t) * (size_t{pickY_} * TargetWidth() + pickX_), sizeof(picked_));
    if (picked_ == 0u)
        LogInfo() << LogCategory() << "frame " << frame << ": pixel (" << pickX_ << ", " << pickY_ << ") holds 0: nothing"
                  << End();
    else
        LogInfo() << LogCategory() << "frame " << frame << ": pixel (" << pickX_ << ", " << pickY_ << ") holds " << picked_
                  << ": toy " << ((picked_ - 1u) >> 16u) << ", triangle " << ((picked_ - 1u) & 0xffffu) << End();
    return Ok();
}
//@@ step 15

Result<void> Picker::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

//@@ step 16
    RecordFirstPass(cb);

//@@ step 16 until 19
    // The second pass: one triangle over the whole target, every pixel from its id.
//@@ step 19
    // The second pass: one triangle over the whole target, every pixel from its id and from what was picked.
//@@ step 15
    const VkImage target = frame.Target().Image();
//@@ step 15 until 16
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kWall, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 16
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    // Every pixel is written, so nothing the target held is kept.
    const VkRenderingAttachmentInfo colour = Attachment(frame.Target().View(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                                                        VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_STORE);
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
    show_->Bind(cb);
    frame.SetViewportAndScissor(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, show_->Layout(), 0u, 1u, &idSet_, 0u, nullptr);
//@@ step 19
    vkCmdPushConstants(cb, show_->Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(uint32_t), &picked_);
//@@ step 16
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 15

    vkEndCommandBuffer(cb);
//@@ step 15 until 19
    return frame.Submit(cb);
//@@ step 19
    if (auto submitted = frame.Submit(cb); !submitted)
        return submitted;
    // The frame is on its way: now its ids are read, for the next frame to show.
    return Pick(frame.Index());
//@@ step 15
}

} // namespace Apps
//@@ end
