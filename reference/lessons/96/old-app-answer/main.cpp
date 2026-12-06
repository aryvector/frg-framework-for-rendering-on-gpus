//@@ step 7
// Reference app — Lesson 96, deferred texturing. Follows apps/lesson96/README.md, against the engine's API: a visibility buffer
// drawn with vis.vert and vis.frag, then a full-screen resolve (fullscreen.vert, shader.frag) that textures the floor with textureGrad.
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <FrameGraph/RenderTargets.hpp>
#include <Core/Arguments.hpp>
#include <Resources/Sampler.hpp>
#include "../common/ReadPng.hpp"
#include "../common/WritePng.hpp"

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <optional>
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson96)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }
// A barrier over some mip levels, for the mip chain: TransitionImage moves every level at once.
void LevelBarrier(VkCommandBuffer cb, VkImage image, uint32_t base, uint32_t count, VkImageLayout from, VkImageLayout to,
                  VkAccessFlags src, VkAccessFlags dst, VkPipelineStageFlags srcStage, VkPipelineStageFlags dstStage) {
    VkImageMemoryBarrier b{}; b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER; b.srcAccessMask = src; b.dstAccessMask = dst;
    b.oldLayout = from; b.newLayout = to; b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; b.image = image;
    b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, base, count, 0, 1};
    vkCmdPipelineBarrier(cb, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &b);
}
} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson96", "Deferred texturing")
        .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t W = 256, H = 192;

    // The given files: tiles.bin, as Lesson 95's floor.bin (two uint32_t counts, the positions, the indices); the checker.
    std::ifstream mf(folder / "tiles.bin", std::ios::binary);
    uint32_t counts[2] = {0, 0}; mf.read(reinterpret_cast<char*>(counts), 8);
    std::vector<float> positions(size_t(counts[0]) * 3); std::vector<uint32_t> indices(size_t(counts[1]) * 3);
    mf.read(reinterpret_cast<char*>(positions.data()), std::streamsize(positions.size() * 4));
    mf.read(reinterpret_cast<char*>(indices.data()), std::streamsize(indices.size() * 4));
    if (!mf) Fail("Could not read tiles.bin");
    std::vector<float> positions4; for (size_t i = 0; i < counts[0]; ++i) positions4.insert(positions4.end(), {positions[i * 3], positions[i * 3 + 1], positions[i * 3 + 2], 1.0f});
    frgapp::Picture checker;
    if (!frgapp::ReadPng(folder / "checker.png", checker)) Fail("Could not read checker.png");

    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson96").SetValidation(true).Build(), "Creating the instance");
    // Lesson 95: vis.frag reads gl_PrimitiveID, which compiles to OpCapability Geometry — the geometryShader feature.
    VkPhysicalDeviceFeatures2 core{}; core.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2; core.features.geometryShader = VK_TRUE;
    auto device = Take(FRG::Devices::DeviceBuilder().SetPresentRequired(false).AddExtensionStruct(&core).Build(instance), "Creating the device");
    auto allocator = Take(FRG::GpuMemory::MemoryAllocator::Create(device), "Creating the allocator");
    FRG::Commands::CommandPoolDesc pd; pd.queueFamily = device.GraphicsQueue().FamilyIndex();
    auto pool = Take(FRG::Commands::CommandPool::Create(device, pd), "Creating the command pool");
    auto hostBuffer = [&](const void* data, VkDeviceSize size, VkBufferUsageFlags usage) {
        auto b = Take(FRG::Resources::BufferBuilder().SetSize(size).AddUsage(usage).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(device, allocator), "Creating a buffer");
        if (data) std::memcpy(b.MappedData(), data, size_t(size));
        return b;
    };
    auto vertexBuffer = hostBuffer(positions.data(), positions.size() * 4, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    auto indexBuffer = hostBuffer(indices.data(), indices.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    auto positionBuffer = hostBuffer(positions4.data(), positions4.size() * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
    auto staging = hostBuffer(checker.rgba.data(), checker.rgba.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
    auto readback = hostBuffer(nullptr, W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT);

    // The checker with its full mip chain; the id target; the frame. The tiles never overlap: no depth test (Lesson 95).
    auto texture = Take(FRG::Resources::ImageBuilder().SetExtent(checker.width, checker.height).SetFormat(VK_FORMAT_R8G8B8A8_UNORM).SetFullMipChain()
                            .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(device, allocator), "Creating the texture");
    const uint32_t levels = uint32_t(std::floor(std::log2(double(std::max(checker.width, checker.height))))) + 1u;
    // The id target, made with every use the frame has for it (Lesson 94), as in Lesson 95.
    const std::vector<FRG::FrameGraph::TargetUse> uses = {FRG::FrameGraph::TargetUse::ColourWrite, FRG::FrameGraph::TargetUse::Sampled};
    for (const std::string& problem : FRG::FrameGraph::ValidateUses(uses)) Fail(problem.c_str());
    auto ids = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_R32_UINT).AddUsage(FRG::FrameGraph::RequiredUsage(uses)).Build(device, allocator),
                    "Creating the id target");
    auto frame = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_R8G8B8A8_UNORM).AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
                          .Build(device, allocator), "Creating the frame");
    // Samplers: the ids read texel by texel; the checker linear, between texels and between mip levels, repeating.
    auto idSampler = Take(FRG::Resources::SamplerBuilder().SetFilter(FRG::Resources::Filter::Nearest).SetMipmapMode(FRG::Resources::MipmapMode::Nearest).Build(device), "Creating the id sampler");   // integer: nothing linear
    auto texSampler = Take(FRG::Resources::SamplerBuilder().SetFilter(FRG::Resources::Filter::Linear).SetMipmapMode(FRG::Resources::MipmapMode::Linear).SetAddressMode(FRG::Resources::AddressMode::Repeat)
                               .SetLodRange(0.0f, float(levels)).Build(device), "Creating the texture sampler");

    auto layout = Take(FRG::Descriptors::DescriptorSetLayoutBuilder().AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
                           .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_FRAGMENT_BIT).AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_FRAGMENT_BIT)
                           .AddBinding(3, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT).Build(device), "Creating the layout");
    auto sets = Take(FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2)
                         .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2).Build(device), "Creating the descriptor allocator");
    const VkDescriptorSet set = Take(sets.Allocate(layout), "Allocating the set");
    FRG::Descriptors::DescriptorWriter()
        .WriteImage(0, ids.View(), idSampler.Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
        .WriteBuffer(1, positionBuffer.Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(2, indexBuffer.Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteImage(3, texture.View(), texSampler.Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
        .Update(device, set);

    auto visibility = Take(FRG::Pipelines::GraphicsPipelineBuilder().AddShader(folder / "vis.vert").AddShader(folder / "vis.frag")
                               .AddVertexBinding(0, 12).AddVertexAttribute(0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0).SetCullMode(FRG::Pipelines::CullMode::None)
                               .AddColorAttachment(VK_FORMAT_R32_UINT).Build(device), "Building the visibility pipeline");
    auto resolve = Take(FRG::Pipelines::GraphicsPipelineBuilder().AddShader(folder / "fullscreen.vert").AddShader(folder / "shader.frag").SetCullMode(FRG::Pipelines::CullMode::None)
                            .AddDescriptorSetLayout(layout).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(device), "Building the resolve pipeline");

    // The texture and its mip chain, each level blitted from the one before.
    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        LevelBarrier(cb, texture.Handle(), 0, levels, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT,
                     VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
        VkBufferImageCopy c{}; c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; c.imageExtent = {checker.width, checker.height, 1};
        vkCmdCopyBufferToImage(cb, staging.Handle(), texture.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
        int32_t w = int32_t(checker.width), h = int32_t(checker.height);
        for (uint32_t level = 1; level < levels; ++level) {
            LevelBarrier(cb, texture.Handle(), level - 1, 1, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                         VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
            VkImageBlit b{}; b.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level - 1, 0, 1}; b.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level, 0, 1};
            b.srcOffsets[1] = {w, h, 1}; b.dstOffsets[1] = {w > 1 ? w / 2 : 1, h > 1 ? h / 2 : 1, 1};
            vkCmdBlitImage(cb, texture.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, texture.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_LINEAR);
            w = w > 1 ? w / 2 : 1; h = h > 1 ? h / 2 : 1;
        }
        LevelBarrier(cb, texture.Handle(), 0, levels - 1, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                     VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
        LevelBarrier(cb, texture.Handle(), levels - 1, 1, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                     VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    })) Fail("Uploading the texture failed");

    // The two passes, then the frame copied out.
    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        const VkViewport vp{0, 0, float(W), float(H), 0, 1}; const VkRect2D sc{{0, 0}, {W, H}};
        FRG::Resources::TransitionImage(cb, ids.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo ia{}; ia.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; ia.imageView = ids.View(); ia.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ia.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ia.storeOp = VK_ATTACHMENT_STORE_OP_STORE; ia.clearValue.color.uint32[0] = 0u;      // zero: no triangle
        VkRenderingInfo ri{}; ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = sc; ri.layerCount = 1; ri.colorAttachmentCount = 1; ri.pColorAttachments = &ia;
        vkCmdBeginRendering(cb, &ri);
        visibility.Bind(cb); vkCmdSetViewport(cb, 0, 1, &vp); vkCmdSetScissor(cb, 0, 1, &sc);
        const VkDeviceSize zero = 0; const VkBuffer vb = vertexBuffer.Handle();
        vkCmdBindVertexBuffers(cb, 0, 1, &vb, &zero); vkCmdBindIndexBuffer(cb, indexBuffer.Handle(), 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cb, uint32_t(indices.size()), 1, 0, 0, 0);
        vkCmdEndRendering(cb);
        FRG::Resources::TransitionImage(cb, ids.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        FRG::Resources::TransitionImage(cb, frame.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo fa{}; fa.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; fa.imageView = frame.View(); fa.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        fa.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE; fa.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo ri2{}; ri2.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri2.renderArea = sc; ri2.layerCount = 1; ri2.colorAttachmentCount = 1; ri2.pColorAttachments = &fa;
        vkCmdBeginRendering(cb, &ri2);
        resolve.Bind(cb); vkCmdSetViewport(cb, 0, 1, &vp); vkCmdSetScissor(cb, 0, 1, &sc);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, resolve.Layout(), 0, 1, &set, 0, nullptr);
        vkCmdDraw(cb, 3, 1, 0, 0);
        vkCmdEndRendering(cb);
        FRG::Resources::TransitionImage(cb, frame.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy c{}; c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; c.imageExtent = {W, H, 1};
        vkCmdCopyImageToBuffer(cb, frame.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &c);
        VkMemoryBarrier mb{}; mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER; mb.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
    })) Fail("Rendering the frame failed");

    const auto* bytes = static_cast<const uint8_t*>(readback.MappedData());
    if (!frgapp::WritePng(out, std::vector<uint8_t>(bytes, bytes + size_t(W) * H * 4), W, H)) Fail("Could not write the image");
    return 0;
}
//@@ end
