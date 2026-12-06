//@@ step 7
// Reference app: Lesson 154, capstone integration. Follows apps/lesson154/README.md against the engine's API: Lesson 146's
// scene through Lesson 147's camera, built as Lesson 152's app builds it; a host-visible buffer of 13 x 16,384 floats;
// shader.comp, the learner's; the references converged in submits of 64 frames; the real-time frames;
// and the README's three checks, direct light against exact values (within 0.5%), roulette against none (within
// 0.03%), each panel against the reference, logged; the first two judged; the frame written to --out.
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

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <functional>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

FRG_LOG_CATEGORY_FILE(Lesson154)

namespace {
template <typename T> T Take(FRG::Core::Result<T>&& r, const char* what) {
    if (!r) { FRG::Core::LogError() << LogCategory() << what << " failed: " << r.GetError() << FRG::Core::End(); std::exit(1); }
    return std::move(r).Value();
}
void Fail(const char* what) { FRG::Core::LogError() << LogCategory() << what << FRG::Core::End(); std::exit(1); }

} // namespace

int main(int argc, char** argv)
{
    const auto args = FRG::Core::Arguments("lesson154", "Capstone integration")
        .AddOption("out", "Where to write the frame", std::filesystem::path("frame.png")).SetShortName('o').ParseOrExit(argc, argv);
    const auto out = args.Get<std::filesystem::path>("out");
    const auto folder = std::filesystem::absolute(std::filesystem::path(argv[0])).parent_path().parent_path();
    constexpr uint32_t W = 256, H = 256, N = 128u * 128u, kBounces = 8, kRefFrames = 2048;   // four panels of 128 x 128

    // A device with ray queries: the three extensions, their features, and device addresses.
    auto instance = Take(FRG::Devices::InstanceBuilder().SetApplicationName("lesson154").SetValidation(true).Build(), "Creating the instance");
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

    // The images, 16,384 floats each: the frame's path, the depth, the normal (three), the mean, the mean square, the
    // history length, two colour and two variance images, and the reference. Host visible: the CPU divides the references
    // and writes one back.
    auto images = Take(FRG::Resources::BufferBuilder().SetSize(13 * N * 4).AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                           .SetMemory(FRG::GpuMemory::MemoryUsage::HostVisible).Build(device, allocator), "Creating the images");
    std::memset(images.MappedData(), 0, 13 * N * 4);
    float* floats = static_cast<float*>(images.MappedData());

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
                             .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0, 16).Build(device), "Building the compute pipeline");
    // The plan, for its groups: one invocation a pixel, 32 x 32 groups of 8 x 8, every dispatch.
    const FRG::PathTracing::PathTracerPlan plan = FRG::PathTracing::PlanPathTracer({W, H}, 1u, kBounces, local);
    const FRG::Pipelines::DispatchSize groups = plan.groups;
    for (const std::string& m : FRG::Pipelines::ValidateDispatch(groups, local, FRG::Pipelines::QueryComputeLimits(device.PhysicalHandle())))
        Fail(m.c_str());

    // One dispatch with its barrier: the shader's writes before the next dispatch reads or writes the images.
    VkMemoryBarrier2 between{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
    between.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    between.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
    between.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
    between.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
    VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.memoryBarrierCount = 1;
    dependency.pMemoryBarriers = &between;
    auto dispatch = [&](VkCommandBuffer cb, uint32_t pass, uint32_t value, uint32_t mode, uint32_t bounces) {
        const uint32_t pushed[4] = {pass, value, mode, bounces};
        vkCmdPushConstants(cb, pipeline.Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof pushed, pushed);
        vkCmdDispatch(cb, groups.x, groups.y, groups.z);
        vkCmdPipelineBarrier2(cb, &dependency);
    };
    // One submit: the frame GENERAL from the very first, since every pass binds it, the references' too; the host's
    // writes visible to the shader before, and the shader's to the host after.
    bool firstSubmit = true;
    auto submit = [&](const std::function<void(VkCommandBuffer)>& record) {
        if (!FRG::Commands::ImmediateSubmit(device, pool, [&](VkCommandBuffer cb) {
            if (firstSubmit) {   // every pass binds the output image, so it is GENERAL from the very first submit
                FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
                firstSubmit = false;
            }
            VkMemoryBarrier2 host{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
            host.srcStageMask = VK_PIPELINE_STAGE_2_HOST_BIT;
            host.srcAccessMask = VK_ACCESS_2_HOST_WRITE_BIT;
            host.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
            host.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
            VkDependencyInfo before{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
            before.memoryBarrierCount = 1;
            before.pMemoryBarriers = &host;
            vkCmdPipelineBarrier2(cb, &before);
            pipeline.Bind(cb);
            vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set, 0, nullptr);
            record(cb);
            FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_COPY_BIT,
                                       VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT);
        })) Fail("A submit failed");
    };
//@@ step 8
    // A converged reference: the mean of `frames` paths a pixel, 64 frames a submit, the shader summing into part 12.
    auto reference = [&](uint32_t mode, uint32_t bounces, uint32_t frames) {
        std::fill(floats + 12 * N, floats + 13 * N, 0.0f);
        for (uint32_t f0 = 0; f0 < frames; f0 += 64)
            submit([&](VkCommandBuffer cb) { for (uint32_t f = f0; f < std::min(frames, f0 + 64); ++f) dispatch(cb, 0, f, mode, bounces); });
        std::vector<float> r(floats + 12 * N, floats + 13 * N);
        for (float& x : r) x /= float(frames);
        return r;
    };

    // Checks 1 and 2, as the README gives them.
    const float kLights[32][4] = {
        {-2.9062f, 1.2000f, -2.0000f, 0.0900f},
        {-0.8438f, 1.6810f, 0.4721f, 1.1273f},
        {1.2188f, 2.1620f, -1.0557f, 0.8670f},
        {-2.7188f, 1.3430f, 1.4164f, 0.6543f},
        {-0.6562f, 1.8240f, -0.1115f, 0.4845f},
        {1.4062f, 2.3050f, -1.6393f, 0.3528f},
        {-2.5312f, 1.4860f, 0.8328f, 0.2542f},
        {-0.4688f, 1.9670f, -0.6950f, 0.1840f},
        {1.5938f, 2.4480f, 1.7771f, 0.1373f},
        {-2.3438f, 1.6290f, 0.2492f, 0.1094f},
        {-0.2812f, 2.1100f, -1.2786f, 0.0954f},
        {1.7812f, 1.2910f, 1.1935f, 0.0906f},
        {-2.1562f, 1.7720f, -0.3344f, 1.4033f},
        {-0.0938f, 2.2530f, -1.8622f, 1.0965f},
        {1.9688f, 1.4340f, 0.6099f, 0.8417f},
        {-1.9688f, 1.9150f, -0.9180f, 0.6339f},
        {0.0938f, 2.3960f, 1.5542f, 0.4685f},
        {2.1562f, 1.5770f, 0.0263f, 0.3405f},
        {-1.7812f, 2.0580f, -1.5016f, 0.2453f},
        {0.2812f, 1.2390f, 0.9706f, 0.1778f},
        {2.3438f, 1.7200f, -0.5573f, 0.1335f},
        {-1.5938f, 2.2010f, 1.9149f, 0.1073f},
        {0.4688f, 1.3820f, 0.3870f, 0.0945f},
        {2.5312f, 1.8630f, -1.1409f, 0.0904f},
        {-1.4062f, 2.3440f, 1.3313f, 1.3673f},
        {0.6562f, 1.5250f, -0.1966f, 1.0664f},
        {2.7188f, 2.0060f, -1.7245f, 0.8169f},
        {-1.2188f, 2.4870f, 0.7477f, 0.6140f},
        {0.8438f, 1.6680f, -0.7802f, 0.4528f},
        {2.9062f, 2.1490f, 1.6919f, 0.3287f},
        {-1.0312f, 1.3300f, 0.1641f, 0.2367f},
        {1.0312f, 1.8110f, -1.3638f, 0.1720f}};
    // Check 1: direct light only, converged, against the CPU's exact values through the same camera.
    using D3 = std::array<double, 3>;
    const D3 eye{0.3, 1.6, 2.2}, tgt{0.0, 0.2, 0.0};
    auto sub3 = [](D3 a, D3 b) { return D3{a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }; auto dot3 = [](D3 a, D3 b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
    auto nrm3 = [&](D3 a) { const double l = std::sqrt(dot3(a, a)); return D3{a[0] / l, a[1] / l, a[2] / l}; };
    auto crs3 = [](D3 a, D3 b) { return D3{a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; };
    const D3 fw = nrm3(sub3(tgt, eye)), rt = nrm3(crs3(fw, D3{0, 1, 0})), up = crs3(rt, fw); const double tf = std::tan(25.0 * 3.14159265358979 / 180.0);
    const double lo[3] = {-0.5, 0.25, -0.35}, hi[3] = {0.5, 0.55, 0.35};
    auto boxHit = [&](D3 o, D3 d, double tmin, double tmax) { double tn = tmin, tx = tmax;
        for (int a = 0; a < 3; ++a) { if (std::fabs(d[a]) < 1e-15) { if (o[a] < lo[a] || o[a] > hi[a]) return -1.0; continue; }
            double t0 = (lo[a] - o[a]) / d[a], t1 = (hi[a] - o[a]) / d[a]; if (t0 > t1) std::swap(t0, t1); tn = std::max(tn, t0); tx = std::min(tx, t1); }
        return tn <= tx ? tn : -1.0; };
    std::vector<float> exactDirect(N);
    for (uint32_t y = 0; y < 128; ++y) for (uint32_t x = 0; x < 128; ++x) {
        const double u = (2.0 * (x + 0.5) / 128 - 1) * tf, v = (1 - 2.0 * (y + 0.5) / 128) * tf;
        const D3 d = nrm3(D3{fw[0] + u * rt[0] + v * up[0], fw[1] + u * rt[1] + v * up[1], fw[2] + u * rt[2] + v * up[2]});
        double t = d[1] < 0 ? -eye[1] / d[1] : 1e30; D3 n{0, 1, 0}; bool onBox = false;
        const double tb = boxHit(eye, d, 1e-9, t); if (tb > 0) { t = tb; onBox = true; }
        const D3 p{eye[0] + d[0] * t, eye[1] + d[1] * t, eye[2] + d[2] * t};
        if (onBox) { const D3 q{(p[0]) / 0.5, (p[1] - 0.4) / 0.15, (p[2]) / 0.35}; const D3 a{std::fabs(q[0]), std::fabs(q[1]), std::fabs(q[2])};
            n = a[0] >= a[1] && a[0] >= a[2] ? D3{q[0] > 0 ? 1.0 : -1.0, 0, 0} : a[1] >= a[2] ? D3{0, q[1] > 0 ? 1.0 : -1.0, 0} : D3{0, 0, q[2] > 0 ? 1.0 : -1.0}; }
        double L = 0.0;
        for (int k = 0; k < 32; ++k) { const D3 l = sub3(D3{kLights[k][0], kLights[k][1], kLights[k][2]}, p); const double d2 = dot3(l, l), c = dot3(n, l);
            if (c <= 0) continue;
            if (!onBox && boxHit(p, l, 1e-9, 1.0) > 0) continue;               // a floor point hidden by the box
            L += 0.5 / 3.14159265358979 * kLights[k][3] * c / std::sqrt(d2) / d2; }
        exactDirect[y * 128 + x] = float(L); }
    { const std::vector<float> r = reference(1u, 1u, 256u); double e2 = 0, ms = 0, me = 0;
      for (uint32_t i = 0; i < N; ++i) { e2 += (r[i] - exactDirect[i]) * (r[i] - exactDirect[i]); ms += r[i]; me += exactDirect[i]; }
      std::printf("  check 1, direct light only, 256 paths a pixel, against exact: rms error %.4f;\n      means %.4f and %.4f (%+.2f%%)\n", std::sqrt(e2 / N), ms / N, me / N, (ms / me - 1) * 100);
      if (std::fabs(ms / me - 1) > 0.005) Fail("Check 1 failed: direct light is more than 0.5% from the exact values"); }
    // Check 2: converged references with and without Russian roulette.
    const std::vector<float> refRR = reference(1u, kBounces, kRefFrames), refNoRR = reference(3u, kBounces, kRefFrames);
    { double a = 0, b = 0, d2 = 0; for (uint32_t i = 0; i < N; ++i) { a += refRR[i]; b += refNoRR[i]; d2 += (refRR[i] - refNoRR[i]) * (refRR[i] - refNoRR[i]); }
      std::printf("  check 2, %u paths a pixel, up to 8 surfaces: mean with roulette %.4f,\n      without %.4f (%+.2f%%); rms difference per pixel %.4f\n", kRefFrames, a / N, b / N, (a / b - 1) * 100, std::sqrt(d2 / N));
      if (std::fabs(a / b - 1) > 0.0003) Fail("Check 2 failed: roulette changed the mean by more than 0.03%"); }
    std::copy(refRR.begin(), refRR.end(), floats + 12 * N);
//@@ step 7

    // The frames: 8 of one path a pixel; the prefiltered variance; three guided passes; the four panels composed.
    submit([&](VkCommandBuffer cb) {
        for (uint32_t f = 0; f < 8; ++f) dispatch(cb, 0, f, 0, kBounces);
        dispatch(cb, 1, 0, 0, kBounces);
        for (uint32_t it = 0; it < 3; ++it) dispatch(cb, 2, it, 0, kBounces);
        dispatch(cb, 3, 3, 0, kBounces);
        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        VkBufferImageCopy copy{};
        copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.imageExtent = {W, H, 1};
        vkCmdCopyImageToBuffer(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, readback.Handle(), 1, &copy);
    });
    if (!readback.Invalidate()) Fail("Reading the frame back failed");
    const auto* bytes = static_cast<const uint8_t*>(readback.MappedData());
    const std::vector<uint8_t> px(bytes, bytes + size_t(W) * H * 4);
//@@ step 8
    // Check 3: each panel against the converged reference.
    const char* names[3] = {"A one frame        ", "B 8 frames         ", "C 8 frames, denoised"};
    for (int pnl = 0; pnl < 3; ++pnl) { const uint32_t ox = pnl == 1 ? 128u : 0u, oy = pnl == 2 ? 128u : 0u; double e2 = 0, m = 0;
        for (uint32_t y = 0; y < 128; ++y) for (uint32_t x = 0; x < 128; ++x) { const double v = px[((oy + y) * W + ox + x) * 4] / 255.0, r = refRR[y * 128 + x]; e2 += (v - r) * (v - r); m += v; }
        double rm = 0; for (float r : refRR) rm += r;
        std::printf("  check 3, %s: error per pixel against the reference %.4f;\n      mean %.4f (reference %.4f)\n", names[pnl], std::sqrt(e2 / N), m / N, rm / N); }
//@@ step 7
    if (!frgapp::WritePng(out, px, W, H)) Fail("Could not write the frame");

    for (VkAccelerationStructureKHR as : structures) destroyAs(d, as, nullptr);
    return 0;
}
//@@ end
