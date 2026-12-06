//@@ step 7
// Reference app — Lesson 97, bandwidth compared with a G-buffer. Follows apps/lesson97/README.md against the engine's
// API: b2f.bin through a G-buffer's two passes into the left half of a 256 x 128 image and through a visibility
// buffer's into the right half, written to --out; then the fragment counts of both orders, the bytes they make, and the
// distinct triangles in each 8 x 8 block, printed.
#include <Core/Arguments.hpp>
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Profiling/Queries.hpp>
#include <FrameGraph/RenderTargets.hpp>
#include <Resources/Sampler.hpp>
//@@ step 8
#include "../common/WritePng.hpp"
//@@ step 7

//@@ step 8
#include <cstdio>
//@@ step 7
#include <cstdlib>
#include <cstring>
#include <filesystem>
//@@ step 8
#include <fstream>
#include <set>
//@@ step 7
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson97)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }
//@@ step 8
struct Mesh { std::vector<float> positions; std::vector<uint32_t> indices; };
Mesh Read(const std::filesystem::path& path) {   // Lesson 95's format: two counts, the positions, the indices
    Mesh m;
    std::ifstream f(path, std::ios::binary);
    uint32_t counts[2] = {0, 0};
    f.read(reinterpret_cast<char*>(counts), 8);
    m.positions.resize(size_t(counts[0]) * 3);
    m.indices.resize(size_t(counts[1]) * 3);
    f.read(reinterpret_cast<char*>(m.positions.data()), std::streamsize(m.positions.size() * 4));
    f.read(reinterpret_cast<char*>(m.indices.data()), std::streamsize(m.indices.size() * 4));
    if (!f) Fail("Could not read a mesh");
    return m;
}
Mesh Grid() {   // 64 x 64 quads over -0.9 to 0.9 at depth 0.5: the dense scene
    Mesh m;
    for (uint32_t y = 0; y <= 64; ++y)
        for (uint32_t x = 0; x <= 64; ++x) m.positions.insert(m.positions.end(), {-0.9f + 1.8f * x / 64.0f, -0.9f + 1.8f * y / 64.0f, 0.5f});
    for (uint32_t y = 0; y < 64; ++y)
        for (uint32_t x = 0; x < 64; ++x) {
            const uint32_t a = y * 65 + x, b = a + 1, c = a + 65, d = c + 1;
            m.indices.insert(m.indices.end(), {a, c, b, b, c, d});
        }
    return m;
}
//@@ step 7
} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson97", "Bandwidth compared with a G-buffer")
        .AddOption("out", "Where to write the image", std::filesystem::path("frame.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t W = 256, H = 128;

    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson97").SetValidation(true).Build(), "Creating the instance");
    // vis.frag and gbuffer.frag read gl_PrimitiveID (Lesson 95); the counts need the statistics queries (Lesson 81).
    VkPhysicalDeviceFeatures2 core{};
    core.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    core.features.geometryShader = VK_TRUE;
    core.features.pipelineStatisticsQuery = VK_TRUE;
    auto device = Take(FRG::Devices::DeviceBuilder().SetPresentRequired(false).AddExtensionStruct(&core).Build(instance), "Creating the device");
    auto allocator = Take(FRG::GpuMemory::MemoryAllocator::Create(device), "Creating the allocator");
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device.GraphicsQueue().FamilyIndex();
    auto pool = Take(FRG::Commands::CommandPool::Create(device, pd), "Creating the command pool");

    // The targets, each made with every use it has (Lesson 94): drawn into, then read by the second pass.
    const std::vector<FRG::FrameGraph::TargetUse> uses = {FRG::FrameGraph::TargetUse::ColourWrite, FRG::FrameGraph::TargetUse::Sampled};
    for (const std::string& problem : FRG::FrameGraph::ValidateUses(uses)) Fail(problem.c_str());
    auto target = [&](VkFormat format, VkImageUsageFlags extra, const char* what) {
        return Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(format).AddUsage(FRG::FrameGraph::RequiredUsage(uses) | extra).Build(device, allocator), what);
    };
    auto albedo = target(VK_FORMAT_R8G8B8A8_UNORM, 0, "Creating the albedo target");                       // 4 bytes a pixel
    auto normal = target(VK_FORMAT_R16G16B16A16_SFLOAT, 0, "Creating the normal target");                  // 8 bytes a pixel
    auto ids = target(VK_FORMAT_R32_UINT, VK_IMAGE_USAGE_TRANSFER_SRC_BIT, "Creating the id target");      // 4 bytes a pixel
    auto depth = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_D32_SFLOAT).SetAspect(VK_IMAGE_ASPECT_DEPTH_BIT)
                          .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT).Build(device, allocator), "Creating the depth image");
    auto frame = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                          .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(device, allocator), "Creating the frame");
    auto sampler = Take(FRG::Resources::SamplerBuilder().SetFilter(FRG::Resources::Filter::Nearest).SetMipmapMode(FRG::Resources::MipmapMode::Nearest).Build(device), "Creating the sampler");
    auto readback = Take(FRG::Resources::BufferBuilder().SetSize(W * H * 4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible)
                             .Build(device, allocator), "Creating the readback");
    auto idReadback = Take(FRG::Resources::BufferBuilder().SetSize(W * H * 4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible)
                               .Build(device, allocator), "Creating the id readback");

    // Set 0 of the lighting pass: albedo and normal; of the resolve: the ids.
    auto lightLayout = Take(FRG::Descriptors::DescriptorSetLayoutBuilder().AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
                                .AddBinding(1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT).Build(device), "Creating a layout");
    auto resolveLayout = Take(FRG::Descriptors::DescriptorSetLayoutBuilder().AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
                                  .Build(device), "Creating a layout");
    auto sets = Take(FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(2).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2).Build(device),
                     "Creating the descriptor allocator");
    const VkDescriptorSet lightSet = Take(sets.Allocate(lightLayout), "Allocating a set");
    const VkDescriptorSet resolveSet = Take(sets.Allocate(resolveLayout), "Allocating a set");
    FRG::Descriptors::DescriptorWriter()
        .WriteImage(0, albedo.View(), sampler.Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
        .WriteImage(1, normal.View(), sampler.Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
        .Update(device, lightSet);
    FRG::Descriptors::DescriptorWriter()
        .WriteImage(0, ids.View(), sampler.Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
        .Update(device, resolveSet);

    auto geometry = [&](const char* frag, std::vector<VkFormat> formats, const char* what) {
        FRG::Pipelines::GraphicsPipelineBuilder b;
        b.AddShader(folder / "layers.vert").AddShader(folder / frag).AddVertexBinding(0, 12).AddVertexAttribute(0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0)
            .SetCullMode(FRG::Pipelines::CullMode::None).SetDepthTest(true, VK_COMPARE_OP_LESS).SetDepthWrite(true).SetDepthFormat(VK_FORMAT_D32_SFLOAT);
        for (VkFormat f : formats) b.AddColorAttachment(f);
        return Take(b.Build(device), what);
    };
    auto gGeometry = geometry("gbuffer.frag", {VK_FORMAT_R8G8B8A8_UNORM, VK_FORMAT_R16G16B16A16_SFLOAT}, "Building the G-buffer's first pass");
    auto vGeometry = geometry("vis.frag", {VK_FORMAT_R32_UINT}, "Building the visibility buffer's first pass");
    auto gLight = Take(FRG::Pipelines::GraphicsPipelineBuilder().AddShader(folder / "fullscreen.vert").AddShader(folder / "lighting.frag").SetCullMode(FRG::Pipelines::CullMode::None)
                           .AddDescriptorSetLayout(lightLayout).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(device), "Building the lighting pass");
    auto vResolve = Take(FRG::Pipelines::GraphicsPipelineBuilder().AddShader(folder / "fullscreen.vert").AddShader(folder / "shader.frag").SetCullMode(FRG::Pipelines::CullMode::None)
                             .AddDescriptorSetLayout(resolveLayout).AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).Build(device), "Building the resolve");
    auto queries = Take(FRG::Profiling::QueryPool::CreateStatistics(device, 2, VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT), "Creating the queries");
//@@ step 8

    // One frame of a scene: both pipelines, each its half; the fragments each first pass shaded.
    auto rendering = [&](VkCommandBuffer cb, std::vector<VkImageView> colours, VkImageView depthView, int32_t x0) {
        std::vector<VkRenderingAttachmentInfo> ca(colours.size());
        for (size_t k = 0; k < colours.size(); ++k) {
            ca[k] = {}; ca[k].sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; ca[k].imageView = colours[k];
            ca[k].imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; ca[k].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; ca[k].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            // Cleared to 0, but the albedo to white, a colour no layer has: a lighting pass that lights where nothing was drawn shows it.
            if (colours[k] == albedo.View()) ca[k].clearValue.color = {{1.0f, 1.0f, 1.0f, 1.0f}};
        }
        VkRenderingAttachmentInfo da{}; da.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; da.imageView = depthView;
        da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL; da.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; da.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        da.clearValue.depthStencil = {1.0f, 0};
        VkRenderingInfo ri{}; ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = {{x0, 0}, {128, H}}; ri.layerCount = 1;
        ri.colorAttachmentCount = uint32_t(ca.size()); ri.pColorAttachments = ca.data(); ri.pDepthAttachment = depthView ? &da : nullptr;
        vkCmdBeginRendering(cb, &ri);
        const VkViewport vp{float(x0), 0, 128, float(H), 0, 1}; const VkRect2D sc{{x0, 0}, {128, H}};
        vkCmdSetViewport(cb, 0, 1, &vp); vkCmdSetScissor(cb, 0, 1, &sc);
    };
    struct Counts { uint64_t gbuffer = 0, vis = 0; std::vector<uint32_t> ids; };
    auto run = [&](const Mesh& mesh, bool write) {
        auto vb = Take(FRG::Resources::BufferBuilder().SetSize(mesh.positions.size() * 4).AddUsage(VK_BUFFER_USAGE_VERTEX_BUFFER_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible)
                           .Build(device, allocator), "Creating a buffer");
        std::memcpy(vb.MappedData(), mesh.positions.data(), mesh.positions.size() * 4);
        auto ib = Take(FRG::Resources::BufferBuilder().SetSize(mesh.indices.size() * 4).AddUsage(VK_BUFFER_USAGE_INDEX_BUFFER_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible)
                           .Build(device, allocator), "Creating a buffer");
        std::memcpy(ib.MappedData(), mesh.indices.data(), mesh.indices.size() * 4);
        if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
            queries.Reset(cb);
            for (VkImage image : {albedo.Handle(), normal.Handle(), ids.Handle()})
                FRG::Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            FRG::Resources::TransitionImage(cb, depth.Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
            const VkDeviceSize zero = 0; const VkBuffer vbh = vb.Handle();
            // The first passes: the G-buffer's on the left, the visibility buffer's on the right, each counted.
            rendering(cb, {albedo.View(), normal.View()}, depth.View(), 0);
            gGeometry.Bind(cb); vkCmdBindVertexBuffers(cb, 0, 1, &vbh, &zero); vkCmdBindIndexBuffer(cb, ib.Handle(), 0, VK_INDEX_TYPE_UINT32);
            queries.Begin(cb, 0); vkCmdDrawIndexed(cb, uint32_t(mesh.indices.size()), 1, 0, 0, 0); queries.End(cb, 0);
            vkCmdEndRendering(cb);
            FRG::Resources::TransitionImage(cb, depth.Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
            rendering(cb, {ids.View()}, depth.View(), 128);
            vGeometry.Bind(cb); vkCmdBindVertexBuffers(cb, 0, 1, &vbh, &zero); vkCmdBindIndexBuffer(cb, ib.Handle(), 0, VK_INDEX_TYPE_UINT32);
            queries.Begin(cb, 1); vkCmdDrawIndexed(cb, uint32_t(mesh.indices.size()), 1, 0, 0, 0); queries.End(cb, 1);
            vkCmdEndRendering(cb);
            // The hand-over (Lesson 94), then the second passes into the frame.
            for (VkImage image : {albedo.Handle(), normal.Handle(), ids.Handle()})
                FRG::Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            FRG::Resources::TransitionImage(cb, frame.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            rendering(cb, {frame.View()}, VK_NULL_HANDLE, 0);
            gLight.Bind(cb);
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, gLight.Layout(), 0, 1, &lightSet, 0, nullptr);
            vkCmdDraw(cb, 3, 1, 0, 0);
            vkCmdEndRendering(cb);
            FRG::Resources::TransitionImage(cb, frame.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
            VkRenderingAttachmentInfo keep{}; keep.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO; keep.imageView = frame.View();
            keep.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL; keep.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; keep.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            VkRenderingInfo ri{}; ri.sType = VK_STRUCTURE_TYPE_RENDERING_INFO; ri.renderArea = {{128, 0}, {128, H}}; ri.layerCount = 1;
            ri.colorAttachmentCount = 1; ri.pColorAttachments = &keep;
            vkCmdBeginRendering(cb, &ri);
            const VkViewport vp{128, 0, 128, float(H), 0, 1}; const VkRect2D sc{{128, 0}, {128, H}};
            vResolve.Bind(cb); vkCmdSetViewport(cb, 0, 1, &vp); vkCmdSetScissor(cb, 0, 1, &sc);
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, vResolve.Layout(), 0, 1, &resolveSet, 0, nullptr);
            vkCmdDraw(cb, 3, 1, 0, 0);
            vkCmdEndRendering(cb);
            FRG::Resources::TransitionImage(cb, frame.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            FRG::Resources::TransitionImage(cb, ids.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            VkBufferImageCopy c{}; c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}; c.imageExtent = {W, H, 1};
            vkCmdCopyImageToBuffer(cb, frame.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &c);
            vkCmdCopyImageToBuffer(cb, ids.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, idReadback.Handle(), 1, &c);
            VkMemoryBarrier mb{}; mb.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER; mb.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; mb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
            vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &mb, 0, nullptr, 0, nullptr);
        })) Fail("Rendering failed");
        const auto values = Take(queries.Read(), "Reading the queries");
        Counts counts;
        if (!values[0] || !values[1]) Fail("A query had no result");
        counts.gbuffer = (*values[0])[0];
        counts.vis = (*values[1])[0];
        const auto* id = static_cast<const uint32_t*>(idReadback.MappedData());
        counts.ids.assign(id, id + size_t(W) * H);
        if (write) {
            const auto* bytes = static_cast<const uint8_t*>(readback.MappedData());
            if (!frgapp::WritePng(out, std::vector<uint8_t>(bytes, bytes + size_t(W) * H * 4), W, H)) Fail("Could not write the image");
        }
        return counts;
    };
    // Distinct triangles in each 8 x 8 block of the visibility buffer's half that holds one.
    auto perBlock = [&](const std::vector<uint32_t>& id) {
        uint32_t blocks = 0, sum = 0;
        for (uint32_t by = 0; by < H; by += 8)
            for (uint32_t bx = 128; bx < W; bx += 8) {
                std::set<uint32_t> distinct;
                for (uint32_t y = by; y < by + 8; ++y)
                    for (uint32_t x = bx; x < bx + 8; ++x)
                        if (id[y * W + x] != 0u) distinct.insert(id[y * W + x]);
                if (!distinct.empty()) { ++blocks; sum += uint32_t(distinct.size()); }
            }
        return blocks ? double(sum) / blocks : 0.0;
    };

    const Counts b2f = run(Read(folder / "b2f.bin"), true);
    const Counts f2b = run(Read(folder / "f2b.bin"), false);
    const Counts grid = run(Grid(), false);
    const uint64_t pixels = 128ull * H;   // each second pass covers its whole half
    for (const auto& [name, c] : {std::pair{"back to front", &b2f}, std::pair{"front to back", &f2b}}) {
        std::printf("%s: fragments G-buffer %llu, visibility buffer %llu\n", name, (unsigned long long)c->gbuffer, (unsigned long long)c->vis);
        std::printf("  first pass writes: G-buffer %llu bytes (12 a fragment), ids %llu (4)\n",
                    (unsigned long long)(12 * c->gbuffer), (unsigned long long)(4 * c->vis));
        std::printf("  second pass reads: G-buffer %llu bytes (12 a pixel), ids %llu (4)\n",
                    (unsigned long long)(12 * pixels), (unsigned long long)(4 * pixels));
    }
    std::printf("distinct triangles an 8 x 8 block: rectangles %.1f, grid %.1f\n", perBlock(b2f.ids), perBlock(grid.ids));
//@@ step 7
    return 0;
}
//@@ end
