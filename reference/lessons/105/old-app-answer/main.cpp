//@@ step 7
// Reference app — Lesson 105, coverage and sample masks. Follows apps/lesson105/README.md against the engine's API:
// layers.bin drawn at four samples a pixel into a 64 x 64 colour image with a depth image of four samples, shader.frag
// keeping some of the foliage's samples with gl_SampleMask, the colour resolved by averaging into a single-sample image
// when the rendering ends; that image read back and written to --out.
#include <Core/Arguments.hpp>
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Rasterizer/Multisample.hpp>
#include "../common/WritePng.hpp"

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson105)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }
} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson105", "Coverage and sample masks")
        .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t W = 64, H = 64;
    constexpr VkSampleCountFlagBits kSamples = VK_SAMPLE_COUNT_4_BIT;

    // layers.bin, Lesson 95's format: two counts, the positions, the indices.
    std::ifstream mf(folder / "layers.bin", std::ios::binary);
    uint32_t counts[2] = {0, 0};
    mf.read(reinterpret_cast<char*>(counts), 8);
    std::vector<float> positions(size_t(counts[0]) * 3);
    std::vector<uint32_t> indices(size_t(counts[1]) * 3);
    mf.read(reinterpret_cast<char*>(positions.data()), std::streamsize(positions.size() * 4));
    mf.read(reinterpret_cast<char*>(indices.data()), std::streamsize(indices.size() * 4));
    if (!mf) Fail("Could not read layers.bin");

    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson105").SetValidation(true).Build(), "Creating the instance");
    // shader.frag reads gl_PrimitiveID, which compiles to OpCapability Geometry (Lesson 95): the geometryShader feature.
    VkPhysicalDeviceFeatures2 core{};
    core.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    core.features.geometryShader = VK_TRUE;
    auto device = Take(FRG::Devices::DeviceBuilder().SetPresentRequired(false).AddExtensionStruct(&core).Build(instance), "Creating the device");
    auto allocator = Take(FRG::GpuMemory::MemoryAllocator::Create(device), "Creating the allocator");
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device.GraphicsQueue().FamilyIndex();
    auto pool = Take(FRG::Commands::CommandPool::Create(device, pd), "Creating the command pool");

    // Four samples for both attachments, asked for first (Lesson 45); and the resolve checked against its rules.
    const VkFormat formats[2] = {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_D32_SFLOAT};
    if (Take(FRG::Rasterizer::ChooseSampleCount(device.PhysicalHandle(), formats, kSamples), "Asking for four samples") != kSamples)
        Fail("This device cannot draw both attachments with four samples");
    FRG::Rasterizer::ResolveDesc resolve;
    resolve.format = resolve.resolveFormat = VK_FORMAT_R8G8B8A8_UNORM;
    resolve.samples = kSamples;
    resolve.mode = VK_RESOLVE_MODE_AVERAGE_BIT;
    for (const std::string& problem : FRG::Rasterizer::ResolveProblems(resolve, FRG::Rasterizer::ReadMultisampleLimits(device.PhysicalHandle()))) Fail(problem.c_str());

    auto buffer = [&](const void* data, VkDeviceSize size, VkBufferUsageFlags usage, FRG::GpuMemory::MemoryUsage memory) {
        auto b = Take(FRG::Resources::BufferBuilder().SetSize(size).AddUsage(usage).SetMemory(memory).Build(device, allocator), "Creating a buffer");
        if (data) std::memcpy(b.MappedData(), data, size_t(size));
        return b;
    };
    auto vertexBuffer = buffer(positions.data(), positions.size() * 4, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, FRG::GpuMemory::MemoryUsage::HostVisible);
    auto indexBuffer = buffer(indices.data(), indices.size() * 4, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, FRG::GpuMemory::MemoryUsage::HostVisible);
    auto readback = buffer(nullptr, W * H * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, FRG::GpuMemory::MemoryUsage::HostCached);

    // The four-sample colour and depth; the single-sample image the colour is resolved into.
    auto colour = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_R8G8B8A8_UNORM).SetSamples(kSamples)
                           .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT).Build(device, allocator), "Creating the colour image");
    auto depth = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_D32_SFLOAT).SetAspect(VK_IMAGE_ASPECT_DEPTH_BIT).SetSamples(kSamples)
                          .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT).Build(device, allocator), "Creating the depth image");
    auto resolved = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                             .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(device, allocator), "Creating the resolved image");

    auto pipeline = Take(FRG::Pipelines::GraphicsPipelineBuilder().AddShader(folder / "layers.vert").AddShader(folder / "shader.frag")
                             .AddVertexBinding(0, 12).AddVertexAttribute(0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0).SetCullMode(FRG::Pipelines::CullMode::None)
                             .SetDepthTest(true, VK_COMPARE_OP_LESS).SetDepthWrite(true).SetDepthFormat(VK_FORMAT_D32_SFLOAT)
                             .SetSampleCount(kSamples).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(device), "Building the pipeline");

    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        FRG::Resources::TransitionImage(cb, colour.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        FRG::Resources::TransitionImage(cb, resolved.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        FRG::Resources::TransitionImage(cb, depth.Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
        // The colour cleared, drawn, and resolved into the single-sample image when the rendering ends (Lesson 45).
        const VkRenderingAttachmentInfo ca = FRG::Rasterizer::MakeResolvingColorAttachment(colour.View(), resolved.View(), VkClearColorValue{{0.0f, 0.0f, 0.0f, 1.0f}});
        VkRenderingAttachmentInfo da{};
        da.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        da.imageView = depth.View();
        da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        da.clearValue.depthStencil = {1.0f, 0};
        VkRenderingInfo ri{};
        ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
        ri.renderArea = {{0, 0}, {W, H}};
        ri.layerCount = 1;
        ri.colorAttachmentCount = 1;
        ri.pColorAttachments = &ca;
        ri.pDepthAttachment = &da;
        vkCmdBeginRendering(cb, &ri);
        const VkViewport vp{0, 0, float(W), float(H), 0, 1};
        const VkRect2D sc{{0, 0}, {W, H}};
        pipeline.Bind(cb);
        vkCmdSetViewport(cb, 0, 1, &vp);
        vkCmdSetScissor(cb, 0, 1, &sc);
        const VkDeviceSize zero = 0;
        const VkBuffer vb = vertexBuffer.Handle();
        vkCmdBindVertexBuffers(cb, 0, 1, &vb, &zero);
        vkCmdBindIndexBuffer(cb, indexBuffer.Handle(), 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cb, uint32_t(indices.size()), 1, 0, 0, 0);   // the foliage first, then the plane behind it
        vkCmdEndRendering(cb);
        FRG::Resources::TransitionImage(cb, resolved.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy c{};
        c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        c.imageExtent = {W, H, 1};
        vkCmdCopyImageToBuffer(cb, resolved.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &c);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    })) Fail("Rendering failed");
    if (!readback.Invalidate()) Fail("Reading the image back failed");

    const auto* bytes = static_cast<const uint8_t*>(readback.MappedData());
    if (!frgapp::WritePng(out, std::vector<uint8_t>(bytes, bytes + size_t(W) * H * 4), W, H)) Fail("Could not write the image");
    return 0;
}
//@@ end
