//@@ step 15
#include "Thrifty.hpp"

//@@ step 16
#include <Common/Maths.hpp>
#include <Common/Vertices.hpp>
//@@ step 15
#include <Core/Log.hpp>
#include <Framework/Steps.hpp>
//@@ step 16
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <RayTracing/AccelerationInputs.hpp>
//@@ step 15
#include <Resources/Image.hpp>
//@@ step 18
#include <Sync/Sync.hpp>
//@@ step 15

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
//@@ step 16
constexpr uint32_t kGroup   = 8u;     // every compute shader's local size, 8 x 8
//@@ step 15
constexpr uint32_t kTile    = 8u;     // a rate image texel covers 8 x 8 pixels: the learner's GPU's only texel size
constexpr uint32_t kPanel   = 256u;   // the column right of the view: the rates above, the verdicts below
//@@ step 16
constexpr uint32_t kPatches = 48u;    // the courtyard's patches: the task shader's one workgroup tests them all
//@@ step 17
constexpr uint32_t kListSlots     = 64u;   // the list's slots: every patch once, and room to spare
//@@ step 16
constexpr uint32_t kMeshVertices  = 25u;   // the most a mesh workgroup writes: a patch of 4 x 4 quads
constexpr uint32_t kMeshTriangles = 32u;
static_assert(sizeof(Thrifty::Scene) == 208u, "the shaders' Scene block is 208 bytes");
static_assert(sizeof(Thrifty::PatchRecord) == 80u, "the shaders' Patch record is 80 bytes");

constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;

// The courtyard: App A's patches, in App A's order.
struct Patch final
{
    glm::vec3 corner, across, down;
    uint32_t  quadsAcross, quadsDown, surface;
};

std::vector<Patch> CourtyardPatches()
{
    std::vector<Patch> patches;
    for (int row = 0; row < 6; ++row)
        for (int column = 0; column < 6; ++column)
            patches.push_back({{-12.f + 4.f * column, 0.f, -12.f + 4.f * row}, {0.f, 0.f, 4.f}, {4.f, 0.f, 0.f}, 4u, 4u, 0u});
    patches.push_back({{-3.f, 0.f, 3.f}, {0.f, 0.f, -6.f}, {0.f, 3.f, 0.f}, 4u, 2u, 1u});
    patches.push_back({{-3.f, 0.f, -3.f}, {6.f, 0.f, 0.f}, {0.f, 3.f, 0.f}, 4u, 2u, 2u});
    const auto box = [&](float x0, float z0, float x1, float z1, float h, uint32_t surface) {
        const float w = x1 - x0, d = z1 - z0;
        patches.push_back({{x1, 0.f, z1}, {0.f, 0.f, -d}, {0.f, h, 0.f}, 1u, 2u, surface});
        patches.push_back({{x0, 0.f, z0}, {0.f, 0.f, d}, {0.f, h, 0.f}, 1u, 2u, surface});
        patches.push_back({{x0, 0.f, z1}, {w, 0.f, 0.f}, {0.f, h, 0.f}, 1u, 2u, surface});
        patches.push_back({{x1, 0.f, z0}, {-w, 0.f, 0.f}, {0.f, h, 0.f}, 1u, 2u, surface});
        patches.push_back({{x0, h, z1}, {w, 0.f, 0.f}, {0.f, 0.f, -d}, 1u, 1u, surface});
    };
    box(0.3f, -1.5f, 1.5f, -0.3f, 2.0f, 3u);
    box(-1.7f, 0.3f, -0.7f, 1.3f, 0.8f, 4u);
    return patches;
}

const glm::vec3 kEye{5.0f, 3.6f, 6.5f};
const glm::vec3 kLookAt{-0.6f, 0.7f, -0.6f};
constexpr float kFovY = 50.0f;
const glm::vec3 kToSun = glm::normalize(glm::vec3{0.7f, 0.55f, -0.25f});
//@@ step 17

// The verdicts, as Lesson 112's harbour gives them.
enum Verdict : uint32_t
{
    Unchecked,
    Kept,
    Culled,
    Either,
    Missing,
    KeptThoughCulled,
    KeptTwice,
};
//@@ step 16

// One barrier on one image: its stage, access and layout before, and after.
void ImageBarrier(VkCommandBuffer cb, VkImage image, VkImageAspectFlags aspect, VkPipelineStageFlags2 srcStage,
                  VkAccessFlags2 srcAccess, VkImageLayout oldLayout, VkPipelineStageFlags2 dstStage,
                  VkAccessFlags2 dstAccess, VkImageLayout newLayout)
{
    VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
    b.srcStageMask        = srcStage;
    b.srcAccessMask       = srcAccess;
    b.dstStageMask        = dstStage;
    b.dstAccessMask       = dstAccess;
    b.oldLayout           = oldLayout;
    b.newLayout           = newLayout;
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image               = image;
    b.subresourceRange    = {aspect, 0u, 1u, 0u, 1u};
    VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
    dependency.imageMemoryBarrierCount = 1u;
    dependency.pImageMemoryBarriers    = &b;
    vkCmdPipelineBarrier2(cb, &dependency);
}
//@@ step 18

// Which pair a filter pass reads and writes: App A's.
uint32_t PairFor(uint32_t iteration) { return iteration == 0u ? 0u : 2u - iteration % 2u; }
//@@ step 15
} // namespace

Thrifty::Thrifty()
    : App("Thrifty", "App A's courtyard for less: meshlets culled by a task shader, checked; shading at rates")
{
//@@ step 20
    AddChoiceOption<Rates>("vrs", "Who applies the rates: the GPU if it can, or the light's fragment shader",
                           {{"auto", Rates::Auto}, {"emulate", Rates::Emulate}}, rates_, "auto");
//@@ step 15
    AddChoiceOption<Faults>("faults", "The culling's faults, made on purpose for the check to find",
                            {{"none", Faults::None}, {"planted", Faults::Planted}}, faults_, "none");
    AddOption("samples", "Bounce rays a pixel", samples_);
    AddOption("passes", "A-trous passes of the filter, 0 to 5", passes_);
}

Result<void> Thrifty::Setup()
{
    return RunSteps("Setup", {
//@@ step 16
        {"shaders", [&] { return LoadShaders(); }},
//@@ step 15
        {"device", [&] {
             const uint32_t width = Standard().width, height = Standard().height;
             if (height < 256u || height % kTile != 0u || width != height + kPanel)
                 return Result<void>(Failed(ErrorCode::InvalidArgument,
                                            "the height a multiple of 8, at least 256, and the width 256 more"));
             if (samples_ == 0u || passes_ > 5u)
                 return Result<void>(Failed(ErrorCode::InvalidArgument, "--samples at least 1, --passes 0 to 5"));
             view_ = height;
             Devices::DeviceFeatureSet features;
             features.GraphicsOperations()
                 .ComputeOperations()
                 .RequireExtension(VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME)
                 .RequireExtension(VK_KHR_RAY_QUERY_EXTENSION_NAME)
                 .RequireExtension(VK_EXT_MESH_SHADER_EXTENSION_NAME)
                 .Require(&VkPhysicalDeviceAccelerationStructureFeaturesKHR::accelerationStructure)
                 .Require(&VkPhysicalDeviceRayQueryFeaturesKHR::rayQuery)
                 .Require(&VkPhysicalDeviceVulkan12Features::bufferDeviceAddress)
                 .Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader)
                 .Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::taskShader);
//@@ step 19
             // The rate image is a storage image of one 8-bit unsigned integer, r8ui: an extended format.
             features.Require(&VkPhysicalDeviceFeatures::shaderStorageImageExtendedFormats);
//@@ step 20
             features.OptionalExtension(VK_KHR_FRAGMENT_SHADING_RATE_EXTENSION_NAME)
                 .Optional(&VkPhysicalDeviceFragmentShadingRateFeaturesKHR::attachmentFragmentShadingRate);
//@@ step 16
             // A local size the compiler writes as LocalSizeId needs maintenance4 (Lesson 89).
             const bool maintenance4 =
                 MeshShading::NeedsMaintenance4(taskCode_->spirv) || MeshShading::NeedsMaintenance4(meshCode_->spirv);
             if (maintenance4)
                 features.Require(&VkPhysicalDeviceVulkan13Features::maintenance4);
             LogInfo() << LogCategory() << "maintenance4 " << (maintenance4 ? "on" : "off") << End();
//@@ step 15
             return CreateDevice(std::move(features));
         }},
//@@ step 20
        {"rates", [&] { return ChooseRates(); }},
//@@ step 16
        {"scene", [&] { return BuildScene(); }},
        {"images", [&] { return MakeImages(); }},
        {"sets", [&] { return MakeSets(); }},
        {"pipelines", [&] { return MakePipelines(); }},
//@@ step 15
    });
}
//@@ step 16

// The task and mesh shaders compiled now, before there is a device: what their SPIR-V needs decides a feature.
Result<void> Thrifty::LoadShaders()
{
    if (auto loaded = Shaders::LoadShaderCode(ShaderPath("Shaders/gbuffer.task")).MoveInto(taskCode_); !loaded)
        return loaded;
    return Shaders::LoadShaderCode(ShaderPath("Shaders/gbuffer.mesh")).MoveInto(meshCode_);
}
//@@ step 20

Result<void> Thrifty::ChooseRates()
{
    // Lesson 102's choice: the GPU applies the rates if it has the extension and the feature, and takes a rate image
    // of 8 x 8 tiles.
    const char* why = "--vrs emulate";
    if (rates_ == Rates::Auto)
    {
        why = "VK_KHR_fragment_shading_rate not offered";
        if (Features().IsExtensionEnabled(VK_KHR_FRAGMENT_SHADING_RATE_EXTENSION_NAME) &&
            Features().IsEnabled(&VkPhysicalDeviceFragmentShadingRateFeaturesKHR::attachmentFragmentShadingRate))
        {
            VkPhysicalDeviceFragmentShadingRatePropertiesKHR limits{
                VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_PROPERTIES_KHR};
            VkPhysicalDeviceProperties2 properties{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2};
            properties.pNext = &limits;
            vkGetPhysicalDeviceProperties2(Device().PhysicalHandle(), &properties);
            const VkExtent2D least = limits.minFragmentShadingRateAttachmentTexelSize;
            const VkExtent2D most  = limits.maxFragmentShadingRateAttachmentTexelSize;
            deviceRates_ = least.width <= kTile && kTile <= most.width && least.height <= kTile && kTile <= most.height;
            why = "its rate image texels cannot be 8 x 8";
        }
    }
    if (deviceRates_)
        LogInfo() << LogCategory() << "rates: applied by the GPU (VK_KHR_fragment_shading_rate), tiles of " << kTile
                  << " x " << kTile << End();
    else
        LogInfo() << LogCategory() << "rates: emulated in the fragment shader (" << why << ")" << End();
    return Ok();
}
//@@ step 16

Result<void> Thrifty::BuildScene()
{
    // App A's mesh and records, for the bottom level the rays meet; and a record of each patch for the mesh shaders.
    std::vector<Common::Vertex3D> vertices;
    std::vector<uint32_t>         indices;
    std::vector<glm::vec4>        triangles;
    const std::vector<Patch>      patches = CourtyardPatches();
    for (const Patch& p : patches)
    {
        const glm::vec3 normal = glm::normalize(glm::cross(p.across, p.down));
        const uint32_t  first  = static_cast<uint32_t>(vertices.size());
        for (uint32_t j = 0u; j <= p.quadsDown; ++j)
            for (uint32_t i = 0u; i <= p.quadsAcross; ++i)
            {
                Common::Vertex3D v;
                v.position = p.corner + p.across * (static_cast<float>(i) / p.quadsAcross) +
                             p.down * (static_cast<float>(j) / p.quadsDown);
                v.normal   = normal;
                v.uv       = {static_cast<float>(p.surface), 0.f};
                vertices.push_back(v);
            }
        const uint32_t row = p.quadsAcross + 1u;
        for (uint32_t j = 0u; j < p.quadsDown; ++j)
            for (uint32_t i = 0u; i < p.quadsAcross; ++i)
            {
                const uint32_t a = first + j * row + i, b = a + 1u, c = b + row, d = a + row;
                indices.insert(indices.end(), {a, b, c, a, c, d});
                triangles.push_back(glm::vec4(normal, static_cast<float>(p.surface)));
                triangles.push_back(glm::vec4(normal, static_cast<float>(p.surface)));
            }
        // The patch's bounding sphere: its middle, and half its diagonal.
        const glm::vec3 middle = p.corner + 0.5f * (p.across + p.down);
        const float     radius = 0.5f * glm::length(p.across + p.down);
        patchRecords_.push_back({glm::vec4(p.corner, 0.f), glm::vec4(p.across, static_cast<float>(p.quadsAcross)),
                                 glm::vec4(p.down, static_cast<float>(p.quadsDown)),
                                 glm::vec4(normal, static_cast<float>(p.surface)), glm::vec4(middle, radius)});
    }
    if (patchRecords_.size() != kPatches)
        return Failed(ErrorCode::InvalidArgument, "the courtyard must have 48 patches");

    const VkBufferUsageFlags input =
        VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    auto vertexBuffer = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(vertices), input);
    if (!vertexBuffer)
        return vertexBuffer.GetError();
    auto indexBuffer = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(indices), input);
    if (!indexBuffer)
        return indexBuffer.GetError();
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const glm::vec4>(triangles),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "triangles")
                        .MoveInto(triangles_);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const PatchRecord>(patchRecords_),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "patches")
                        .MoveInto(patchBuffer_);
        !made)
        return made;
    auto vertexAddress = vertexBuffer->DeviceAddress();
    if (!vertexAddress)
        return vertexAddress.GetError();
    auto indexAddress = indexBuffer->DeviceAddress();
    if (!indexAddress)
        return indexAddress.GetError();
    RayTracing::TriangleMeshDesc desc;
    desc.vertexAddress = *vertexAddress;
    desc.vertexCount   = static_cast<uint32_t>(vertices.size());
    desc.vertexStride  = sizeof(Common::Vertex3D);
    desc.indexAddress  = *indexAddress;
    desc.indexCount    = static_cast<uint32_t>(indices.size());
    if (const auto problems = RayTracing::ValidateTriangles(desc); !problems.empty())
        return Failed(ErrorCode::InvalidArgument, "the courtyard: " + problems.front());
    const RayTracing::BlasGeometry geometry = RayTracing::DescribeTriangles(desc);
    if (auto built = RayTracing::BuildBottomLevel(Device(), Allocator(), SetupPool(), Functions(),
                                                  std::span(&geometry, 1u), "patches")
                         .MoveInto(patches_);
        !built)
        return built;
    RayTracing::AsInstanceDesc instance;
    const glm::mat4 identity(1.f);
    std::copy_n(glm::value_ptr(identity), 16, instance.transform.begin());
    instance.blas = patches_->Address();
    const auto record = RayTracing::MakeInstance(instance);
    if (!record)
        return Failed(ErrorCode::InvalidArgument, "MakeInstance refused the courtyard");
    if (auto built = RayTracing::BuildTopLevel(Device(), Allocator(), SetupPool(), Functions(),
                                               std::span<const VkAccelerationStructureInstanceKHR>(&*record, 1u), "scene")
                         .MoveInto(scene_);
        !built)
        return built;

    // The scene block: the camera, the sun, and the view's six planes (Lesson 85): rows of the matrix, each divided by
    // the length of its first three numbers.
    Scene scene{};
    scene.viewProjection = Common::Perspective(glm::radians(kFovY), 1.0f, 0.1f, 100.0f) * Common::LookAt(kEye, kLookAt);
    scene.eye            = glm::vec4(kEye, 1.0f);
    scene.toSun          = glm::vec4(kToSun, 0.0f);
    scene.samples        = samples_;
    scene.view           = view_;
//@@ step 17
    scene.faults         = faults_ == Faults::Planted ? 1u : 0u;
//@@ step 16
    const glm::mat4& m   = scene.viewProjection;
    const auto row = [&](int r) { return glm::vec4(m[0][r], m[1][r], m[2][r], m[3][r]); };
    const glm::vec4 rows[6] = {row(3) + row(0), row(3) - row(0), row(3) + row(1), row(3) - row(1), row(2), row(3) - row(2)};
    for (int k = 0; k < 6; ++k)
    {
        scene.planes[k] = rows[k] / glm::length(glm::vec3(rows[k]));
//@@ step 17
        planes_[k]      = glm::dvec4(scene.planes[k]);
//@@ step 16
    }
//@@ step 16 until 17
    LogInfo() << LogCategory() << "the courtyard: " << kPatches << " patches, " << indices.size() / 3u << " triangles"
              << End();
    return Resources::HostBuffer(Device(), Allocator(), std::span<const Scene>(&scene, 1),
                                 VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, "scene")
        .MoveInto(block_);
//@@ step 17
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Scene>(&scene, 1),
                                          VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, "scene")
                        .MoveInto(block_);
        !made)
        return made;

    // The list the task shader writes (a count, three words of padding, a slot each), and the verdicts the CPU writes.
    const std::vector<uint32_t> list(4u + kListSlots, 0u), verdicts(kPatches, Unchecked);
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(list),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, "list")
                        .MoveInto(list_);
        !made)
        return made;
    LogInfo() << LogCategory() << "the courtyard: " << kPatches << " patches, " << indices.size() / 3u
              << " triangles; faults " << (faults_ == Faults::Planted ? "planted" : "none") << End();
    return Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(verdicts),
                                 VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "verdicts")
        .MoveInto(verdicts_);
//@@ step 16
}

Result<void> Thrifty::MakeImages()
{
    const auto image = [&](uint32_t width, uint32_t height, VkFormat format, VkImageUsageFlags usage, const char* name,
                           std::optional<Resources::Image>& out) {
        return Resources::ImageBuilder()
            .SetExtent(width, height)
            .SetFormat(format)
            .AddUsage(usage)
            .SetDebugName(name)
            .Build(Device(), Allocator())
            .MoveInto(out);
    };
    const VkImageUsageFlags colour  = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_STORAGE_BIT;
    const VkImageUsageFlags storage = VK_IMAGE_USAGE_STORAGE_BIT;
    if (auto made = image(view_, view_, VK_FORMAT_R8G8B8A8_UNORM, colour, "albedo", albedo_); !made)
        return made;
    if (auto made = image(view_, view_, VK_FORMAT_R32G32B32A32_SFLOAT, colour, "position", position_); !made)
        return made;
    if (auto made = image(view_, view_, VK_FORMAT_R16G16B16A16_SFLOAT, colour, "normal", normal_); !made)
        return made;
    if (auto made = image(view_, view_, kDepthFormat, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, "depth", depth_); !made)
        return made;
//@@ step 18
    if (auto made = image(view_, view_, VK_FORMAT_R16G16B16A16_SFLOAT, storage, "bounce", bounce_); !made)
        return made;
    if (auto made = image(view_, view_, VK_FORMAT_R16G16B16A16_SFLOAT, storage, "ping", ping_); !made)
        return made;
    if (auto made = image(view_, view_, VK_FORMAT_R16G16B16A16_SFLOAT, storage, "pong", pong_); !made)
        return made;
    if (auto made = image(view_, view_, VK_FORMAT_R8G8B8A8_UNORM, colour, "lit", lit_); !made)
        return made;
//@@ step 19
    tiles_ = {(view_ + kTile - 1u) / kTile, (view_ + kTile - 1u) / kTile};
//@@ step 19 until 20
    const VkImageUsageFlags rateUsage = storage;
//@@ step 20
    VkImageUsageFlags rateUsage = storage;
    if (deviceRates_)
        rateUsage |= VK_IMAGE_USAGE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR;
//@@ step 19
    if (auto made = image(tiles_.width, tiles_.height, VK_FORMAT_R8_UINT, rateUsage, "rates", rateImage_); !made)
        return made;
//@@ step 16
    return image(TargetWidth(), TargetHeight(), VK_FORMAT_R8G8B8A8_UNORM,
                 VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, "picture", picture_);
}

Result<void> Thrifty::MakeSets()
{
    // Set 0: App A's bindings 0 to 8 (the rates where App A had the sunlight), then this app's own. Set 1: App A's
    // pairs. Every binding is seen by every stage that runs here.
    const VkShaderStageFlags every = VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT |
                                     VK_SHADER_STAGE_TASK_BIT_EXT | VK_SHADER_STAGE_MESH_BIT_EXT;
    Descriptors::DescriptorSetLayoutBuilder layout;
    layout.AddBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, every)
        .AddBinding(1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, every)
        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, every)
        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, every)
        .AddBinding(4, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, every)
        .AddBinding(5, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, every)
        .AddBinding(8, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, every)
        .AddBinding(10, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, every);
//@@ step 17
    layout.AddBinding(11, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, every).AddBinding(12, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, every);
//@@ step 18
    layout.AddBinding(7, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, every).AddBinding(9, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, every);
//@@ step 19
    layout.AddBinding(6, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, every);
//@@ step 16
    if (auto made = layout.Build(Device()).MoveInto(setLayout_); !made)
        return made;
//@@ step 18
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, every)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, every)
                        .Build(Device())
                        .MoveInto(pairLayout_);
        !made)
        return made;
//@@ step 16
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(4)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 7)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    const auto storage = [](const std::optional<Resources::Image>& image) { return image->View(); };
    Descriptors::DescriptorWriter writer;
    writer.WriteBuffer(0, block_->Handle(), 0u, sizeof(Scene), VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER)
        .WriteAccelerationStructure(1, scene_->Handle())
        .WriteBuffer(2, triangles_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteImage(3, storage(albedo_), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteImage(4, storage(position_), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteImage(5, storage(normal_), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteImage(8, storage(picture_), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteBuffer(10, patchBuffer_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
//@@ step 17
    writer.WriteBuffer(11, list_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(12, verdicts_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
//@@ step 18
    writer.WriteImage(7, storage(bounce_), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .WriteImage(9, storage(lit_), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);
//@@ step 19
    writer.WriteImage(6, storage(rateImage_), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);
//@@ step 16
    writer.Update(Device(), set_);
//@@ step 18
    const std::optional<Resources::Image>* pair[3][2] = {{&bounce_, &ping_}, {&ping_, &pong_}, {&pong_, &ping_}};
    for (uint32_t k = 0u; k < 3u; ++k)
    {
        if (auto made = sets_->Allocate(*pairLayout_).MoveInto(pairs_[k]); !made)
            return made;
        Descriptors::DescriptorWriter()
            .WriteImage(0, storage(*pair[k][0]), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .WriteImage(1, storage(*pair[k][1]), VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
            .Update(Device(), pairs_[k]);
    }
//@@ step 16
    return Ok();
}

Result<void> Thrifty::MakePipelines()
{
    // The mesh shaders' limits on this GPU, and the draw's function.
    const MeshShading::MeshSupport support = MeshShading::QueryMeshSupport(Device().PhysicalHandle());
    if (support.limits.maxMeshOutputVertices < kMeshVertices || support.limits.maxMeshOutputPrimitives < kMeshTriangles)
        return Failed(ErrorCode::NotSupported, "this GPU's mesh shaders cannot write a patch of 4 x 4 quads");
    if (auto found = Functions().Require("vkCmdDrawMeshTasksEXT"); !found)
        return found;

    // The G-buffer, drawn by a task shader, a mesh shader and App A's fragment shader.
    stages_.task     = true;
    stages_.mesh     = true;
    stages_.fragment = true;
    if (const auto problems = MeshShading::ValidateMeshStages(stages_); !problems.empty())
        return Failed(ErrorCode::InvalidArgument, problems.front());
    if (auto made = Pipelines::GraphicsPipelineBuilder()
                        .AddShader(*taskCode_)
                        .AddShader(*meshCode_)
                        .AddShader(ShaderPath("Shaders/gbuffer.frag"))
                        .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM)
                        .AddColorAttachment(VK_FORMAT_R32G32B32A32_SFLOAT)
                        .AddColorAttachment(VK_FORMAT_R16G16B16A16_SFLOAT)
                        .SetDepthFormat(kDepthFormat)
                        .SetDepthTest(true, VK_COMPARE_OP_LESS)
                        .SetDepthWrite(true)
                        .SetCullMode(Pipelines::CullMode::None)
                        .AddDescriptorSetLayout(*setLayout_)
                        .SetDebugName("G-buffer")
                        .Build(Device())
                        .MoveInto(gbuffer_);
        !made)
        return made;
//@@ step 18

    // The light: one triangle over the view, its fragment shader at the tiles' rates.
    Pipelines::GraphicsPipelineBuilder light;
    light.AddShader(ShaderPath("Shaders/light.vert"))
        .AddColorAttachment(VK_FORMAT_R8G8B8A8_UNORM)
        .SetCullMode(Pipelines::CullMode::None)
        .AddDescriptorSetLayout(*setLayout_)
        .AddDescriptorSetLayout(*pairLayout_)
        .SetDebugName("light");
//@@ step 18 until 20
    light.AddShader(ShaderPath("Shaders/light.frag"));
//@@ step 20
    if (deviceRates_)
    {
        // The GPU's rates: the pipeline's own rate 1 x 1, kept, then replaced by the attachment's (the rate image).
        shadingRate_ = {VK_STRUCTURE_TYPE_PIPELINE_FRAGMENT_SHADING_RATE_STATE_CREATE_INFO_KHR};
        shadingRate_.fragmentSize   = {1u, 1u};
        shadingRate_.combinerOps[0] = VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR;
        shadingRate_.combinerOps[1] = VK_FRAGMENT_SHADING_RATE_COMBINER_OP_REPLACE_KHR;
        light.AddShader(ShaderPath("Shaders/light.frag"), Shaders::ShaderStage::Fragment, {{"DEVICE_RATES", "1"}})
            .AddFlags(VK_PIPELINE_CREATE_RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR)
            .AddExtensionStruct(&shadingRate_);
    }
    else
        light.AddShader(ShaderPath("Shaders/light.frag"));
//@@ step 18
    if (auto made = light.Build(Device()).MoveInto(light_); !made)
        return made;
//@@ step 16

    // The compute passes: the rates, App A's bounce and filter, and the panel.
    const Pipelines::DispatchSize local{kGroup, kGroup, 1u};
    const Pipelines::ComputeLimits limits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    pictureGroups_ = Pipelines::DispatchFor({TargetWidth(), TargetHeight(), 1u}, local);
//@@ step 18
    viewGroups_    = Pipelines::DispatchFor({view_, view_, 1u}, local);
//@@ step 19
    tileGroups_    = Pipelines::DispatchFor({tiles_.width, tiles_.height, 1u}, local);
//@@ step 16 until 18
    for (const Pipelines::DispatchSize& groups : {pictureGroups_})
//@@ step 18 until 19
    for (const Pipelines::DispatchSize& groups : {pictureGroups_, viewGroups_})
//@@ step 19
    for (const Pipelines::DispatchSize& groups : {pictureGroups_, viewGroups_, tileGroups_})
//@@ step 16
        if (const auto problems = Pipelines::ValidateDispatch(groups, local, limits); !problems.empty())
            return Failed(ErrorCode::NotSupported, problems.front());
    const auto build = [&](const char* shader, uint32_t pushBytes, std::optional<Pipelines::Pipeline>& out) {
        Pipelines::ComputePipelineBuilder builder;
//@@ step 16 until 18
        builder.SetShader(ShaderPath(shader)).AddDescriptorSetLayout(*setLayout_);
//@@ step 18
        builder.SetShader(ShaderPath(shader)).AddDescriptorSetLayout(*setLayout_).AddDescriptorSetLayout(*pairLayout_);
//@@ step 16
        if (pushBytes > 0u)
            builder.AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, pushBytes);
        return builder.Build(Device()).MoveInto(out);
    };
//@@ step 16 until 18
    return build("Shaders/panel.comp", 0u, panel_);
//@@ step 18 until 19
    return build("Shaders/bounce.comp", 0u, trace_) && build("Shaders/filter.comp", sizeof(FilterPass), filter_) &&
           build("Shaders/panel.comp", 0u, panel_);
//@@ step 19
    return build("Shaders/rates.comp", 0u, decide_) && build("Shaders/bounce.comp", 0u, trace_) &&
           build("Shaders/filter.comp", sizeof(FilterPass), filter_) && build("Shaders/panel.comp", 0u, panel_);
//@@ step 16
}
//@@ step 17

// The check, Lesson 112's: the list the frame before left, against the CPU's own test of every patch. A patch's
// sphere is outside a plane when the plane's sum at its middle is below minus its radius; the sum is worked out in
// double from the same float numbers the task shader has, with a band of 10 u times the sum of its terms' sizes
// (u = 2^-24) where the shader's float arithmetic may decide either way: the shader declares no rounding mode, so each
// of its multiplies and adds may be off by a whole float step, 2 u of its result.
void Thrifty::CheckList(uint32_t frame)
{
    std::array<uint32_t, kPatches> verdicts{};
    if (frame > 0u)
    {
        (void)list_->Invalidate();
        const uint32_t* words = static_cast<const uint32_t*>(list_->MappedData());
        const uint32_t  count = std::min(words[0], kListSlots);
        std::array<uint32_t, kPatches> times{};
        uint32_t strangers = 0u;
        for (uint32_t s = 0u; s < count; ++s)
        {
            const uint32_t id = words[4u + s];
            if (id < kPatches)
                ++times[id];
            else
                ++strangers;
        }
        const double u = std::ldexp(1.0, -24);
        uint32_t keep = 0u, cull = 0u, either = 0u;
        std::string faults;
        for (uint32_t k = 0u; k < kPatches; ++k)
        {
            const glm::dvec4 bound(patchRecords_[k].bound);
            bool culled = false, sure = true;
            for (const glm::dvec4& q : planes_)
            {
                const double terms[5] = {q.x * bound.x, q.y * bound.y, q.z * bound.z, q.w, bound.w};
                double margin = 0.0, size = 0.0;
                for (const double t : terms)
                {
                    margin += t;
                    size += std::abs(t);
                }
                const double band = 10.0 * u * size;
                if (margin < -band)
                    culled = true;
                else if (margin <= band)
                    sure = false;
            }
            const uint32_t reference = culled ? Culled : (sure ? Kept : Either);
            keep += reference == Kept;
            cull += reference == Culled;
            either += reference == Either;
            uint32_t verdict = reference;
            if (times[k] >= 2u)
                verdict = KeptTwice;
            else if (reference == Kept && times[k] == 0u)
                verdict = Missing;
            else if (reference == Culled && times[k] == 1u)
                verdict = KeptThoughCulled;
            verdicts[k] = verdict;
            if (verdict >= Missing)
                faults += " patch " + std::to_string(k) +
                          (verdict == Missing ? " missing;" : verdict == KeptThoughCulled ? " kept though culled;" : " kept twice;");
        }
        LogInfo() << LogCategory() << "frame " << frame - 1u << "'s list: " << count << " slots"
                  << (strangers > 0u ? ", " + std::to_string(strangers) + " naming no patch" : std::string())
                  << "; the reference: " << keep << " keep, " << cull << " cull, " << either << " either;"
                  << (faults.empty() ? std::string(" no fault") : faults) << End();
    }
    (void)verdicts_->Write(std::as_bytes(std::span(verdicts)));
    (void)verdicts_->Flush();
}
//@@ step 15

Result<void> Thrifty::ExecuteIteration(Frame& frame)
{
//@@ step 15 until 16
    // A dark grey frame, until the courtyard is drawn.
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue grey{{0.1f, 0.1f, 0.1f, 1.f}};
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &grey, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
//@@ step 17
    CheckList(static_cast<uint32_t>(frame.Index()));
//@@ step 16
    const uint32_t index = static_cast<uint32_t>(frame.Index());
    if (auto written = block_->Write(std::as_bytes(std::span(&index, 1)), offsetof(Scene, frame)); !written)
        return written;
    if (auto flushed = block_->Flush(); !flushed)
        return flushed;

    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
    const VkImageAspectFlags colourAspect = VK_IMAGE_ASPECT_COLOR_BIT;
//@@ step 16 until 18
    const auto compute = [&](const Pipelines::Pipeline& pipeline) {
        pipeline.Bind(cb);
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 1, &set_, 0, nullptr);
    };
//@@ step 18
    const auto compute = [&](const Pipelines::Pipeline& pipeline, uint32_t pair) {
        pipeline.Bind(cb);
        const VkDescriptorSet sets[2] = {set_, pairs_[pair]};
        vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline.Layout(), 0, 2, sets, 0, nullptr);
    };
    const auto computeToCompute = [&] {
        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    };
//@@ step 17

    // 1. The list's count to 0, before the task shader adds to it.
    vkCmdFillBuffer(cb, list_->Handle(), 0u, sizeof(uint32_t), 0u);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_TASK_SHADER_BIT_EXT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
//@@ step 16

    // 2. The G-buffer, by the task and mesh shaders: one task workgroup tests the 48 patches.
    for (const std::optional<Resources::Image>* image : {&albedo_, &position_, &normal_})
        ImageBarrier(cb, (*image)->Handle(), colourAspect, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                     VK_IMAGE_LAYOUT_UNDEFINED, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                     VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    ImageBarrier(cb, depth_->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                 VK_IMAGE_LAYOUT_UNDEFINED,
                 VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                 VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                 VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
    std::array<VkRenderingAttachmentInfo, 3> colour{};
    const std::optional<Resources::Image>* targets[3] = {&albedo_, &position_, &normal_};
    for (uint32_t k = 0u; k < 3u; ++k)
    {
        colour[k]             = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        colour[k].imageView   = (*targets[k])->View();
        colour[k].imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colour[k].loadOp      = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colour[k].storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    }
    colour[1].clearValue.color = {{0.f, 0.f, 0.f, -1.f}};   // the sky: surface -1
    VkRenderingAttachmentInfo depth{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    depth.imageView               = depth_->View();
    depth.imageLayout             = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
    depth.loadOp                  = VK_ATTACHMENT_LOAD_OP_CLEAR;
    depth.storeOp                 = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depth.clearValue.depthStencil = {1.f, 0u};
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = {{0, 0}, {view_, view_}};
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 3u;
    rendering.pColorAttachments    = colour.data();
    rendering.pDepthAttachment     = &depth;
    vkCmdBeginRendering(cb, &rendering);
    gbuffer_->Bind(cb);
    const VkViewport viewport{0.f, 0.f, static_cast<float>(view_), static_cast<float>(view_), 0.f, 1.f};
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &rendering.renderArea);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, gbuffer_->Layout(), 0, 1, &set_, 0, nullptr);
    Functions().vkCmdDrawMeshTasksEXT(cb, 1u, 1u, 1u);
    vkCmdEndRendering(cb);
//@@ step 17
    Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_TASK_SHADER_BIT_EXT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
//@@ step 16
    for (const std::optional<Resources::Image>* image : {&albedo_, &position_, &normal_})
        ImageBarrier(cb, (*image)->Handle(), colourAspect, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                     VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                     VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                     VK_ACCESS_2_SHADER_STORAGE_READ_BIT, VK_IMAGE_LAYOUT_GENERAL);
//@@ step 18

    // 3. The rates, the bounce and its filter: compute passes, App A's but for the rates.
//@@ step 18 until 19
    for (const std::optional<Resources::Image>* image : {&bounce_, &ping_, &pong_})
//@@ step 19
    for (const std::optional<Resources::Image>* image : {&rateImage_, &bounce_, &ping_, &pong_})
//@@ step 18
        ImageBarrier(cb, (*image)->Handle(), colourAspect, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE,
                     VK_IMAGE_LAYOUT_UNDEFINED, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                     VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                     VK_IMAGE_LAYOUT_GENERAL);
//@@ step 19
    compute(*decide_, 0u);
    vkCmdDispatch(cb, tileGroups_.x, tileGroups_.y, tileGroups_.z);
//@@ step 18
    compute(*trace_, 0u);
    vkCmdDispatch(cb, viewGroups_.x, viewGroups_.y, viewGroups_.z);
    for (uint32_t i = 0u; i < passes_; ++i)
    {
        computeToCompute();
        compute(*filter_, PairFor(i));
        const FilterPass pass{i, 1u << i};
        vkCmdPushConstants(cb, filter_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(pass), &pass);
        vkCmdDispatch(cb, viewGroups_.x, viewGroups_.y, viewGroups_.z);
    }

    // 4. The light, at the tiles' rates: the filtered bounce and the rates to the fragment shader.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
//@@ step 20
    if (deviceRates_)
        ImageBarrier(cb, rateImage_->Handle(), colourAspect, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                     VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_IMAGE_LAYOUT_GENERAL,
                     VK_PIPELINE_STAGE_2_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR,
                     VK_ACCESS_2_FRAGMENT_SHADING_RATE_ATTACHMENT_READ_BIT_KHR,
                     VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR);
//@@ step 18
    ImageBarrier(cb, lit_->Handle(), colourAspect, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, VK_IMAGE_LAYOUT_UNDEFINED,
                 VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                 VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo litColour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    litColour.imageView   = lit_->View();
    litColour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    litColour.loadOp      = VK_ATTACHMENT_LOAD_OP_DONT_CARE;   // the triangle covers every pixel
    litColour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo lighting{VK_STRUCTURE_TYPE_RENDERING_INFO};
    lighting.renderArea           = {{0, 0}, {view_, view_}};
    lighting.layerCount           = 1u;
    lighting.colorAttachmentCount = 1u;
    lighting.pColorAttachments    = &litColour;
//@@ step 20
    VkRenderingFragmentShadingRateAttachmentInfoKHR rateAttachment{
        VK_STRUCTURE_TYPE_RENDERING_FRAGMENT_SHADING_RATE_ATTACHMENT_INFO_KHR};
    if (deviceRates_)
    {
        rateAttachment.imageView                      = rateImage_->View();
        rateAttachment.imageLayout                    = VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR;
        rateAttachment.shadingRateAttachmentTexelSize = {kTile, kTile};
        lighting.pNext                                = &rateAttachment;
    }
//@@ step 18
    vkCmdBeginRendering(cb, &lighting);
    light_->Bind(cb);
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &lighting.renderArea);
    const VkDescriptorSet lightSets[2] = {set_, pairs_[PairFor(passes_)]};
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, light_->Layout(), 0, 2, lightSets, 0, nullptr);
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
    vkCmdEndRendering(cb);
//@@ step 16

    // 5. The panel: the lit view, the rates and the verdicts, into the picture; then onto the target.
//@@ step 18
    ImageBarrier(cb, lit_->Handle(), colourAspect, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                 VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                 VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT, VK_IMAGE_LAYOUT_GENERAL);
//@@ step 20
    if (deviceRates_)
        ImageBarrier(cb, rateImage_->Handle(), colourAspect,
                     VK_PIPELINE_STAGE_2_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR, VK_ACCESS_2_NONE,
                     VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                     VK_ACCESS_2_SHADER_STORAGE_READ_BIT, VK_IMAGE_LAYOUT_GENERAL);
//@@ step 16
    const VkImage picture = picture_->Handle();
    ImageBarrier(cb, picture, colourAspect, VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, VK_IMAGE_LAYOUT_UNDEFINED,
                 VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_IMAGE_LAYOUT_GENERAL);
//@@ step 16 until 18
    compute(*panel_);
//@@ step 18
    compute(*panel_, 0u);
//@@ step 16
    vkCmdDispatch(cb, pictureGroups_.x, pictureGroups_.y, pictureGroups_.z);
    Resources::TransitionImage(cb, picture, colourAspect, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    const VkImage target = frame.Target().Image();
    Resources::TransitionImage(cb, target, colourAspect, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkOffset3D corner{static_cast<int32_t>(TargetWidth()), static_cast<int32_t>(TargetHeight()), 1};
    VkImageBlit blit{};
    blit.srcSubresource = {colourAspect, 0u, 0u, 1u};
    blit.srcOffsets[1]  = corner;
    blit.dstSubresource = {colourAspect, 0u, 0u, 1u};
    blit.dstOffsets[1]  = corner;
    vkCmdBlitImage(cb, picture, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u,
                   &blit, VK_FILTER_NEAREST);
    Resources::TransitionImage(cb, target, colourAspect, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
//@@ step 15
}

} // namespace Apps
//@@ end
