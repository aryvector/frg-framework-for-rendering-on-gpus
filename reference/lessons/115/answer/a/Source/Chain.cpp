//@@ step 8
#include "Chain.hpp"

//@@ step 10
#include <Common/Maths.hpp>
//@@ step 11
#include <Core/Log.hpp>
//@@ step 8
#include <Framework/Steps.hpp>
//@@ step 13
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 11
#include <RayTracing/AccelerationInputs.hpp>
#include <Sync/Sync.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 8 until 13
constexpr VkClearColorValue kSky{{0.035f, 0.045f, 0.085f, 1.f}};   // the sky: the shader's kSky
//@@ step 10

// The link, in its own space: a torus around the z axis.
constexpr float    kMajor  = 0.5f;    // from the link's centre to the middle of its tube
constexpr float    kMinor  = 0.1f;    // the tube's radius
constexpr uint32_t kAround = 48u;     // quads around the ring
constexpr uint32_t kTube   = 24u;     // quads around the tube
//@@ step 12

// The chain: the links' centres on a circle in the xz plane, this far from one to the next.
constexpr float kSpacing = 0.7f;
//@@ step 13

// The camera.
constexpr float kEyeDistance = 4.6f;   // from the y axis
constexpr float kEyeHeight   = 2.6f;
constexpr float kFovY        = 45.f;   // degrees, top to bottom
constexpr float kNear        = 3.5f;
constexpr float kFar         = 7.5f;

constexpr uint32_t kGroup = 8u;   // the shader's local size, 8 x 8
//@@ step 10

// ---- The link's mesh (given in the README). ----

// The torus's points: kAround rings of kTube points each. Point (i, j) is at angle u = i / kAround of a turn around z
// and v = j / kTube of a turn around the tube.
std::vector<glm::vec3> TorusVertices()
{
    std::vector<glm::vec3> points;
    points.reserve(kAround * kTube);
    for (uint32_t i = 0u; i < kAround; ++i)
        for (uint32_t j = 0u; j < kTube; ++j)
        {
            const float u = 2.f * Common::kPi * static_cast<float>(i) / static_cast<float>(kAround);
            const float v = 2.f * Common::kPi * static_cast<float>(j) / static_cast<float>(kTube);
            const float fromAxis = kMajor + kMinor * std::cos(v);
            points.push_back({fromAxis * std::cos(u), fromAxis * std::sin(u), kMinor * std::sin(v)});
        }
    return points;
}

// Two triangles for each quad between ring i and the next, point j and the next; the last of each joins the first.
std::vector<uint32_t> TorusIndices()
{
    std::vector<uint32_t> indices;
    indices.reserve(kAround * kTube * 6u);
    for (uint32_t i = 0u; i < kAround; ++i)
        for (uint32_t j = 0u; j < kTube; ++j)
        {
            const uint32_t i1 = (i + 1u) % kAround, j1 = (j + 1u) % kTube;
            const uint32_t a = i * kTube + j, b = i1 * kTube + j, c = i1 * kTube + j1, d = i * kTube + j1;
            for (uint32_t k : {a, b, c, a, c, d}) indices.push_back(k);
        }
    return indices;
}
//@@ step 8
} // namespace

Chain::Chain() : App("Chain", "Torus links closed into a ring: one bottom level, an instance for each link")
{
    AddOption("links", "How many links: even, from 6 to 20", links_);
    AddOption("eye_angle", "Degrees the eye has gone around the chain", eyeAngle_);
}

Result<void> Chain::Setup()
{
    if (links_ < 6u || links_ > 20u || links_ % 2u != 0u)
        return Failed(ErrorCode::InvalidArgument, "--links must be even, from 6 to 20; it is " + std::to_string(links_));
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
             features.ComputeOperations()
                 .RequireExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_RAY_QUERY_EXTENSION_NAME)
                 .Require(&VkPhysicalDeviceAccelerationStructureFeaturesKHR::accelerationStructure)
                 .Require(&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery)
                 .Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress);
             return CreateDevice(std::move(features));
         }},
//@@ step 10
        {"link", [&] { return MakeLink(); }},
//@@ step 11
        {"bottom level", [&] { return BuildLink(); }},
//@@ step 12
        {"top level", [&] { return BuildChain(); }},
//@@ step 13
        {"picture", [&] { return MakePicture(); }},
        {"set", [&] { return MakeSet(); }},
        {"pipeline", [&] { return MakePipeline(); }},
//@@ step 8
    });
}
//@@ step 10

Result<void> Chain::MakeLink()
{
    const std::vector<glm::vec3> points  = TorusVertices();
    const std::vector<uint32_t>  indices = TorusIndices();
    vertexCount_ = static_cast<uint32_t>(points.size());
    indexCount_  = static_cast<uint32_t>(indices.size());
    // A build reads its inputs by their addresses: both usages, on both buffers.
    const VkBufferUsageFlags usage =
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const glm::vec3>(points), usage, "link vertices")
                        .MoveInto(vertices_);
        !made)
        return made;
    return Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(indices), usage, "link indices")
        .MoveInto(indices_);
}
//@@ step 11

Result<void> Chain::BuildStructure(VkAccelerationStructureTypeKHR type, const VkAccelerationStructureGeometryKHR& geometry,
                                   uint32_t primitives, Structure& out)
{
    const Devices::DeviceFunctions& vk = Functions();
    if (auto loaded = vk.Require("vkCmdBuildAccelerationStructuresKHR"); !loaded)
        return loaded;

    // 1. What is built, and how many bytes the device wants for it.
    VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
    info.type          = type;
    info.flags         = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
    info.mode          = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
    info.geometryCount = 1u;
    info.pGeometries   = &geometry;
    VkAccelerationStructureBuildSizesInfoKHR sizes{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
    vk.vkGetAccelerationStructureBuildSizesKHR(Device().Handle(), VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info,
                                               &primitives, &sizes);

    // 2. The buffer the structure lives in, and the structure on it.
    if (auto made = Resources::BufferBuilder()
                        .SetSize(sizes.accelerationStructureSize)
                        .AddUsage(VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR |
                                  VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
                        .Build(Device(), Allocator())
                        .MoveInto(out.storage);
        !made)
        return made;
    VkAccelerationStructureCreateInfoKHR create{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR};
    create.buffer = out.storage->Handle();
    create.size   = sizes.accelerationStructureSize;
    create.type   = type;
    Result<void> called = Core::Call("vkCreateAccelerationStructureKHR", [&] {
        return vk.vkCreateAccelerationStructureKHR(Device().Handle(), &create, nullptr, &out.handle);
    });
    if (!called)
        return called;
    out.bytes = sizes.accelerationStructureSize;

    // 3. Scratch memory for the build, at an address the device accepts: a multiple of its alignment.
    VkPhysicalDeviceAccelerationStructurePropertiesKHR limits{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR};
    VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
    properties.pNext = &limits;
    vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
    const VkDeviceSize alignment = limits.minAccelerationStructureScratchOffsetAlignment;
    auto scratch = Resources::BufferBuilder()
                       .SetSize(sizes.buildScratchSize + alignment)
                       .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                       .SetMemory(GpuMemory::MemoryUsage::DeviceLocal)
                       .Build(Device(), Allocator());
    if (!scratch)
        return scratch.GetError();
    auto scratchAddress = scratch->DeviceAddress();
    if (!scratchAddress)
        return scratchAddress.GetError();
    info.dstAccelerationStructure  = out.handle;
    info.scratchData.deviceAddress = RayTracing::AlignUp(*scratchAddress, alignment);

    // 4. The build, and a barrier after it: what it wrote, visible to the builds and the shaders that read it later.
    VkAccelerationStructureBuildRangeInfoKHR range{};
    range.primitiveCount = primitives;
    const VkAccelerationStructureBuildRangeInfoKHR* ranges = &range;
    if (auto built = Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
            vk.vkCmdBuildAccelerationStructuresKHR(cb, 1u, &info, &ranges);
            Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                                      VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
                                      VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR |
                                          VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                      VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
        });
        !built)
        return built;

    // 5. Where it is: what an instance names its bottom level by.
    VkAccelerationStructureDeviceAddressInfoKHR where{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
    where.accelerationStructure = out.handle;
    out.address = vk.vkGetAccelerationStructureDeviceAddressKHR(Device().Handle(), &where);
    return Ok();
}

Result<void> Chain::BuildLink()
{
    auto vertexAddress = vertices_->DeviceAddress();
    if (!vertexAddress)
        return vertexAddress.GetError();
    auto indexAddress = indices_->DeviceAddress();
    if (!indexAddress)
        return indexAddress.GetError();
    RayTracing::TriangleMeshDesc mesh;
    mesh.vertexAddress = *vertexAddress;
    mesh.vertexCount   = vertexCount_;
    mesh.vertexStride  = sizeof(glm::vec3);
    mesh.indexAddress  = *indexAddress;
    mesh.indexCount    = indexCount_;
    if (const auto problems = RayTracing::ValidateTriangles(mesh); !problems.empty())
        return Failed(ErrorCode::InvalidArgument, "the link's mesh: " + problems.front());
    const RayTracing::BlasGeometry link = RayTracing::DescribeTriangles(mesh);
    if (auto built = BuildStructure(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, link.geometry, link.range.primitiveCount,
                                    link_);
        !built)
        return built;
    LogInfo() << LogCategory() << "one link: " << link.range.primitiveCount << " triangles, a bottom level of " << link_.bytes
              << " bytes" << End();
    return Ok();
}
//@@ step 12

Result<void> Chain::BuildChain()
{
    // One record for each link: where it is, and which link it is.
    const float ringRadius = kSpacing / (2.f * std::sin(Common::kPi / static_cast<float>(links_)));
    std::vector<VkAccelerationStructureInstanceKHR> records;
    for (uint32_t i = 0u; i < links_; ++i)
    {
        const float     angle = 2.f * Common::kPi * static_cast<float>(i) / static_cast<float>(links_);
        const glm::vec3 centre{ringRadius * std::cos(angle), 0.f, ringRadius * std::sin(angle)};
        // Read from the right: an even link is first laid flat; every link is then turned about y, which points an upright
        // link's own z axis away from the chain's middle; then it is moved to its place.
        glm::mat4 place = glm::translate(glm::mat4(1.f), centre) *
                          glm::rotate(glm::mat4(1.f), Common::kPi / 2.f - angle, glm::vec3{0.f, 1.f, 0.f});
        if (i % 2u == 0u)
            place = place * glm::rotate(glm::mat4(1.f), Common::kPi / 2.f, glm::vec3{1.f, 0.f, 0.f});
        RayTracing::AsInstanceDesc desc;
        std::copy_n(glm::value_ptr(place), 16, desc.transform.begin());   // glm keeps a matrix column by column, as desc does
        desc.customIndex = i;
        desc.blas        = link_.address;
        const auto record = RayTracing::MakeInstance(desc);
        if (!record)
            return Failed(ErrorCode::InvalidArgument, "MakeInstance refused link " + std::to_string(i));
        records.push_back(*record);
    }
    // A build reads the records at an address that is a multiple of 16, and nothing promises a buffer's address is one:
    // the buffer is made 15 bytes larger than the records, and they go at its first address that is.
    const std::span<const VkAccelerationStructureInstanceKHR> all(records);
    if (auto made = Resources::BufferBuilder()
                        .SetSize(all.size_bytes() + 15u)
                        .AddUsage(VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |
                                  VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)
                        .SetMemory(GpuMemory::MemoryUsage::HostVisible)
                        .SetDebugName("link instances")
                        .Build(Device(), Allocator())
                        .MoveInto(instances_);
        !made)
        return made;
    auto start = instances_->DeviceAddress();
    if (!start)
        return start.GetError();
    const VkDeviceAddress address = RayTracing::AlignUp(*start, 16u);
    if (auto written = instances_->Write(std::as_bytes(all), address - *start); !written)
        return written;

    VkAccelerationStructureGeometryKHR geometry{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
    geometry.geometryType                          = VK_GEOMETRY_TYPE_INSTANCES_KHR;
    geometry.geometry.instances.sType              = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
    geometry.geometry.instances.data.deviceAddress = address;
    if (auto built = BuildStructure(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, geometry, links_, chain_); !built)
        return built;
    LogInfo() << LogCategory() << links_ << " links: a top level of " << chain_.bytes << " bytes" << End();
    return Ok();
}
//@@ step 13

Result<void> Chain::MakePicture()
{
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        .SetDebugName("picture")
        .Build(Device(), Allocator())
        .MoveInto(picture_);
}

Result<void> Chain::MakeSet()
{
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_COMPUTE_BIT)
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, picture_->View(), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteAccelerationStructure(1, chain_.handle)
        .Update(Device(), set_);
    return Ok();
}

Result<void> Chain::MakePipeline()
{
    groups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, {kGroup, kGroup, 1u});
    const auto problems =
        Pipelines::ValidateDispatch(groups_, {kGroup, kGroup, 1u}, Pipelines::QueryComputeLimits(Device().PhysicalHandle()));
    if (!problems.empty())
        return Failed(ErrorCode::NotSupported, problems.front());
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/chain.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Camera))
        .Build(Device())
        .MoveInto(pipeline_);
}
//@@ step 8

Result<void> Chain::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 13

    // The camera: where the eye is, what a rasteriser would multiply each vertex by, and its inverse for the shader.
    const float     around = glm::radians(eyeAngle_);
    const glm::vec3 eye{kEyeDistance * std::sin(around), kEyeHeight, kEyeDistance * std::cos(around)};
    const float     aspect = static_cast<float>(TargetWidth()) / static_cast<float>(TargetHeight());
    const glm::mat4 worldToClip =
        Common::Perspective(glm::radians(kFovY), aspect, kNear, kFar) * Common::LookAt(eye, glm::vec3{0.f});
    Camera camera{};
    camera.clipToWorld = glm::inverse(worldToClip);
    camera.links       = links_;

    // The shader writes the picture: in GENERAL, the layout a storage image is written in.
    const VkImage picture = picture_->Handle();
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
    pipeline_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Camera), &camera);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,
                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
//@@ step 8

//@@ step 8 until 13
    // The target: cleared to the sky, then left as the framework expects.
//@@ step 13
    // The picture onto the target, which is then left as the framework expects.
//@@ step 8
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
//@@ step 8 until 13
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kSky, 1u, &all);
//@@ step 13
    const VkOffset3D corner{static_cast<int32_t>(TargetWidth()), static_cast<int32_t>(TargetHeight()), 1};
    VkImageBlit blit{};
    blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.srcOffsets[1]  = corner;
    blit.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};
    blit.dstOffsets[1]  = corner;
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &blit,
                   VK_FILTER_NEAREST);
//@@ step 8
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}
//@@ step 11

Result<void> Chain::Cleanup()
{
    // The structures are Vulkan handles the app made itself: nothing else destroys them. Their buffers follow, as
    // members. Cleanup also runs after a Setup that failed, perhaps before there was a device: the device is asked for
    // only where a structure exists.
//@@ step 11 until 12
    for (Structure* s : {&link_})
//@@ step 12
    for (Structure* s : {&chain_, &link_})
//@@ step 11
        if (s->handle != VK_NULL_HANDLE)
        {
            Functions().vkDestroyAccelerationStructureKHR(Device().Handle(), s->handle, nullptr);
            s->handle = VK_NULL_HANDLE;
        }
    return Ok();
}
//@@ step 8

} // namespace Apps
//@@ end
