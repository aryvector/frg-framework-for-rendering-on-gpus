//@@ step 7
// Reference app — Lesson 116, build, update, compaction. Follows apps/lesson116/README.md against the engine's API: a
// square mesh in a bottom-level acceleration structure and two instances of it, both built to allow updates; one step
// of animation, a vertex dragged and an instance moved; the bottom level refitted and the top level updated; shader.comp
// tracing one ray per pixel into a 64 x 64 storage image, read back and written to --out. Before the top level, a grid
// built to allow compaction, its compacted size queried, and a compacted copy made, which the top level holds as a third
// instance, so that the trace sees the copy.
#include <RayTracing/AccelerationInputs.hpp>
#include <Core/Arguments.hpp>
#include <Resources/Buffer.hpp>
#include <Commands/Command.hpp>
#include <Pipelines/Compute.hpp>
#include <Descriptors/DescriptorSetLayout.hpp>
#include <Devices/Device.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Resources/Image.hpp>
#include <Devices/Instance.hpp>
#include <Core/Log.hpp>
#include <GpuMemory/MemoryAllocator.hpp>
#include <Shaders/ShaderModule.hpp>
#include <Shaders/SpirvReflection.hpp>
#include "../common/WritePng.hpp"

#include <array>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson116)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }

// Column-major 4x4, as GLSL keeps it: a move to (x, y, 0).
std::array<float, 16> Move(float x, float y)
{
    return {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, x, y, 0.f, 1.f};
}
} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson116", "Build, update, compaction")
        .AddOption("out", "Where to write the frame", std::filesystem::path("frame.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t W = 64, H = 64;

    // A device with ray queries: the three extensions, their features, and device addresses.
    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson116").SetValidation(true).Build(), "Creating the instance");
    VkPhysicalDeviceAccelerationStructureFeaturesKHR asFeatures{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
    asFeatures.accelerationStructure = VK_TRUE;
    VkPhysicalDeviceRayQueryFeaturesKHR rqFeatures{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};
    rqFeatures.rayQuery = VK_TRUE;
    auto device = Take(FRG::Devices::DeviceBuilder().SetPresentRequired(false).SetComputeRequired(true).SetBufferDeviceAddress(true)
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
//@@ step 9
    auto writeProperties = reinterpret_cast<PFN_vkCmdWriteAccelerationStructuresPropertiesKHR>(
        vkGetDeviceProcAddr(d, "vkCmdWriteAccelerationStructuresPropertiesKHR"));
    auto copyAs = reinterpret_cast<PFN_vkCmdCopyAccelerationStructureKHR>(vkGetDeviceProcAddr(d, "vkCmdCopyAccelerationStructureKHR"));
    if (!getSizes || !createAs || !destroyAs || !buildAs || !addressOf || !writeProperties || !copyAs)
        Fail("The acceleration-structure functions could not be loaded");
//@@ step 7 until 9
    if (!getSizes || !createAs || !destroyAs || !buildAs || !addressOf) Fail("The acceleration-structure functions could not be loaded");
//@@ step 7
    VkPhysicalDeviceAccelerationStructurePropertiesKHR asProps{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR};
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
    struct Built { VkAccelerationStructureKHR handle; VkDeviceAddress address; VkDeviceSize size, updateScratch; };
    // Records a build or an update and waits for it, with a barrier from its writes to the next builds' and the
    // compute shader's reads.
    auto run = [&](const VkAccelerationStructureBuildGeometryInfoKHR& info, uint32_t count) {
        const VkAccelerationStructureBuildRangeInfoKHR range{count, 0u, 0u, 0u};
        const VkAccelerationStructureBuildRangeInfoKHR* ranges = &range;
        if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
            buildAs(cb, 1u, &info, &ranges);
            VkMemoryBarrier2 mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
            mb.srcStageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;
            mb.srcAccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
            mb.dstStageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            mb.dstAccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR;
            VkDependencyInfo di{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
            di.memoryBarrierCount = 1u;
            di.pMemoryBarriers = &mb;
            vkCmdPipelineBarrier2(cb, &di);
        })) Fail("Building an acceleration structure failed");
    };
    const VkDeviceSize align = asProps.minAccelerationStructureScratchOffsetAlignment;
    auto scratch = [&](VkDeviceSize size) {
        FRG::Resources::Buffer& b = buffer(size + align, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, nullptr);
        return FRG::RayTracing::AlignUp(Take(b.DeviceAddress(), "Reading the scratch's address"), align);
    };
    // One structure from one geometry, built with the flags given: its size asked for, its buffer, the build, its address.
    auto build = [&](VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& geometry, uint32_t count,
                     VkBuildAccelerationStructureFlagsKHR flags) {
        VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
        info.type = type;
        info.flags = flags;
        info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
        info.geometryCount = 1u;
        info.pGeometries = &geometry;
        VkAccelerationStructureBuildSizesInfoKHR sizes{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
        getSizes(d, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, &count, &sizes);
        FRG::Resources::Buffer& storage = buffer(sizes.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR, nullptr);
        VkAccelerationStructureCreateInfoKHR ci{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR};
        ci.buffer = storage.Handle();
        ci.size = sizes.accelerationStructureSize;
        ci.type = type;
        VkAccelerationStructureKHR as = VK_NULL_HANDLE;
        if (createAs(d, &ci, nullptr, &as) != VK_SUCCESS) Fail("vkCreateAccelerationStructureKHR failed");
        structures.push_back(as);
        info.dstAccelerationStructure = as;
        info.scratchData.deviceAddress = scratch(sizes.buildScratchSize);
        run(info, count);
        VkAccelerationStructureDeviceAddressInfoKHR ai{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
        ai.accelerationStructure = as;
        return Built{as, addressOf(d, &ai), sizes.accelerationStructureSize, sizes.updateScratchSize};
    };
//@@ step 8
    // The structure updated in place from what its inputs hold now: mode UPDATE, source and destination the same, the
    // same flags it was built with, scratch of its updateScratchSize.
    auto update = [&](const Built& s, VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& geometry, uint32_t count,
                      VkBuildAccelerationStructureFlagsKHR flags) {
        VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
        info.type = type;
        info.flags = flags;
        info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_UPDATE_KHR;
        info.srcAccelerationStructure = s.handle;
        info.dstAccelerationStructure = s.handle;
        info.geometryCount = 1u;
        info.pGeometries = &geometry;
        info.scratchData.deviceAddress = scratch(s.updateScratch);
        run(info, count);
    };
//@@ step 7
    // The triangles of a mesh whose vertices and indices are in buffers, described and checked by the engine.
    auto triangles = [&](const FRG::Resources::Buffer& vb, uint32_t vertexCount, const FRG::Resources::Buffer& ib, uint32_t indexCount) {
        FRG::RayTracing::TriangleMeshDesc mesh;
        mesh.vertexAddress = Take(vb.DeviceAddress(), "Reading the vertices' address");
        mesh.vertexCount = vertexCount;
        mesh.vertexStride = 12u;
        mesh.indexAddress = Take(ib.DeviceAddress(), "Reading the indices' address");
        mesh.indexCount = indexCount;
        for (const std::string& m : FRG::RayTracing::ValidateTriangles(mesh)) Fail(m.c_str());
        return FRG::RayTracing::DescribeTriangles(mesh);
    };
    const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
    const VkBuildAccelerationStructureFlagsKHR updatable = VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_UPDATE_BIT_KHR;

    // The square, in a host-visible buffer the animation writes; its bottom level, built to allow updates.
    float vertices[12] = {-0.25f, -0.25f, 0.f, 0.25f, -0.25f, 0.f, -0.25f, 0.25f, 0.f, 0.25f, 0.25f, 0.f};
    const uint32_t indices[6] = {0u, 1u, 2u, 1u, 3u, 2u};
    FRG::Resources::Buffer& vb = buffer(sizeof vertices, input, vertices);
    FRG::Resources::Buffer& ib = buffer(sizeof indices, input, indices);
    const FRG::RayTracing::BlasGeometry square = triangles(vb, 4u, ib, 6u);
    const Built blas = build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, square.geometry, square.range.primitiveCount, updatable);

//@@ step 9
    // Compaction, before the top level, which holds the compacted grid: a 40 x 40 grid of quads built to allow it, its
    // compacted size written into a query, a structure of that size, and a copy in mode COMPACT.
    std::vector<float> gridVertices;
    std::vector<uint32_t> gridIndices;
    for (int y = 0; y <= 40; ++y)
        for (int x = 0; x <= 40; ++x)
            for (float v : {x / 40.f - 0.5f, y / 40.f - 0.5f, 0.f}) gridVertices.push_back(v);
    for (uint32_t y = 0; y < 40u; ++y)
        for (uint32_t x = 0; x < 40u; ++x)
        {
            const uint32_t a = y * 41u + x;
            for (uint32_t i : {a, a + 1u, a + 41u, a + 1u, a + 42u, a + 41u}) gridIndices.push_back(i);
        }
    FRG::Resources::Buffer& gv = buffer(gridVertices.size() * 4u, input, gridVertices.data());
    FRG::Resources::Buffer& gi = buffer(gridIndices.size() * 4u, input, gridIndices.data());
    const FRG::RayTracing::BlasGeometry gridGeometry = triangles(gv, uint32_t(gridVertices.size() / 3u), gi, uint32_t(gridIndices.size()));
    const Built grid = build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, gridGeometry.geometry, gridGeometry.range.primitiveCount,
                             VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_COMPACTION_BIT_KHR);
    VkQueryPoolCreateInfo qi{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
    qi.queryType = VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR;
    qi.queryCount = 1u;
    VkQueryPool queries = VK_NULL_HANDLE;
    if (vkCreateQueryPool(d, &qi, nullptr, &queries) != VK_SUCCESS) Fail("Creating the query pool failed");
    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        vkCmdResetQueryPool(cb, queries, 0u, 1u);
        writeProperties(cb, 1u, &grid.handle, VK_QUERY_TYPE_ACCELERATION_STRUCTURE_COMPACTED_SIZE_KHR, queries, 0u);
    })) Fail("Querying the compacted size failed");
    VkDeviceSize compacted = 0u;
    const VkResult got = vkGetQueryPoolResults(d, queries, 0u, 1u, sizeof compacted, &compacted, sizeof compacted,
                                               VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
    vkDestroyQueryPool(d, queries, nullptr);
    if (got != VK_SUCCESS || compacted == 0u) Fail("Reading the compacted size failed");
    FRG::Resources::Buffer& smallStorage = buffer(compacted, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR, nullptr);
    VkAccelerationStructureCreateInfoKHR sci{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR};
    sci.buffer = smallStorage.Handle();
    sci.size = compacted;
    sci.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
    VkAccelerationStructureKHR small = VK_NULL_HANDLE;
    if (createAs(d, &sci, nullptr, &small) != VK_SUCCESS) Fail("Creating the compacted structure failed");
    structures.push_back(small);
    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        VkCopyAccelerationStructureInfoKHR cp{VK_STRUCTURE_TYPE_COPY_ACCELERATION_STRUCTURE_INFO_KHR};
        cp.src = grid.handle;
        cp.dst = small;
        cp.mode = VK_COPY_ACCELERATION_STRUCTURE_MODE_COMPACT_KHR;
        copyAs(cb, &cp);
        // The top level's build reads the copy: the same barrier as run's, from its writes to the next readers.
        VkMemoryBarrier2 mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        mb.srcStageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR;
        mb.srcAccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
        mb.dstStageMask = VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        mb.dstAccessMask = VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR;
        VkDependencyInfo di{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        di.memoryBarrierCount = 1u;
        di.pMemoryBarriers = &mb;
        vkCmdPipelineBarrier2(cb, &di);
    })) Fail("Compacting failed");
    FRG::Core::LogInfo() << LogCategory() << "the grid, " << gridGeometry.range.primitiveCount << " triangles: built " << grid.size
                   << " bytes, compacted " << compacted << FRG::Core::End();
//@@ step 7

    // Two instances of it, custom indices 0 and 1; the top level, built to allow updates.
    std::vector<VkAccelerationStructureInstanceKHR> records;
    const std::array<float, 16> places[2] = {Move(-0.5f, 0.3f), Move(-0.2f, -0.3f)};
    for (uint32_t k = 0; k < 2u; ++k)
    {
        FRG::RayTracing::AsInstanceDesc id;
        id.transform = places[k];
        id.customIndex = k;
        id.blas = blas.address;
        const auto made = FRG::RayTracing::MakeInstance(id);
        if (!made) Fail("MakeInstance refused an instance");
        records.push_back(*made);
    }
//@@ step 9
    {   // The compacted grid, a third instance: scaled to 0.3 and moved to (0.75, 0.75), the empty top right; custom index 0.
        VkAccelerationStructureDeviceAddressInfoKHR sai{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
        sai.accelerationStructure = small;
        FRG::RayTracing::AsInstanceDesc gd;
        gd.transform = {0.3f, 0.f, 0.f, 0.f, 0.f, 0.3f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.75f, 0.75f, 0.f, 1.f};
        gd.customIndex = 0u;
        gd.blas = addressOf(d, &sai);
        const auto made = FRG::RayTracing::MakeInstance(gd);
        if (!made) Fail("MakeInstance refused an instance");
        records.push_back(*made);
    }
//@@ step 7
    FRG::Resources::Buffer& instanceBuffer = buffer(records.size() * sizeof(records[0]), input, records.data());
    VkAccelerationStructureGeometryKHR tg{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
    tg.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    tg.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
    // The records' address must be a multiple of 16 (VUID-vkCmdBuildAccelerationStructuresKHR-pInfos-03715), and Vulkan
    // promises a buffer of this usage no alignment of its own: checked, so a device that gives less stops with a message.
    const VkDeviceAddress instancesAt = Take(instanceBuffer.DeviceAddress(), "Reading the instances' address");
    if (instancesAt % 16u != 0u) Fail("The instances' address is not 16-byte aligned");
    tg.geometry.instances.data.deviceAddress = instancesAt;
    const Built tlas = build(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, uint32_t(records.size()), updatable);

//@@ step 8
    // One step of animation: vertex 3 dragged to (0.55, 0.45), the second instance moved to (0.35, -0.3).
    vertices[9] = 0.55f;
    vertices[10] = 0.45f;
    std::memcpy(vb.MappedData(), vertices, sizeof vertices);
    FRG::RayTracing::AsInstanceDesc moved;
    moved.transform = Move(0.35f, -0.3f);
    moved.customIndex = 1u;
    moved.blas = blas.address;
    const auto movedRecord = FRG::RayTracing::MakeInstance(moved);
    if (!movedRecord) Fail("MakeInstance refused an instance");
    records[1] = *movedRecord;
    std::memcpy(instanceBuffer.MappedData(), records.data(), records.size() * sizeof(records[0]));

    // The bottom level refitted to its new vertices, then the top level updated to its new records and the new bounds.
    update(blas, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, square.geometry, square.range.primitiveCount, updatable);
    update(tlas, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, tg, uint32_t(records.size()), updatable);
//@@ step 7
    const VkAccelerationStructureKHR scene = tlas.handle;

    // The frame, the set and the pipeline, as Lesson 112's app makes them, with the scene at binding 1.
    auto image = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                          .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(device, allocator), "Creating the frame");
    auto readback = Take(FRG::Resources::BufferBuilder().SetSize(W * H * 4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached)
                             .Build(device, allocator), "Creating the readback buffer");
    auto layout = Take(FRG::Descriptors::DescriptorSetLayoutBuilder()
                           .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                           .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_COMPUTE_BIT).Build(device),
                       "Creating the set layout");
    auto sets = Take(FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                         .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1).Build(device), "Creating the descriptor allocator");
    const VkDescriptorSet set = Take(sets.Allocate(layout), "Allocating the set");
    FRG::Descriptors::DescriptorWriter()
        .WriteImage(0, image.View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteAccelerationStructure(1, scene)
        .Update(device, set);
    auto code = Take(FRG::Shaders::LoadShaderCode(folder / "shader.comp", FRG::Shaders::ShaderStage::Compute), "Loading the shader");
    const auto reflected = Take(FRG::Shaders::ReflectSpirv(std::span<const uint32_t>(code.spirv)), "Reflecting the shader");
    const FRG::Pipelines::DispatchSize local{reflected.localSizeX, reflected.localSizeY, reflected.localSizeZ};
    auto pipeline = Take(FRG::Pipelines::ComputePipelineBuilder().SetShader(code).AddDescriptorSetLayout(layout).Build(device), "Building the compute pipeline");
    const FRG::Pipelines::DispatchSize groups = FRG::Pipelines::DispatchFor({W, H, 1}, local);   // one invocation for each pixel: 8 x 8 groups
    for (const std::string& m : FRG::Pipelines::ValidateDispatch(groups, local, FRG::Pipelines::QueryComputeLimits(device.PhysicalHandle())))
        Fail(m.c_str());

    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set, 0, nullptr);
        vkCmdDispatch(cb, groups.x, groups.y, groups.z);
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = {W, H, 1};
        vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &copy);
        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
    })) Fail("Tracing failed");
    if (!readback.Invalidate()) Fail("Reading the frame back failed");
    const auto* bytes = static_cast<const uint8_t*>(readback.MappedData());
    if (!frgapp::WritePng(out, std::vector<uint8_t>(bytes, bytes + size_t(W) * H * 4), W, H)) Fail("Could not write the frame");

//@@ step 7
    for (VkAccelerationStructureKHR as : structures) destroyAs(d, as, nullptr);
    return 0;
}
//@@ end
