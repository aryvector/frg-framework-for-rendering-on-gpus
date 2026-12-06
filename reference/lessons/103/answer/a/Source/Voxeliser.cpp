//@@ step 7
#include "Voxeliser.hpp"

#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 10
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 9
#include <Rasterizer/PrimitiveAssembly.hpp>
//@@ step 11
#include <Sync/Sync.hpp>
//@@ step 7

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{
//@@ step 9

namespace
{
//@@ step 10
constexpr uint32_t kCells    = 64u;    // the grid: 64 x 64 cells
constexpr uint32_t kCellSize = 8u;     // pixels a cell, on the target
//@@ step 9
constexpr double   kHalfWidth = 0.15;  // half a wire's width, in cells
//@@ step 10

/// What cells.vert and cells.frag are pushed: whether to emulate, and which wire this draw is (its byte of the count).
struct CellsPush
{
    uint32_t emulated;
    uint32_t wire;
};

/// One rendering of @p area: of @p view, or of no image at all when @p view is null (the cells pass writes only
/// through its shader's atomic adds).
void BeginRendering(VkCommandBuffer cb, VkImageView view, VkExtent2D area)
{
    VkRenderingAttachmentInfo attachment{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    attachment.imageView   = view;
    attachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    attachment.loadOp      = VK_ATTACHMENT_LOAD_OP_DONT_CARE;   // the show pass writes every pixel
    attachment.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = {{0, 0}, area};
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &attachment;
    vkCmdBeginRendering(cb, &rendering);
}

void SetViewport(VkCommandBuffer cb, VkExtent2D area)
{
    const VkViewport viewport{0.f, 0.f, static_cast<float>(area.width), static_cast<float>(area.height), 0.f, 1.f};
    const VkRect2D   scissor{{0, 0}, area};
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &scissor);
}
//@@ step 9
} // namespace
//@@ step 7

Voxeliser::Voxeliser() : App("Voxeliser", "Three thin wires on a grid of cells: every cell a wire touches, counted")
{
    AddChoiceOption<Mode>("conservative", "Who covers every cell a triangle touches: the GPU if it can, or the shaders",
                          {{"auto", Mode::Auto}, {"emulate", Mode::Emulate}}, mode_, "auto");
}
//@@ step 9

std::vector<glm::vec2> Voxeliser::MakeWire(const std::vector<glm::dvec2>& centre, bool rightFirst)
{
    std::vector<glm::vec2> strip;
    const size_t n = centre.size();
    for (size_t i = 0; i < n; ++i)
    {
        const glm::dvec2 before = centre[i == 0 ? 0 : i - 1];
        const glm::dvec2 after  = centre[i + 1 == n ? n - 1 : i + 1];
        const glm::dvec2 along  = after - before;
        const double     length = std::sqrt(along.x * along.x + along.y * along.y);
        const glm::dvec2 side{-along.y / length * kHalfWidth, along.x / length * kHalfWidth};
        const glm::vec2  left(centre[i] + side), right(centre[i] - side);
        strip.push_back(rightFirst ? right : left);
        strip.push_back(rightFirst ? left : right);
    }
    return strip;
}

std::array<std::vector<glm::vec2>, 3> Voxeliser::MakeWires()
{
    std::vector<glm::dvec2> red, green, blue;
    for (int k = 0; k < 29; ++k)
        red.push_back({4.0 + 2.0 * k, 20.0 + 10.0 * std::sin(0.2 * (4.0 + 2.0 * k))});
    for (int k = 0; k < 37; ++k)
    {
        const double angle = 2.0 * 3.141592653589793 * k / 36.0 + 0.3;
        green.push_back({34.0 + 16.0 * std::cos(angle), 38.0 + 16.0 * std::sin(angle)});
    }
    for (int t = 0; t < 19; ++t)
        blue.push_back({5.0 + 54.0 * t / 18.0, 59.0 - 52.0 * t / 18.0 + 3.0 * std::sin(1.1 * t)});
    return {MakeWire(red, false), MakeWire(green, true), MakeWire(blue, false)};
}
//@@ step 7

Result<void> Voxeliser::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] { return MakeDevice(); }},
//@@ step 9
        {"wires", [&] { return MakeWireBuffers(); }},
//@@ step 10
        {"cells", [&] { return MakeCells(); }},
        {"cells pipeline", [&] { return MakeCellsPipeline(); }},
//@@ step 11
        {"show pipeline", [&] { return MakeShowPipeline(); }},
//@@ step 12
        {"wire pipeline", [&] { return MakeWirePipeline(); }},
//@@ step 7
    });
}

Result<void> Voxeliser::MakeDevice()
{
    Devices::DeviceFeatureSet features;
    features.GraphicsOperations()
        .Require(&VkPhysicalDeviceFeatures::fragmentStoresAndAtomics)
        .OptionalExtension(VK_EXT_CONSERVATIVE_RASTERIZATION_EXTENSION_NAME);
    if (auto made = CreateDevice(std::move(features)); !made)
        return made;
    const bool offered = Features().IsExtensionEnabled(VK_EXT_CONSERVATIVE_RASTERIZATION_EXTENSION_NAME);
    gpuConservative_ = offered && mode_ == Mode::Auto;
    if (gpuConservative_)
    {
        VkPhysicalDeviceConservativeRasterizationPropertiesEXT conservative{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONSERVATIVE_RASTERIZATION_PROPERTIES_EXT};
        VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
        properties.pNext = &conservative;
        vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
        LogInfo() << LogCategory() << "conservative rasterization: the GPU's own (VK_EXT_conservative_rasterization), "
                  << "primitiveOverestimationSize " << conservative.primitiveOverestimationSize << End();
    }
    else
        LogInfo() << LogCategory() << "conservative rasterization: emulated ("
                  << (offered ? "--conservative emulate" : "VK_EXT_conservative_rasterization not offered") << ")"
                  << End();
    return Ok();
}
//@@ step 9

Result<void> Voxeliser::MakeWireBuffers()
{
    std::vector<glm::vec2> points, corners;
    const auto strips = MakeWires();
    for (size_t w = 0; w < strips.size(); ++w)
    {
        const auto& strip = strips[w];
        const uint32_t n = static_cast<uint32_t>(strip.size());
        wires_[w].firstPoint    = static_cast<uint32_t>(points.size());
        wires_[w].pointCount    = n;
        wires_[w].firstTriangle = static_cast<uint32_t>(corners.size() / 3u);
        wires_[w].triangleCount = Rasterizer::PrimitiveCount(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n);
        points.insert(points.end(), strip.begin(), strip.end());
        // The strip's triangles, each as the GPU's input assembly would make it (Lesson 22): three corners apiece.
        for (uint32_t t = 0; t < wires_[w].triangleCount; ++t)
            for (const uint32_t v : Rasterizer::PrimitiveVertices(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP, n, t))
                corners.push_back(strip[v]);
    }
    LogInfo() << LogCategory() << "the wires: " << points.size() << " points, " << corners.size() / 3u << " triangles"
              << End();
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const glm::vec2>(points),
                                          VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "points")
                        .MoveInto(points_);
        !made)
        return made;
    return Resources::HostBuffer(Device(), Allocator(), std::span<const glm::vec2>(corners),
                                 VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "triangles")
        .MoveInto(triangles_);
}
//@@ step 10

Result<void> Voxeliser::MakeCells()
{
    if (TargetWidth() < kCells * kCellSize || TargetHeight() < kCells * kCellSize)
        return Failed(ErrorCode::InvalidArgument, "the grid is 512 x 512: the target must be at least that");
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(kCells, kCells)
                        .SetFormat(VK_FORMAT_R32_UINT)
                        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
                        .SetDebugName("cells")
                        .Build(Device(), Allocator())
                        .MoveInto(cells_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_VERTEX_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, cells_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteBuffer(1, triangles_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Voxeliser::MakeCellsPipeline()
{
    Pipelines::GraphicsPipelineBuilder builder;
    builder.AddShader(ShaderPath("Shaders/cells.vert"))
        .AddShader(ShaderPath("Shaders/cells.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .AddColorAttachment(VK_FORMAT_UNDEFINED)   // the rendering gives it no image
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(CellsPush));
    // The GPU's own mode: one structure on the rasterization state's chain. It must outlive Build.
    VkPipelineRasterizationConservativeStateCreateInfoEXT conservative{
        VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_CONSERVATIVE_STATE_CREATE_INFO_EXT};
    conservative.conservativeRasterizationMode    = VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT;
    conservative.extraPrimitiveOverestimationSize = 0.f;
    if (gpuConservative_)
    {
        VkPipelineRasterizationStateCreateInfo state = builder.Desc().rasterization;
        state.pNext = &conservative;
        builder.SetRasterizationState(state);
    }
    return builder.Build(Device()).MoveInto(cellsPipeline_);
}
//@@ step 11

Result<void> Voxeliser::MakeShowPipeline()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/show.vert"))
        .AddShader(ShaderPath("Shaders/show.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .AddColorAttachment(TargetFormat())
        .AddDescriptorSetLayout(*setLayout_)
        .Build(Device())
        .MoveInto(showPipeline_);
}
//@@ step 12

Result<void> Voxeliser::MakeWirePipeline()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/wire.vert"))
        .AddShader(ShaderPath("Shaders/wire.frag"))
        .AddVertexBinding(0u, sizeof(glm::vec2))
        .AddVertexAttribute(0u, 0u, VK_FORMAT_R32G32_SFLOAT, 0u)
        .SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP)
        .SetCullMode(Pipelines::CullMode::None)
        .AddColorAttachment(TargetFormat(), Pipelines::BlendMode::AlphaBlend)
        .Build(Device())
        .MoveInto(wirePipeline_);
}
//@@ step 7

Result<void> Voxeliser::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 10

    // Every count starts at 0, every frame: the atomic adds only add.
    const VkImage cells = cells_->Handle();
    Resources::TransitionImage(cb, cells, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue zero{};
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, cells, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &zero, 1u, &all);
    Resources::TransitionImage(cb, cells, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               VK_IMAGE_LAYOUT_GENERAL);

    // The cells pass: a rendering of 64 x 64 pixels, one a cell, with no image: the shader's adds are its output.
    BeginRendering(cb, VK_NULL_HANDLE, {kCells, kCells});
    cellsPipeline_->Bind(cb);
    SetViewport(cb, {kCells, kCells});
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, cellsPipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    for (uint32_t w = 0; w < 3u; ++w)
    {
        const CellsPush push{gpuConservative_ ? 0u : 1u, w};
        vkCmdPushConstants(cb, cellsPipeline_->Layout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u,
                           sizeof(push), &push);
        vkCmdDraw(cb, 3u * wires_[w].triangleCount, 1u, 3u * wires_[w].firstTriangle, 0u);
    }
    vkCmdEndRendering(cb);
//@@ step 11

    // The counts, finished, before the show pass reads them.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
//@@ step 7 until 11

    // Until the cells are shown (Step 11): the target cleared to the background, then left where the framework reads it.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue background{{0.055f, 0.063f, 0.090f, 1.f}};
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &background, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 11

    // The show pass: the cells, 8 x 8 pixels each, then the wires themselves over them.
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    BeginRendering(cb, frame.Target().View(), TargetExtent());
    showPipeline_->Bind(cb);
    frame.SetViewportAndScissor(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, showPipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
//@@ step 12
    wirePipeline_->Bind(cb);
    SetViewport(cb, {kCells * kCellSize, kCells * kCellSize});
    points_->BindAsVertexBuffer(cb, 0u);
    for (const WireRange& wire : wires_)
        vkCmdDraw(cb, wire.pointCount, 1u, wire.firstPoint, 0u);
//@@ step 11
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 7

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
