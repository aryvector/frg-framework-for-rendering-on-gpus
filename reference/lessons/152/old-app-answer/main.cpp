//@@ step 7
// Reference app: Lesson 152, the spatiotemporal filter. Follows apps/lesson152/README.md against the engine's API: Lesson
// 146's scene; a storage buffer of 9 x 32,768 floats at binding 2; shader.comp, the learner's, dispatched
// 15 times, 8 frames of pass 0, then pass 1, five of pass 2 and pass 3, a barrier after each; the frame read back and
// written to --out.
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
#include <PathTracing/PathTracer.hpp>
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

FRG_LOG_CATEGORY_FILE(Lesson152)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }

} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson152", "Spatiotemporal filtering")
        .AddOption("out", "Where to write the frame", std::filesystem::path("frame.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t W = 256, H = 128;

    // A device with ray queries: the three extensions, their features, and device addresses.
    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson152").SetValidation(true).Build(), "Creating the instance");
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
    if (!getSizes || !createAs || !destroyAs || !buildAs || !addressOf) Fail("The acceleration-structure functions could not be loaded");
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
            // Built before the next build reads it, and before the compute shader's ray queries do.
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
        VkAccelerationStructureDeviceAddressInfoKHR ai{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
        ai.accelerationStructure = as;
        return addressOf(d, &ai);
    };

    // A geometry of triangles, described and checked by the engine: opaque, the default.
    const VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR;
    auto geometry = [&](const FRG::Resources::Buffer& vb, uint32_t vertexCount, const std::vector<uint32_t>& indices) {
        FRG::Resources::Buffer& ib = buffer(indices.size() * 4u, input, indices.data());
        FRG::RayTracing::TriangleMeshDesc mesh;
        mesh.vertexAddress = Take(vb.DeviceAddress(), "Reading the vertices' address");
        mesh.vertexCount = vertexCount;
        mesh.vertexStride = 12u;
        mesh.indexAddress = Take(ib.DeviceAddress(), "Reading the indices' address");
        mesh.indexCount = uint32_t(indices.size());
        for (const std::string& m : FRG::RayTracing::ValidateTriangles(mesh)) Fail(m.c_str());
        return FRG::RayTracing::DescribeTriangles(mesh).geometry;
    };

    // The floor: a square 100 across at y = 0, custom index 0; the box: -1 to 1, six faces of two triangles, custom
    // index 1, its instance's transform scaling it by (0.5, 0.15, 0.35) and moving it up by 0.4.
    const float floorVertices[] = {-50.f, 0.f, -50.f, 50.f, 0.f, -50.f, 50.f, 0.f, 50.f, -50.f, 0.f, 50.f};
    FRG::Resources::Buffer& fv = buffer(sizeof floorVertices, input, floorVertices);
    const VkDeviceAddress floor = build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, {geometry(fv, 4u, {0u, 1u, 2u, 0u, 2u, 3u})}, {2u});
    const float boxVertices[] = {-1, -1, -1,  1, -1, -1,  1, -1,  1, -1, -1,  1,     // y = -1
                                 -1,  1, -1, -1,  1,  1,  1,  1,  1,  1,  1, -1,     // y = 1
                                 -1, -1, -1, -1, -1,  1, -1,  1,  1, -1,  1, -1,     // x = -1
                                  1, -1, -1,  1,  1, -1,  1,  1,  1,  1, -1,  1,     // x = 1
                                 -1, -1, -1, -1,  1, -1,  1,  1, -1,  1, -1, -1,     // z = -1
                                 -1, -1,  1,  1, -1,  1,  1,  1,  1, -1,  1,  1};    // z = 1
    std::vector<uint32_t> boxIndices;
    for (uint32_t f = 0; f < 6u; ++f)
        for (uint32_t k : {0u, 1u, 2u, 0u, 2u, 3u}) boxIndices.push_back(f * 4u + k);
    FRG::Resources::Buffer& bv = buffer(sizeof boxVertices, input, boxVertices);
    const VkDeviceAddress box = build(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, {geometry(bv, 24u, boxIndices)}, {12u});
    std::vector<VkAccelerationStructureInstanceKHR> instances;
    for (uint32_t k = 0; k < 2u; ++k)
    {
        FRG::RayTracing::AsInstanceDesc id;
        id.transform = {1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.f};
        id.customIndex = k;
        id.blas = k == 0u ? floor : box;
        if (k == 1u) id.transform = {0.5f, 0.f, 0.f, 0.f, 0.f, 0.15f, 0.f, 0.f, 0.f, 0.f, 0.35f, 0.f, 0.f, 0.4f, 0.f, 1.f};   // column-major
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
    (void)build(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, {tg}, {uint32_t(instances.size())});
    const VkAccelerationStructureKHR scene = structures.back();

    // The images, 32,768 floats each: the noisy estimate, the depth, the mean, the mean square, the history length, two
    // colour images and two variance images the passes alternate between. A correct shader writes every one before it
    // reads it; the buffer is still filled with the float 1.0 before frame 0, so that a shader that reads a history
    // nothing has written reads a long, bright one, not whatever the memory held.
    auto images = Take(FRG::Resources::BufferBuilder().SetSize(9 * W * H * 4).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT)
                           .SetMemory(FRG::GpuMemory::MemoryUsage::DeviceLocal).Build(device, allocator), "Creating the images");

    // The frame, the set and the pipeline, as Lesson 115's app makes them: the image at binding 0, the scene at binding 1,
    // the images at binding 2.
    auto image = Take(FRG::Resources::ImageBuilder().SetExtent(W, H).SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
                          .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT).Build(device, allocator), "Creating the frame");
    auto readback = Take(FRG::Resources::BufferBuilder().SetSize(W * H * 4).AddUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT).SetMemory(FRG::GpuMemory::MemoryUsage::HostCached)
                             .Build(device, allocator), "Creating the readback buffer");
    auto layout = Take(FRG::Descriptors::DescriptorSetLayoutBuilder()
                           .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                           .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_COMPUTE_BIT)
                           .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT).Build(device),
                       "Creating the set layout");
    auto sets = Take(FRG::Descriptors::DescriptorAllocatorBuilder().SetSetsPerPool(1).SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                         .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                         .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1).Build(device), "Creating the descriptor allocator");
    const VkDescriptorSet set = Take(sets.Allocate(layout), "Allocating the set");
    FRG::Descriptors::DescriptorWriter()
        .WriteImage(0, image.View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteAccelerationStructure(1, scene)
        .WriteBuffer(2, images.Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(device, set);
    auto code = Take(FRG::Shaders::LoadShaderCode(folder / "shader.comp", FRG::Shaders::ShaderStage::Compute), "Loading the shader");
    const auto reflected = Take(FRG::Shaders::ReflectSpirv(std::span<const uint32_t>(code.spirv)), "Reflecting the shader");
    const FRG::Pipelines::DispatchSize local{reflected.localSizeX, reflected.localSizeY, reflected.localSizeZ};
    auto pipeline = Take(FRG::Pipelines::ComputePipelineBuilder().SetShader(code).AddDescriptorSetLayout(layout)
                             .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0, 8).Build(device), "Building the compute pipeline");
    // The plan, for its groups: one invocation a pixel, 32 x 16 groups of 8 x 8, every dispatch.
    const FRG::PathTracing::PathTracerPlan plan = FRG::PathTracing::PlanPathTracer({W, H}, 1u, 1u, local);
    const FRG::Pipelines::DispatchSize groups = plan.groups;
    for (const std::string& m : FRG::Pipelines::ValidateDispatch(groups, local, FRG::Pipelines::QueryComputeLimits(device.PhysicalHandle())))
        Fail(m.c_str());

    if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
        // The fill, the bits of the float 1.0 in every word, finished before the first dispatch reads or writes the images.
        vkCmdFillBuffer(cb, images.Handle(), 0, VK_WHOLE_SIZE, 0x3F800000u);
        VkMemoryBarrier2 filled{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        filled.srcStageMask = VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT;
        filled.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        filled.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        filled.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        VkDependencyInfo fillDependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        fillDependency.memoryBarrierCount = 1;
        fillDependency.pMemoryBarriers = &filled;
        vkCmdPipelineBarrier2(cb, &fillDependency);
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set, 0, nullptr);
        // 8 frames of pass 0, then pass 1, five of pass 2 and pass 3; after each dispatch, its writes before the next one
        // reads or writes the images.
        VkMemoryBarrier2 between{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        between.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        between.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        between.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        between.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        dependency.memoryBarrierCount = 1;
        dependency.pMemoryBarriers = &between;
        auto dispatch = [&](uint32_t pass, uint32_t value) {          // value: the frame, the iteration, or the passes done
            const uint32_t pushed[2] = {pass, value};
            vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof pushed, pushed);
            vkCmdDispatch(cb, groups.x, groups.y, groups.z);
            vkCmdPipelineBarrier2(cb, &dependency);
        };
        for (uint32_t frame = 0; frame < 8; ++frame) dispatch(0, frame);
        dispatch(1, 0);
        for (uint32_t iteration = 0; iteration < 5; ++iteration) dispatch(2, iteration);
        dispatch(3, 5);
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

    for (VkAccelerationStructureKHR as : structures) destroyAs(d, as, nullptr);
    return 0;
}
//@@ end
