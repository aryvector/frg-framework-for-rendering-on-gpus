//@@ step 7
// Reference app — Lesson 125, ray queries from a fragment shader. Follows apps/lesson125/README.md against the engine's
// API: Lesson 114's arrow, scaled by 2, in a bottom level of three geometries, its head opaque, its shaft not, and two
// panes out of the camera's view, not opaque either; one instance in the top level; a backdrop and the arrow rasterised
// into a 128 x 128 frame, the backdrop's fragment shader asking a ray query whether anything lies between it and a
// light; the frame read back and written to --out.
#include <RayTracing/AccelerationInputs.hpp>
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
#include "../common/WritePng.hpp"

#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <optional>
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson125)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }

// Column-major 4 x 4, as GLSL keeps it.
using Mat = std::array<float, 16>;
//@@ end
//@@ step 8
Mat Mul(const Mat& a, const Mat& b)
{
    Mat m{};
    for (int c = 0; c < 4; ++c)
        for (int r = 0; r < 4; ++r)
            for (int k = 0; k < 4; ++k) m[c * 4 + r] += a[k * 4 + r] * b[c * 4 + k];
    return m;
}
// A 45-degree perspective from (0, 0, 3) towards -z, near 0.1, far 10, in Vulkan's clip space: y down, depth 0 to 1.
Mat ViewProj()
{
    const float f = 1.f / std::tan(22.5f * 3.14159265358979f / 180.f), n = 0.1f, fa = 10.f;
    const Mat proj = {f, 0.f, 0.f, 0.f, 0.f, -f, 0.f, 0.f, 0.f, 0.f, fa / (n - fa), -1.f, 0.f, 0.f, n * fa / (n - fa), 0.f};
    const Mat view = {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, -3.f, 1.f};
    return Mul(proj, view);
}
//@@ end
//@@ step 7
} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson125", "Ray queries from a fragment shader")
        .AddOption("out", "Where to write the frame", std::filesystem::path("frame.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t W = 128, H = 128;

    // A device with ray queries: the three extensions, their features, and device addresses.
    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson125").SetValidation(true).Build(), "Creating the instance");
    VkPhysicalDeviceAccelerationStructureFeaturesKHR asFeatures{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
    asFeatures.accelerationStructure = VK_TRUE;
    VkPhysicalDeviceRayQueryFeaturesKHR rqFeatures{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
    rqFeatures.rayQuery = VK_TRUE;
    auto device = Take(FRG::Devices::DeviceBuilder().SetPresentRequired(false).SetBufferDeviceAddress(true)
                           .AddRequiredExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME).AddRequiredExtension(VK_KHR_RAY_QUERY_EXTENSION_NAME)
                           .AddRequiredExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)
                           .AddExtensionStruct(&asFeatures).AddExtensionStruct(&rqFeatures).Build(instance), "Creating the device");
    auto allocator = Take(FRG::GpuMemory::AllocatorBuilder().SetDeviceAddresses(true).Build(device), "Creating the allocator");
    FRG::Commands::CommandPoolDesc pd;
    pd.queueFamily = device.GraphicsQueue().FamilyIndex();
    auto pool = Take(FRG::Commands::CommandPool::Create(device, pd), "Creating the command pool");

    // The acceleration-structure functions: the loader does not export them.
    const VkDevice d = device.Handle();
    auto getSizes = reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(vkGetDeviceProcAddr(d, "vkGetAccelerationStructureBuildSizesKHR"));
    auto createAs = reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(vkGetDeviceProcAddr(d, "vkCreateAccelerationStructureKHR"));
    auto destroyAs = reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(vkGetDeviceProcAddr(d, "vkDestroyAccelerationStructureKHR"));
    auto buildAs = reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(vkGetDeviceProcAddr(d, "vkCmdBuildAccelerationStructuresKHR"));
    auto addressOf = reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(vkGetDeviceProcAddr(d, "vkGetAccelerationStructureDeviceAddressKHR"));
    if (!getSizes || !createAs || !destroyAs || !buildAs || !addressOf) Fail("The acceleration-structure functions could not be loaded");
    VkPhysicalDeviceAccelerationStructurePropertiesKHR asProps{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR};
    VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &asProps};
    vkGetPhysicalDeviceProperties2(device.PhysicalHandle(), &p2);

    // Every buffer the structures and the draws read, kept until the end; a std::vector of them would move them as it grows.
    std::vector<std::unique_ptr<FRG::Resources::Buffer>> keep;
    auto buffer = [&](VkDeviceSize size, VkBufferUsageFlags usage, const void* data) -> FRG::Resources::Buffer& {
        keep.push_back(std::make_unique<FRG::Resources::Buffer>(Take(FRG::Resources::BufferBuilder().SetSize(size).AddUsage(usage | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                                                              .SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(device, allocator), "Creating a buffer")));
        if (data) std::memcpy(keep.back()->MappedData(), data, size_t(size));
        return *keep.back();
    };
    std::vector<VkAccelerationStructureKHR> structures;
    // One structure from its geometries, counts[k] primitives in geometry k: sizes asked for, its buffer, scratch aligned
    // up, the build, and its address. A geometry's place in the list is its geometry index.
    auto build = [&](VkAccelerationStructureTypeKHR type, const std::vector<VkAccelerationStructureGeometryKHR>& geometries,
                     const std::vector<uint32_t>& counts) {
        VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
        info.type = type;
        info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
        info.geometryCount = uint32_t(geometries.size());
        info.pGeometries = geometries.data();
        VkAccelerationStructureBuildSizesInfoKHR sizes{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
        getSizes(d, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, counts.data(), &sizes);
        FRG::Resources::Buffer& storage = buffer(sizes.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR, nullptr);
        const VkDeviceSize align = asProps.minAccelerationStructureScratchOffsetAlignment;
        FRG::Resources::Buffer& scratch = buffer(sizes.buildScratchSize + align, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, nullptr);
        VkAccelerationStructureCreateInfoKHR ci{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR};
        ci.buffer = storage.Handle();
        ci.size = sizes.accelerationStructureSize;
        ci.type = type;
        VkAccelerationStructureKHR as = VK_NULL_HANDLE;
        if (createAs(d, &ci, nullptr, &as) != VK_SUCCESS) Fail("vkCreateAccelerationStructureKHR failed");
        structures.push_back(as);
        info.dstAccelerationStructure = as;
        info.scratchData.deviceAddress = FRG::RayTracing::AlignUp(Take(scratch.DeviceAddress(), "Reading the scratch's address"), align);
        std::vector<VkAccelerationStructureBuildRangeInfoKHR> ranges;
        for (uint32_t c : counts) ranges.push_back({c, 0u, 0u, 0u});
        const VkAccelerationStructureBuildRangeInfoKHR* r = ranges.data();
        if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
            buildAs(cb, 1u, &info, &r);
            // Built before the next build reads it, and before the fragment shader's ray queries do.
            VkMemoryBarrier2 mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
            mb.srcStageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;
            mb.srcAccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
            mb.dstStageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
            mb.dstAccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR;
            VkDependencyInfo di{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
            di.memoryBarrierCount = 1u;
            di.pMemoryBarriers = &mb;
            vkCmdPipelineBarrier2(cb, &di);
        })) Fail("Building an acceleration structure failed");
        VkAccelerationStructureDeviceAddressInfoKHR ai{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
        ai.accelerationStructure = as;
        return addressOf(d, &ai);
    };

    // Lesson 114's arrow, vertices 0 to 6: the head, indices 0 to 2, and the shaft, indices 3 to 8. Then two panes, out
    // of the camera's view, which the model matrix takes to z 1.0 and z 2.5: vertices 7 to 10 between the shaft and the
    // light, which give some shadow rays a second candidate behind the shaft's; vertices 11 to 14 beyond the light,
    // which no shadow ray may reach. The head, the shaft and the panes each have an index buffer of their own.
    const float vertices[] = {-0.25f, -0.18f, 0.f, 0.30f, 0.f, 0.f, -0.25f, 0.18f, 0.f, -0.25f, -0.06f, 0.f,
                              -0.25f, 0.06f, 0.f, -0.45f, -0.06f, 0.f, -0.45f, 0.06f, 0.f,
                              -0.17f, 0.29f, 0.5f, -0.13f, 0.29f, 0.5f, -0.17f, 0.33f, 0.5f, -0.13f, 0.33f, 0.5f,
                              -0.045f, 0.845f, 1.25f, -0.015f, 0.845f, 1.25f, -0.045f, 0.875f, 1.25f, -0.015f, 0.875f, 1.25f};
    const uint32_t indices[] = {0u, 1u, 2u, 3u, 4u, 5u, 5u, 4u, 6u};
    const uint32_t paneIndices[] = {7u, 8u, 9u, 8u, 10u, 9u, 11u, 12u, 13u, 12u, 14u, 13u};
    const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
    FRG::Resources::Buffer& arrowVertices = buffer(sizeof vertices, input | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, vertices);
    FRG::Resources::Buffer& arrowIndices = buffer(sizeof indices, input | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, indices);
    FRG::Resources::Buffer& shaftIndices = buffer(6u * 4u, input, indices + 3);
    FRG::Resources::Buffer& panes = buffer(sizeof paneIndices, input, paneIndices);
    // The three geometries: the head opaque; the shaft and the panes not, so the ray query hands their triangles to the shader.
    auto geometry = [&](const FRG::Resources::Buffer& ib, uint32_t count, bool opaque) {
        FRG::RayTracing::TriangleMeshDesc mesh;
        mesh.vertexAddress = Take(arrowVertices.DeviceAddress(), "Reading the vertices' address");
        mesh.vertexCount = 15u;
        mesh.vertexStride = 12u;
        mesh.indexAddress = Take(ib.DeviceAddress(), "Reading the indices' address");
        mesh.indexCount = count;
        mesh.opaque = opaque;
        for (const std::string& m : FRG::RayTracing::ValidateTriangles(mesh)) Fail(m.c_str());
        return FRG::RayTracing::DescribeTriangles(mesh).geometry;
    };
    const VkDeviceAddress arrow = build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR,
                                        {geometry(arrowIndices, 3u, true), geometry(shaftIndices, 6u, false), geometry(panes, 12u, false)},
                                        {1u, 2u, 4u});

    // One instance: scaled by 2 and moved to (0.3, 0.35, 0), the same model matrix the arrow is drawn with.
    const Mat model = {2.f, 0.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.f, 0.f, 0.f, 2.f, 0.f, 0.3f, 0.35f, 0.f, 1.f};
    FRG::RayTracing::AsInstanceDesc id;
    id.transform = model;
    id.blas = arrow;
    const auto made = FRG::RayTracing::MakeInstance(id);
    if (!made) Fail("MakeInstance refused the instance");
    FRG::Resources::Buffer& instanceBuffer = buffer(sizeof *made, input, &*made);
    VkAccelerationStructureGeometryKHR tg{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
    tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    tg.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
    tg.geometry.instances.data.deviceAddress = Take(instanceBuffer.DeviceAddress(), "Reading the instance's address");
    (void)build(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, {tg}, {1u});
    const VkAccelerationStructureKHR scene = structures.back();

    // Set 0: the scene at binding 0, for the fragment stage, where the ray query is asked.
    auto layout = Take(FRG::Descriptors::DescriptorSetLayoutBuilder()
                           .AddBinding(0, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_FRAGMENT_BIT).Build(device),
                       "Creating the set layout");
    auto sets = Take(FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                         .Build(device), "Creating the descriptor allocator");
    const VkDescriptorSet set = Take(sets.Allocate(layout), "Allocating the set");
    FRG::Descriptors::DescriptorWriter().WriteAccelerationStructure(0, scene).Update(device, set);
//@@ end
//@@ step 8

    // The backdrop: a square 2.6 wide at z -0.6.
    const float square[] = {-1.3f, -1.3f, -0.6f, 1.3f, -1.3f, -0.6f, 1.3f, 1.3f, -0.6f, -1.3f, 1.3f, -0.6f};
    const uint32_t squareIndices[] = {0u, 1u, 2u, 0u, 2u, 3u};
    FRG::Resources::Buffer& backdropVertices = buffer(sizeof square, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, square);
    FRG::Resources::Buffer& backdropIndices = buffer(sizeof squareIndices, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, squareIndices);

    // The frame, and the buffer it is read back into.
    auto image = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                          .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(device, allocator), "Creating the frame");
    auto readback = Take(FRG::Resources::BufferBuilder().SetSize(W * H * 4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached)
                             .Build(device, allocator), "Creating the readback buffer");

    // Two pipelines with the same set layout and push constants: the view-projection and the model matrix, 128 bytes,
    // for the vertex stage. Both draw with scene.vert; the backdrop's fragment shader is shader.frag, the arrow's arrow.frag.
    auto pipeline = [&](const char* fragment) {
        return Take(FRG::Pipelines::GraphicsPipelineBuilder().AddShader(folder / "scene.vert").AddShader(folder / fragment)
                        .AddVertexBinding(0, 12).AddVertexAttribute(0, 0, VK_FORMAT_R32G32B32_SFLOAT, 0).SetCullMode(FRG::Pipelines::CullMode::None)
                        .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM).AddDescriptorSetLayout(layout)
                        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0, 128).Build(device), "Building a pipeline");
    };
    auto backdrop = pipeline("shader.frag");
    auto arrowPipeline = pipeline("arrow.frag");

    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        ca.imageView = image.View();
        ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        ca.clearValue.color = {{0.39f, 0.47f, 0.67f, 1.0f}};
        VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
        ri.renderArea = {{0, 0}, {W, H}};
        ri.layerCount = 1;
        ri.colorAttachmentCount = 1;
        ri.pColorAttachments = &ca;
        vkCmdBeginRendering(cb, &ri);
        const VkViewport vp{0, 0, float(W), float(H), 0, 1};
        const VkRect2D sc{{0, 0}, {W, H}};
        const VkDeviceSize zero = 0;
        Mat pc[2] = {ViewProj(), {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f}};
        // The backdrop first, its model the identity; then the arrow in front of it.
        backdrop.Bind(cb);
        vkCmdSetViewport(cb, 0, 1, &vp);
        vkCmdSetScissor(cb, 0, 1, &sc);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, backdrop.Layout(), 0, 1, &set, 0, nullptr);
        vkCmdPushConstants(cb, backdrop.Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof pc, pc);
        const VkBuffer bv = backdropVertices.Handle();
        vkCmdBindVertexBuffers(cb, 0, 1, &bv, &zero);
        vkCmdBindIndexBuffer(cb, backdropIndices.Handle(), 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cb, 6, 1, 0, 0, 0);
        arrowPipeline.Bind(cb);
        pc[1] = model;
        vkCmdPushConstants(cb, arrowPipeline.Layout(), VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof pc, pc);
        const VkBuffer av = arrowVertices.Handle();
        vkCmdBindVertexBuffers(cb, 0, 1, &av, &zero);
        vkCmdBindIndexBuffer(cb, arrowIndices.Handle(), 0, VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(cb, 9, 1, 0, 0, 0);
        vkCmdEndRendering(cb);
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = {W, H, 1};
        vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &copy);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    })) Fail("Drawing failed");
    if (!readback.Invalidate()) Fail("Reading the frame back failed");
    const auto* pixels = static_cast<const uint8_t*>(readback.MappedData());
    if (!frgapp::WritePng(out, std::vector<uint8_t>(pixels, pixels + size_t(W) * H * 4), W, H)) Fail("Could not write the frame");
//@@ end
//@@ step 7

    for (VkAccelerationStructureKHR as : structures) destroyAs(d, as, nullptr);
    return 0;
}
//@@ end
