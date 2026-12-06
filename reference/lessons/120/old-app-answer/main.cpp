//@@ step 7
// Reference app — Lesson 120, ray generation and miss shaders. Follows apps/lesson120/README.md against the engine's
// API: Lesson 114's three arrows and a blocker out of the camera's view, in bottom levels and a top level; a ray tracing
// pipeline from RtPipelineBuilder of the four shaders, ray generation, a sky miss, a shadow miss and a closest hit, in
// four groups, recursion 2; a binding table whose miss region holds two records; the 64 x 64 trace into a storage
// image, read back and written to --out.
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
#include <RayTracing/RtPipelineBuilder.hpp>
#include <Shaders/ShaderModule.hpp>
#include "../common/WritePng.hpp"

#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson120)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }

// Column-major 4x4, as GLSL keeps it: a turn of deg degrees about z, then a move to (x, y, 0).
std::array<float, 16> TurnAndMove(float deg, float x, float y)
{
    const float r = deg * 3.14159265358979f / 180.f, c = std::cos(r), s = std::sin(r);
    return {c, s, 0.f, 0.f, -s, c, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, x, y, 0.f, 1.f};
}
} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson120", "Ray generation and miss")
        .AddOption("out", "Where to write the frame", std::filesystem::path("frame.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t W = 64, H = 64;

    // A device with ray tracing pipelines: the three extensions, their features, and device addresses.
    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson120").SetValidation(true).Build(), "Creating the instance");
    VkPhysicalDeviceAccelerationStructureFeaturesKHR asFeatures{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
    asFeatures.accelerationStructure = VK_TRUE;
    VkPhysicalDeviceRayTracingPipelineFeaturesKHR rtFeatures{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR};
    rtFeatures.rayTracingPipeline = VK_TRUE;
    auto device = Take(FRG::Devices::DeviceBuilder().SetPresentRequired(false).SetComputeRequired(true).SetBufferDeviceAddress(true)
                           .AddRequiredExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME).AddRequiredExtension(VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME)
                           .AddRequiredExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)
                           .AddExtensionStruct(&asFeatures).AddExtensionStruct(&rtFeatures).Build(instance), "Creating the device");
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
    auto groupHandles = reinterpret_cast<PFN_vkGetRayTracingShaderGroupHandlesKHR>(vkGetDeviceProcAddr(d, "vkGetRayTracingShaderGroupHandlesKHR"));
    auto traceRays = reinterpret_cast<PFN_vkCmdTraceRaysKHR>(vkGetDeviceProcAddr(d, "vkCmdTraceRaysKHR"));
    if (!groupHandles || !traceRays) Fail("The ray tracing pipeline functions could not be loaded");
    VkPhysicalDeviceRayTracingPipelinePropertiesKHR rtProps{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR};
    VkPhysicalDeviceAccelerationStructurePropertiesKHR asProps{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR, &rtProps};
    VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &asProps};
    vkGetPhysicalDeviceProperties2(device.PhysicalHandle(), &p2);

    // Every buffer the structures read or live in, kept until the end; a std::vector of them would move them as it grows.
    std::vector<std::unique_ptr<FRG::Resources::Buffer>> keep;
    auto buffer = [&](VkDeviceSize size, VkBufferUsageFlags usage, const void* data) -> FRG::Resources::Buffer& {
        keep.push_back(std::make_unique<FRG::Resources::Buffer>(Take(FRG::Resources::BufferBuilder().SetSize(size).AddUsage(usage | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                                                              .SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(device, allocator), "Creating a buffer")));
        if (data) std::memcpy(keep.back()->MappedData(), data, size_t(size));
        return *keep.back();
    };
    std::vector<VkAccelerationStructureKHR> structures;
    // One structure from one geometry: its size asked for, its buffer, scratch aligned up, the build, and its address.
    auto build = [&](VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& geometry, uint32_t count) {
        VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
        info.type = type;
        info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
        info.geometryCount = 1u;
        info.pGeometries = &geometry;
        VkAccelerationStructureBuildSizesInfoKHR sizes{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
        getSizes(d, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, &count, &sizes);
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
        const VkAccelerationStructureBuildRangeInfoKHR range{count, 0u, 0u, 0u};
        const VkAccelerationStructureBuildRangeInfoKHR* ranges = &range;
        if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
            buildAs(cb, 1u, &info, &ranges);
            VkMemoryBarrier2 mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
            mb.srcStageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;
            mb.srcAccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
            mb.dstStageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_RAY_TRACING_SHADER_BIT_KHR;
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
    // A bottom level from a mesh's vertices and indices, described and checked by the engine.
    auto bottom = [&](const std::vector<float>& vertices, const std::vector<uint32_t>& indices) {
        const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
        FRG::Resources::Buffer& vb = buffer(vertices.size() * 4u, input, vertices.data());
        FRG::Resources::Buffer& ib = buffer(indices.size() * 4u, input, indices.data());
        FRG::RayTracing::TriangleMeshDesc mesh;
        mesh.vertexAddress = Take(vb.DeviceAddress(), "Reading the vertices' address");
        mesh.vertexCount = uint32_t(vertices.size() / 3u);
        mesh.vertexStride = 12u;
        mesh.indexAddress = Take(ib.DeviceAddress(), "Reading the indices' address");
        mesh.indexCount = uint32_t(indices.size());
        for (const std::string& m : FRG::RayTracing::ValidateTriangles(mesh)) Fail(m.c_str());
        const FRG::RayTracing::BlasGeometry g = FRG::RayTracing::DescribeTriangles(mesh);
        return build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, g.geometry, g.range.primitiveCount);
    };

    // Lesson 114's arrow, pointing along +x.
    const VkDeviceAddress arrow = bottom({-0.25f, -0.18f, 0.f, 0.30f, 0.f, 0.f, -0.25f, 0.18f, 0.f, -0.25f, -0.06f, 0.f,
                                          -0.25f, 0.06f, 0.f, -0.45f, -0.06f, 0.f, -0.45f, 0.06f, 0.f},
                                         {0u, 1u, 2u, 3u, 4u, 5u, 5u, 4u, 6u});

    // The blocker: a quad at z 1.5, outside the camera's view, between part of the blue arrow and the light.
    const VkDeviceAddress blocker = bottom({0.69f, 0.55f, 1.5f, 0.76f, 0.55f, 1.5f, 0.69f, 0.73f, 1.5f, 0.76f, 0.73f, 1.5f},
                                           {0u, 1u, 2u, 1u, 3u, 2u});

    // The instances, stored in the top level as custom indices 2, 0, 1, then the blocker, 3: an arrow's place in the top
    // level is not its custom index. Each arrow a turn about z, then a move; the blocker where its vertices are.
    const std::array<float, 16> places[4] = {TurnAndMove(0.f, -0.45f, 0.45f), TurnAndMove(90.f, 0.45f, 0.40f), TurnAndMove(225.f, 0.f, -0.45f),
                                             TurnAndMove(0.f, 0.f, 0.f)};
    std::vector<VkAccelerationStructureInstanceKHR> instances;
    for (const uint32_t k : {2u, 0u, 1u, 3u})
    {
        FRG::RayTracing::AsInstanceDesc id;
        id.transform = places[k];
        id.customIndex = k;
        id.blas = k < 3u ? arrow : blocker;
        const auto made = FRG::RayTracing::MakeInstance(id);
        if (!made) Fail("MakeInstance refused an instance");
        instances.push_back(*made);
    }
    FRG::Resources::Buffer& instanceBuffer = buffer(instances.size() * sizeof(instances[0]), VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR,
                                         instances.data());
    VkAccelerationStructureGeometryKHR tg{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
    tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    tg.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
    tg.geometry.instances.data.deviceAddress = Take(instanceBuffer.DeviceAddress(), "Reading the instances' address");
    (void)build(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, uint32_t(instances.size()));
    const VkAccelerationStructureKHR scene = structures.back();

    // The frame and the set: the image at binding 0 for the ray generation shader, the scene at binding 1 for it and the
    // closest-hit shader, which traces the shadow ray.
    auto image = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                          .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(device, allocator), "Creating the frame");
    auto readback = Take(FRG::Resources::BufferBuilder().SetSize(W * H * 4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached)
                             .Build(device, allocator), "Creating the readback buffer");
    auto layout = Take(FRG::Descriptors::DescriptorSetLayoutBuilder()
                           .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_RAYGEN_BIT_KHR)
                           .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR)
                           .Build(device), "Creating the set layout");
    auto sets = Take(FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                         .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1).Build(device), "Creating the descriptor allocator");
    const VkDescriptorSet set = Take(sets.Allocate(layout), "Allocating the set");
    FRG::Descriptors::DescriptorWriter()
        .WriteImage(0, image.View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteAccelerationStructure(1, scene)
        .Update(device, set);

//@@ end
//@@ step 8
    // Four stages, four groups: ray generation, the sky miss, the shadow miss, a triangles hit group. The two miss
    // groups in that order: the shadow ray asks for miss index 1. Recursion 2: the closest-hit shader traces.
    FRG::RayTracing::RtPipelineBuilder rt;
    const uint32_t gen = rt.AddShader(folder / "shader.rgen");
    const uint32_t sky = rt.AddShader(folder / "sky.rmiss");
    const uint32_t shadow = rt.AddShader(folder / "shadow.rmiss");
    const uint32_t hit = rt.AddShader(folder / "hit.rchit");
    rt.AddGeneralGroup(gen);
    rt.AddGeneralGroup(sky);
    rt.AddGeneralGroup(shadow);
    rt.AddTriangleHitGroup(hit);
    auto pipeline = Take(rt.SetMaxRecursionDepth(2u).AddDescriptorSetLayout(layout.Handle()).Build(device), "Building the ray tracing pipeline");

    // The binding table: the ray generation record; the miss region of two records, a stride apart; the hit record.
    const VkDeviceSize hs = rtProps.shaderGroupHandleSize;
    const VkDeviceSize stride = FRG::RayTracing::AlignUp(hs, rtProps.shaderGroupHandleAlignment);
    const VkDeviceSize region = FRG::RayTracing::AlignUp(stride, rtProps.shaderGroupBaseAlignment);
    const VkDeviceSize missAt = region, hitAt = FRG::RayTracing::AlignUp(missAt + 2u * stride, rtProps.shaderGroupBaseAlignment);
    std::vector<uint8_t> handles(4u * hs);
    if (groupHandles(d, pipeline.Handle(), 0u, 4u, handles.size(), handles.data()) != VK_SUCCESS) Fail("Reading the group handles failed");
    FRG::Resources::Buffer& table = buffer(hitAt + stride + rtProps.shaderGroupBaseAlignment, VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR, nullptr);
    const VkDeviceAddress raw = Take(table.DeviceAddress(), "Reading the table's address");
    const VkDeviceAddress base = FRG::RayTracing::AlignUp(raw, rtProps.shaderGroupBaseAlignment);
    auto* bytes = static_cast<uint8_t*>(table.MappedData()) + (base - raw);
    std::memcpy(bytes, handles.data(), size_t(hs));                               // group 0: ray generation
    std::memcpy(bytes + missAt, handles.data() + hs, size_t(hs));                 // group 1: the sky, miss index 0
    std::memcpy(bytes + missAt + stride, handles.data() + 2u * hs, size_t(hs));   // group 2: the shadow, miss index 1
    std::memcpy(bytes + hitAt, handles.data() + 3u * hs, size_t(hs));             // group 3: the hit group
    const VkStridedDeviceAddressRegionKHR genRegion{base, region, region}, missRegion{base + missAt, stride, 2u * stride},
        hitRegion{base + hitAt, stride, stride}, callable{};

    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipeline.Layout(), 0, 1, &set, 0, nullptr);
        traceRays(cb, &genRegion, &missRegion, &hitRegion, &callable, W, H, 1u);
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = {W, H, 1};
        vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &copy);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    })) Fail("Tracing failed");
    if (!readback.Invalidate()) Fail("Reading the frame back failed");
    const auto* pixels = static_cast<const uint8_t*>(readback.MappedData());
    if (!frgapp::WritePng(out, std::vector<uint8_t>(pixels, pixels + size_t(W) * H * 4), W, H)) Fail("Could not write the frame");
//@@ end
//@@ step 7

    for (VkAccelerationStructureKHR as : structures) destroyAs(d, as, nullptr);
    return 0;
}
//@@ end
