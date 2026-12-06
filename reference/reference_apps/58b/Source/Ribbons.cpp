#include "Ribbons.hpp"

#include <Common/Colour.hpp>
#include <Common/CpuRandom.hpp>
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Sync/Sync.hpp>

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr uint32_t kBands   = 64u;            // ribbons, stacked: one invocation each, one group a column
constexpr uint32_t kEdges   = kBands + 1u;    // a column's vertices: the bottom of each band, and the top of the last
constexpr uint32_t kColumns = 121u;           // samples along the chart, 4 pixels apart at 512 wide
constexpr uint32_t kBackground = 0x12141Cu;
} // namespace

Ribbons::Ribbons() : App("Ribbons", "A stacked ribbon chart: running totals by subgroup operations, drawn indexed")
{
    AddOption("seed", "The random seed of the bar heights", seed_);
}

Result<void> Ribbons::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations();
             return CreateDevice(std::move(features));
         }},
        {"subgroups", [&] { return CheckSubgroups(); }},
        {"heights", [&] { return MakeHeights(); }},
        {"geometry", [&] { return MakeGeometry(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipelines", [&] { return MakePipelines(); }},
    });
}

Result<void> Ribbons::CheckSubgroups()
{
    // What the scan needs of the GPU's subgroups: arithmetic in compute shaders, and no subgroup wider than a group,
    // so that every subgroup is full and the bands can be numbered by subgroup (Vulkan's promise for full subgroups).
    VkPhysicalDeviceVulkan13Properties v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_PROPERTIES};
    VkPhysicalDeviceSubgroupProperties subgroups{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES, &v13};
    VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &subgroups};
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
    if ((subgroups.supportedOperations & VK_SUBGROUP_FEATURE_ARITHMETIC_BIT) == 0u ||
        (subgroups.supportedStages & VK_SHADER_STAGE_COMPUTE_BIT) == 0u)
        return Failed(ErrorCode::NotSupported, "this GPU has no subgroup arithmetic in compute shaders");
    if (v13.maxSubgroupSize > kBands)
        return Failed(ErrorCode::NotSupported, "this GPU's subgroups can be " + std::to_string(v13.maxSubgroupSize) +
                                                   " wide, more than a group of " + std::to_string(kBands));
    LogInfo() << LogCategory() << "subgroups of " << subgroups.subgroupSize << ": " << kBands / subgroups.subgroupSize
              << " a column" << End();
    return Ok();
}

Result<void> Ribbons::MakeHeights()
{
    // Each band starts at a height from 1 to 11 and wanders by -1, 0 or +1 from column to column, staying within 1 to 11.
    Common::CpuRandom random(seed_);
    heights_.assign(kColumns * kBands, 0u);
    for (uint32_t band = 0; band < kBands; ++band)
    {
        uint32_t h = 1u + random.Below(11u);
        for (uint32_t column = 0; column < kColumns; ++column)
        {
            if (column > 0u)
                h = std::clamp(h + random.Below(3u), 2u, 12u) - 1u;   // h - 1, h or h + 1, kept within 1 to 11
            heights_[column * kBands + band] = h;
        }
    }
    uint32_t tallest = 0u;
    for (uint32_t column = 0; column < kColumns; ++column)
    {
        uint32_t total = 0u;
        for (uint32_t band = 0; band < kBands; ++band)
            total += heights_[column * kBands + band];
        tallest = std::max(tallest, total);
    }
    LogInfo() << LogCategory() << "the tallest column: " << tallest << " pixels" << End();
    return Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(heights_),
                                 VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "heights")
        .MoveInto(heightBuffer_);
}

Result<void> Ribbons::MakeGeometry()
{
    // The vertices: one a band's lower edge in each column, and the top; written by the scan each frame. They start
    // as zeros, the middle of the target: a vertex the scan forgets is drawn there, where it shows.
    const std::vector<float> zeros(kColumns * kEdges * 2u, 0.f);
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const float>(zeros),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "vertices")
                        .MoveInto(vertices_);
        !made)
        return made;
    // The indices: between columns c and c + 1, band k is a quad of two triangles. Each triangle's first vertex is on
    // the band's lower edge, k: the provoking vertex, whose colour a flat output takes.
    indices_.clear();
    for (uint32_t column = 0; column + 1u < kColumns; ++column)
        for (uint32_t band = 0; band < kBands; ++band)
        {
            const uint16_t b0 = static_cast<uint16_t>(column * kEdges + band), t0 = static_cast<uint16_t>(b0 + 1u);
            const uint16_t b1 = static_cast<uint16_t>(b0 + kEdges), t1 = static_cast<uint16_t>(b1 + 1u);
            indices_.insert(indices_.end(), {b0, b1, t0, b1, t1, t0});
        }
    return Resources::HostBuffer(Device(), Allocator(), std::span<const uint16_t>(indices_),
                                 VK_BUFFER_USAGE_INDEX_BUFFER_BIT, "indices")
        .MoveInto(indexBuffer_);
}

Result<void> Ribbons::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, heightBuffer_->Handle(), 0, heightBuffer_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(1, vertices_->Handle(), 0, vertices_->Size(), VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Ribbons::MakePipelines()
{
    if (auto made = Pipelines::ComputePipelineBuilder()
                        .SetShader(ShaderPath("Shaders/ribbons.comp"))
                        .AddDescriptorSetLayout(*setLayout_)
                        .Build(Device())
                        .MoveInto(scan_);
        !made)
        return made;
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/ribbons.vert"))
        .AddShader(ShaderPath("Shaders/ribbons.frag"))
        .AddVertexBinding(0, 2u * sizeof(float))
        .AddVertexAttribute(0, 0, VK_FORMAT_R32G32_SFLOAT, 0)
        .SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)
        .SetCullMode(Pipelines::CullMode::None)
        .AddColorAttachment(TargetFormat())
        .Build(Device())
        .MoveInto(draw_);
}

Result<void> Ribbons::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

    // The scan: one group a column, one invocation a band; it writes every vertex.
    scan_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, scan_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdDispatch(cb, kColumns, 1u, 1u);
    // The draw reads those vertices as vertex attributes.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT, VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT);

    // The chart: the target cleared to the background, then every ribbon in one indexed draw.
    const TargetImage& target = frame.Target();
    Resources::TransitionImage(cb, target.Image(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    colour.imageView   = target.View();
    colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colour.loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    colour.clearValue  = Common::Colour::FromHex(kBackground).AsClearValue();
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = target.Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
    frame.SetViewportAndScissor(cb);
    draw_->Bind(cb);
    vertices_->BindAsVertexBuffer(cb, 0u);
    indexBuffer_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT16);
    vkCmdDrawIndexed(cb, static_cast<uint32_t>(indices_.size()), 1u, 0u, 0, 0u);
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target.Image(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               target.FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
