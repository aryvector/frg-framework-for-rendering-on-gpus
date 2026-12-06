//@@ step 8
#include "Marbles.hpp"

//@@ step 13
#include <Commands/Command.hpp>
//@@ step 10
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Core/Log.hpp>
//@@ step 13
#include <Descriptors/BindlessTable.hpp>
//@@ step 8
#include <Framework/Steps.hpp>
//@@ step 9
#include <Pipelines/GraphicsPipelineBuilder.hpp>
//@@ step 13
#include <Resources/ImageView.hpp>
//@@ step 8 until 9
#include <Resources/Image.hpp>
//@@ step 10

#include <glm/gtc/matrix_transform.hpp>
//@@ step 8

using namespace FRG;
using namespace FRG::Core;
using namespace FRG::Framework;

namespace Apps
{

namespace
{
constexpr VkClearColorValue kNight{{0.055f, 0.065f, 0.110f, 1.f}};   // where no object is
//@@ step 9
constexpr VkFormat kIdFormat    = VK_FORMAT_R32_UINT;
//@@ step 11
constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;
//@@ step 10
constexpr uint32_t kMeshletTriangles = 32u;   // the most triangles of one meshlet: the mesh shader's max_primitives
static_assert(sizeof(Marbles::Object) == 80u, "the shaders' Object is 80 bytes");
static_assert(sizeof(Marbles::Meshlet) == 16u, "the mesh shader's Meshlet is 16 bytes");

// ---- The marbles (given in the README). ----

/// One marble on the table: where it stands, how big it is, its material, and how it is turned.
struct Marble final
{
    float    x, z, radius;
    uint32_t material;   ///< 1 to 5
    float    tilt, turn; ///< degrees about x, then about y
};
constexpr std::array<Marble, 13> kMarbles{{
    {-1.70f, 2.30f, 0.66f, 4u, 35.f, 20.f},   {0.10f, 2.50f, 0.58f, 5u, -40.f, 75.f},  {1.90f, 2.20f, 0.74f, 1u, 25.f, 140.f},
    {1.55f, 1.05f, 0.40f, 2u, 60.f, 10.f},    {-2.80f, 0.50f, 0.56f, 5u, 20.f, 200.f}, {-1.20f, 0.30f, 0.70f, 3u, -30.f, 300.f},
    {0.45f, 0.20f, 0.52f, 1u, 50.f, 40.f},    {2.95f, 0.30f, 0.62f, 2u, -20.f, 110.f}, {-2.40f, -1.60f, 0.62f, 1u, 30.f, 250.f},
    {-0.70f, -1.90f, 0.50f, 2u, -50.f, 15.f}, {0.90f, -1.60f, 0.66f, 3u, 40.f, 170.f}, {2.60f, -1.80f, 0.54f, 4u, -25.f, 330.f},
    {0.20f, -3.40f, 0.60f, 5u, -150.f, 0.f},
}};

// ---- End of the given part. ----
//@@ step 13

// ---- The materials (given in the README). ----

constexpr uint32_t kMaterials   = 6u;    // 0 the table's, 1 to 5 the marbles'
constexpr uint32_t kMissing     = 6u;    // the texture of a mistake: what an object with no material shows
constexpr uint32_t kTextureSize = 64u;

/// The colour of material @p material at (u, v), each from 0 to 1. Every pattern repeats from one edge to the other.
glm::vec3 MaterialColour(uint32_t material, float u, float v)
{
    const auto fract = [](float x) { return x - std::floor(x); };
    const auto wave  = [](float x) { return std::sin(2.f * Common::kPi * x); };
    switch (material)
    {
    case 0u:   // the table: boards of two woods, a dark seam between them
    {
        const float a = fract(2.f * u), b = fract(2.f * v);
        if (a < 0.04f || b < 0.04f) return {0.20f, 0.13f, 0.08f};
        return (a < 0.5f) == (b < 0.5f) ? glm::vec3{0.62f, 0.44f, 0.27f} : glm::vec3{0.47f, 0.31f, 0.19f};
    }
    case 1u:   // candy: red and white stripes, slanted
        return fract(4.f * u + 2.f * v) < 0.5f ? glm::vec3{0.90f, 0.12f, 0.16f} : glm::vec3{0.96f, 0.94f, 0.90f};
    case 2u:   // ocean: bands of three blues, waving
    {
        const float band = fract(3.f * v + 0.12f * wave(2.f * u));
        return band < 0.34f ? glm::vec3{0.08f, 0.22f, 0.62f} : band < 0.67f ? glm::vec3{0.16f, 0.62f, 0.86f} : glm::vec3{0.85f, 0.95f, 1.00f};
    }
    case 3u:   // sun: orange dots on yellow
    {
        const float a = fract(6.f * u) - 0.5f, b = fract(3.f * v) - 0.5f;
        return a * a + b * b < 0.09f ? glm::vec3{0.95f, 0.42f, 0.08f} : glm::vec3{0.98f, 0.84f, 0.22f};
    }
    case 4u:   // plum: squares of purple and pink
        return (fract(3.f * u) < 0.5f) == (fract(2.5f * v) < 0.5f) ? glm::vec3{0.46f, 0.16f, 0.62f} : glm::vec3{0.96f, 0.56f, 0.76f};
    case 5u:   // tiger: green and near-black stripes, waving
        return fract(5.f * u + 0.10f * wave(3.f * v)) < 0.5f ? glm::vec3{0.20f, 0.74f, 0.34f} : glm::vec3{0.05f, 0.10f, 0.07f};
    default:   // the missing material: squares of magenta and black
        return (fract(4.f * u) < 0.5f) == (fract(4.f * v) < 0.5f) ? glm::vec3{1.00f, 0.00f, 1.00f} : glm::vec3{0.00f, 0.00f, 0.00f};
    }
}

/// Material @p material as kTextureSize x kTextureSize texels of R8G8B8A8_UNORM, row by row from v = 0.
std::vector<uint32_t> PaintMaterial(uint32_t material)
{
    std::vector<uint32_t> texels(kTextureSize * kTextureSize);
    for (uint32_t y = 0u; y < kTextureSize; ++y)
        for (uint32_t x = 0u; x < kTextureSize; ++x)
        {
            const glm::vec3 c = MaterialColour(material, (static_cast<float>(x) + 0.5f) / kTextureSize,
                                               (static_cast<float>(y) + 0.5f) / kTextureSize);
            const auto byte = [](float value) { return static_cast<uint32_t>(value * 255.f + 0.5f); };
            texels[y * kTextureSize + x] = byte(c.r) | (byte(c.g) << 8u) | (byte(c.b) << 16u) | 0xff000000u;
        }
    return texels;
}

// ---- End of the given part. ----
//@@ step 9

VkRenderingAttachmentInfo Attachment(VkImageView view, VkImageLayout layout, VkAttachmentLoadOp load,
                                     VkAttachmentStoreOp store, VkClearValue clear = {})
{
    VkRenderingAttachmentInfo attachment{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    attachment.imageView   = view;
    attachment.imageLayout = layout;
    attachment.loadOp      = load;
    attachment.storeOp     = store;
    attachment.clearValue  = clear;
    return attachment;
}
//@@ step 8
} // namespace

Marbles::Marbles() : App("Marbles", "A table of marbles as a visibility buffer: ids from a mesh shader, then shading")
{
}

Result<void> Marbles::Setup()
{
    return RunSteps("Setup", {
//@@ step 11
        {"shaders", [&] { return LoadShaders(); }},
//@@ step 8
        {"device", [&] { return MakeDevice(); }},
//@@ step 9
        {"ids", [&] { return MakeIds(); }},
//@@ step 13
        {"materials", [&] { return MakeMaterials(); }},
//@@ step 10
        {"scene", [&] { return MakeScene(); }},
//@@ step 9
        {"resolve", [&] { return MakeResolve(); }},
//@@ step 11
        {"first pass", [&] { return MakeFirstPass(); }},
//@@ step 8
    });
}
//@@ step 11

// The mesh shader is compiled before there is a device: what its SPIR-V needs decides a feature of the device.
Result<void> Marbles::LoadShaders()
{
    return Shaders::LoadShaderCode(ShaderPath("Shaders/scene.mesh")).MoveInto(meshCode_);
}
//@@ step 8

Result<void> Marbles::MakeDevice()
{
    Devices::DeviceFeatureSet features;
    features.GraphicsOperations();
//@@ step 11
    // The first pass: a mesh shader, and gl_PrimitiveID read in a fragment shader, which declares SPIR-V's Geometry
    // capability whatever stage wrote the number.
    features.RequireExtension(VK_EXT_MESH_SHADER_EXTENSION_NAME)
        .Require(&VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader)
        .Require(&VkPhysicalDeviceFeatures::geometryShader);
    if (MeshShading::NeedsMaintenance4(meshCode_->spirv))
        features.Require(&VkPhysicalDeviceVulkan13Features::maintenance4);
//@@ step 13
    // The table of every texture: an array of no fixed size, indexed by a number read from a buffer, with the four
    // flags' features.
    features.Require(&VkPhysicalDeviceVulkan12Features::runtimeDescriptorArray)
        .Require(&VkPhysicalDeviceVulkan12Features::shaderSampledImageArrayNonUniformIndexing)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingPartiallyBound)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingSampledImageUpdateAfterBind)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingUpdateUnusedWhilePending)
        .Require(&VkPhysicalDeviceVulkan12Features::descriptorBindingVariableDescriptorCount);
//@@ step 8
    return CreateDevice(std::move(features));
}
//@@ step 9

Result<void> Marbles::MakeIds()
{
    // The ids: drawn into by the first pass, read by the second.
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(kIdFormat)
                        .AddUsage(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)
                        .SetDebugName("ids")
                        .Build(Device(), Allocator())
                        .MoveInto(ids_);
        !made)
        return made;
    // texelFetch reads a texel by its address: the sampler filters nothing, and an integer format allows nearest only.
    if (auto made = Resources::SamplerBuilder()
                        .SetFilter(Resources::Filter::Nearest)
                        .SetMipmapMode(Resources::MipmapMode::Nearest)
                        .SetDebugName("ids")
                        .Build(Device())
                        .MoveInto(idSampler_);
        !made)
        return made;
    // Room for the two sets the app will have besides the table: the ids, and the scene's four buffers.
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(2)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 4)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
                        .Build(Device())
                        .MoveInto(idLayout_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*idLayout_).MoveInto(idSet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteImage(0, ids_->View(), idSampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL)
        .Update(Device(), idSet_);
    return Ok();
}
//@@ step 13

// One texture: painted, made, filled through a staging buffer, and given a place in the table, which is returned.
Result<uint32_t> Marbles::AddTexture(uint32_t material)
{
    const std::vector<uint32_t> texels = PaintMaterial(material);
    Resources::ImageBuilder builder;
    builder.SetExtent(kTextureSize, kTextureSize)
        .SetFormat(VK_FORMAT_R8G8B8A8_UNORM)
        .AddUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
        .SetDebugName("material " + std::to_string(material));
    auto texture = builder.Build(Device(), Allocator());
    if (!texture)
        return texture.GetError();
    auto staging = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(texels),
                                         VK_BUFFER_USAGE_TRANSFER_SRC_BIT, "staging");
    if (!staging)
        return staging.GetError();
    const VkBufferImageCopy region = Resources::MakeBufferImageCopy(builder.Desc(), 0u, 0u, 1u);
    const VkImage           image  = texture->Handle();
    if (auto copied = Commands::ImmediateSubmit(Device(), SetupPool(), [&](VkCommandBuffer cb) {
            Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                                       VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(cb, staging->Handle(), image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1u, &region);
            Resources::TransitionImage(cb, image, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                       VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        });
        !copied)
        return copied.GetError();
    // The texture's place in the table is the allocator's to say.
    const std::optional<uint32_t> slot = slots_.Acquire();
    if (!slot)
        return Error{ErrorCode::OutOfMemory, "the table of " + std::to_string(kTableCapacity) + " textures is full"};
    Descriptors::DescriptorWriter()
        .WriteImage(0, texture->View(), textureSampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, *slot)
        .Update(Device(), tableSet_);
    textures_.push_back(std::move(texture).Value());
    return *slot;
}

Result<void> Marbles::MakeMaterials()
{
    if (auto made = Resources::SamplerBuilder().SetDebugName("materials").Build(Device()).MoveInto(textureSampler_); !made)
        return made;
    // The table: one set, one binding, an array of kTableCapacity textures, with the four flags such a binding needs.
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT, kTableCapacity)
                        .SetBindingFlags(Descriptors::RequiredBindingFlags())
                        .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT)
                        .Build(Device())
                        .MoveInto(tableLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, kTableCapacity)
                        .AddFlags(VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT)
                        .Build(Device())
                        .MoveInto(tableSets_);
        !made)
        return made;
    if (auto made = tableSets_->Allocate(*tableLayout_, kTableCapacity).MoveInto(tableSet_); !made)
        return made;
    // The first place, 0, goes to the missing material: an object whose material was never set shows it.
    if (auto missing = AddTexture(kMissing); !missing)
        return missing.GetError();
    for (uint32_t material = 0u; material < kMaterials; ++material)
    {
        auto slot = AddTexture(material);
        if (!slot)
            return slot.GetError();
        materialSlots_.push_back(*slot);
    }
    LogInfo() << LogCategory() << kMaterials << " materials and the missing one in a table of " << kTableCapacity << End();
    return Ok();
}
//@@ step 10

Result<void> Marbles::MakeScene()
{
    // Two meshes in one pair of buffers: the table's square, then one sphere that every marble is drawn from.
    const Common::Mesh square = Common::MakePlane(11.f, 1u);
    const Common::Mesh sphere = Common::MakeSphere(1.f, 15u, 8u);
    std::vector<Common::Vertex3D> vertices = square.vertices;
    std::vector<uint32_t>         indices  = square.indices;
    const uint32_t sphereVertex    = static_cast<uint32_t>(vertices.size());
    const uint32_t squareTriangles = static_cast<uint32_t>(square.indices.size()) / 3u;
    const uint32_t sphereTriangles = static_cast<uint32_t>(sphere.indices.size()) / 3u;
    vertices.insert(vertices.end(), sphere.vertices.begin(), sphere.vertices.end());
    for (const uint32_t index : sphere.indices)
        indices.push_back(sphereVertex + index);

    // The objects: the table, then the marbles. Each object's triangles, cut into meshlets of 32 at most.
    std::vector<Object>  objects;
    std::vector<Meshlet> meshlets;
    const auto add = [&](const glm::mat4& model, uint32_t material, float uvScale, uint32_t first, uint32_t count) {
        const uint32_t object = static_cast<uint32_t>(objects.size());
//@@ step 10 until 13
        objects.push_back({model, material, uvScale, {0u, 0u}});
//@@ step 13
        objects.push_back({model, materialSlots_[material], uvScale, {0u, 0u}});
//@@ step 10
        for (uint32_t done = 0u; done < count; done += kMeshletTriangles)
            meshlets.push_back({object, first + done, std::min(kMeshletTriangles, count - done), 0u});
    };
    add(glm::mat4{1.f}, 0u, 5.5f, 0u, squareTriangles);
    for (const Marble& marble : kMarbles)
    {
        glm::mat4 model = glm::translate(glm::mat4{1.f}, {marble.x, marble.radius, marble.z});
        model = glm::rotate(model, glm::radians(marble.turn), {0.f, 1.f, 0.f});
        model = glm::rotate(model, glm::radians(marble.tilt), {1.f, 0.f, 0.f});
        model = glm::scale(model, glm::vec3{marble.radius});
        add(model, marble.material, 1.f, squareTriangles, sphereTriangles);
    }
    meshletCount_ = static_cast<uint32_t>(meshlets.size());
    LogInfo() << LogCategory() << objects.size() << " objects, " << indices.size() / 3u << " triangles in the buffers, "
              << meshletCount_ << " meshlets" << End();

    const float aspect = static_cast<float>(TargetWidth()) / static_cast<float>(TargetHeight());
    viewProjection_ = Common::Perspective(glm::radians(40.f), aspect, 0.5f, 40.f) *
                      Common::LookAt({0.f, 6.0f, 8.0f}, {0.f, 0.3f, 0.1f});

    const VkBufferUsageFlags storage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(vertices), storage, "vertices")
                        .MoveInto(vertices_);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(indices), storage, "indices")
                        .MoveInto(indices_);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Object>(objects), storage, "objects")
                        .MoveInto(objects_);
        !made)
        return made;
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Meshlet>(meshlets), storage, "meshlets")
                        .MoveInto(meshlets_);
        !made)
        return made;

    // One set for both passes: the mesh shader reads all four buffers, the second pass the first three.
    const VkShaderStageFlags both = VK_SHADER_STAGE_MESH_BIT_EXT | VK_SHADER_STAGE_FRAGMENT_BIT;
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, both)
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, both)
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, both)
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_MESH_BIT_EXT)
                        .Build(Device())
                        .MoveInto(sceneLayout_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*sceneLayout_).MoveInto(sceneSet_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, vertices_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(1, indices_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(2, objects_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(3, meshlets_->Handle(), 0u, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .Update(Device(), sceneSet_);
    return Ok();
}
//@@ step 9

Result<void> Marbles::MakeResolve()
{
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(ShaderPath("Shaders/fullscreen.vert"))
        .AddShader(ShaderPath("Shaders/resolve.frag"))
        .SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .AddDescriptorSetLayout(*idLayout_)
//@@ step 12
        .AddDescriptorSetLayout(*sceneLayout_)
//@@ step 13
        .AddDescriptorSetLayout(*tableLayout_)
//@@ step 12
        .AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(glm::mat4))
//@@ step 9
        .SetDebugName("resolve")
        .Build(Device())
        .MoveInto(resolve_);
}
//@@ step 11

Result<void> Marbles::MakeFirstPass()
{
    if (auto made = Resources::ImageBuilder()
                        .SetExtent(TargetWidth(), TargetHeight())
                        .SetFormat(kDepthFormat)
                        .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)
                        .SetDebugName("depth")
                        .Build(Device(), Allocator())
                        .MoveInto(depth_);
        !made)
        return made;
    stages_.mesh     = true;
    stages_.fragment = true;
    const std::vector<std::string> problems = MeshShading::ValidateMeshStages(stages_);
    if (!problems.empty())
        return Failed(ErrorCode::InvalidArgument, problems.front());
    if (auto found = Functions().Require("vkCmdDrawMeshTasksEXT"); !found)
        return found;
    // One launch of a workgroup a meshlet, each writing up to 32 triangles of three vertices: within this GPU's limits?
    const MeshShading::MeshSupport support = MeshShading::QueryMeshSupport(Device().PhysicalHandle());
    if (support.limits.maxMeshOutputVertices < 3u * kMeshletTriangles ||
        support.limits.maxMeshOutputPrimitives < kMeshletTriangles ||
        support.limits.maxMeshWorkGroupCount[0] < meshletCount_)
        return Failed(ErrorCode::NotSupported, "this GPU's mesh shaders cannot draw " + std::to_string(meshletCount_) +
                                                   " meshlets of " + std::to_string(kMeshletTriangles) + " triangles");
    return Pipelines::GraphicsPipelineBuilder()
        .AddShader(*meshCode_)
        .AddShader(ShaderPath("Shaders/vis.frag"))
        .SetCullMode(Pipelines::CullMode::Back)
        .SetFrontFace(Pipelines::FrontFace::CounterClockwise)
        .AddColorAttachment(kIdFormat)
        .SetDepthFormat(kDepthFormat)
        .SetDepthTest(true, VK_COMPARE_OP_LESS)
        .SetDepthWrite(true)
        .AddDescriptorSetLayout(*sceneLayout_)
        .AddPushConstantRange(MeshShading::PushConstantStages(stages_), 0u, sizeof(glm::mat4))
        .SetDebugName("first pass")
        .Build(Device())
        .MoveInto(first_);
}
//@@ step 9

// The first pass: the ids cleared to 0, which no triangle writes, every meshlet drawn into them, and the hand-over.
void Marbles::RecordFirstPass(VkCommandBuffer cb) const
{
    Resources::TransitionImage(cb, ids_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
//@@ step 11
    Resources::TransitionImage(cb, depth_->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
    VkClearValue farthest{};
    farthest.depthStencil = {1.f, 0u};
//@@ step 9
    // The ids are stored: the second pass reads them.
    const VkRenderingAttachmentInfo ids = Attachment(ids_->View(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                                                     VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE);
//@@ step 11
    // Depth is needed only while the first pass draws.
    const VkRenderingAttachmentInfo depth = Attachment(depth_->View(), VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL,
                                                       VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_DONT_CARE, farthest);
//@@ step 9
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = TargetScissor();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &ids;
//@@ step 11
    rendering.pDepthAttachment     = &depth;
//@@ step 9
    vkCmdBeginRendering(cb, &rendering);
//@@ step 11
    first_->Bind(cb);
    const VkViewport viewport = TargetViewport();
    const VkRect2D   scissor  = TargetScissor();
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &scissor);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, first_->Layout(), 0u, 1u, &sceneSet_, 0u, nullptr);
    vkCmdPushConstants(cb, first_->Layout(), MeshShading::PushConstantStages(stages_), 0u, sizeof(glm::mat4),
                       &viewProjection_);
    // One mesh workgroup a meshlet.
    Functions().vkCmdDrawMeshTasksEXT(cb, meshletCount_, 1u, 1u);
//@@ step 9
    vkCmdEndRendering(cb);
    // The hand-over: written as an attachment, read by the second pass.
    Resources::TransitionImage(cb, ids_->Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
}
//@@ step 8

Result<void> Marbles::ExecuteIteration(Frame& frame)
{
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);

//@@ step 9
    RecordFirstPass(cb);

    // The second pass: one triangle over the whole target, and every pixel made from its id.
//@@ step 8
    const VkImage target = frame.Target().Image();
//@@ step 8 until 9
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkImageSubresourceRange whole{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &kNight, 1u, &whole);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 9
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    // Every pixel is written, so nothing the target held is kept.
    const VkRenderingAttachmentInfo colour = Attachment(frame.Target().View(), VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                                                        VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_STORE);
    VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
    rendering.renderArea           = frame.Target().Area();
    rendering.layerCount           = 1u;
    rendering.colorAttachmentCount = 1u;
    rendering.pColorAttachments    = &colour;
    vkCmdBeginRendering(cb, &rendering);
    resolve_->Bind(cb);
    frame.SetViewportAndScissor(cb);
//@@ step 9 until 12
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, resolve_->Layout(), 0u, 1u, &idSet_, 0u, nullptr);
//@@ step 12 until 13
    const std::array<VkDescriptorSet, 2> sets{idSet_, sceneSet_};
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, resolve_->Layout(), 0u, 2u, sets.data(), 0u, nullptr);
//@@ step 13
    const std::array<VkDescriptorSet, 3> sets{idSet_, sceneSet_, tableSet_};
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, resolve_->Layout(), 0u, 3u, sets.data(), 0u, nullptr);
//@@ step 12
    vkCmdPushConstants(cb, resolve_->Layout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(glm::mat4), &viewProjection_);
//@@ step 9
    vkCmdDraw(cb, 3u, 1u, 0u, 0u);
    vkCmdEndRendering(cb);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 8

    vkEndCommandBuffer(cb);
    return frame.Submit(cb);
}

} // namespace Apps
//@@ end
