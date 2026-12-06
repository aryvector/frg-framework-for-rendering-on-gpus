//@@ step 15
#include "Forest.hpp"

//@@ step 18
#include <Commands/IndirectCommands.hpp>
//@@ step 15
#include <Common/Colour.hpp>
//@@ step 16
#include <Common/CpuRandom.hpp>
#include <Common/Maths.hpp>
#include <Common/Shapes.hpp>
#include <Common/Vertices.hpp>
//@@ step 18
#include <Core/Log.hpp>
//@@ step 15
#include <Framework/Steps.hpp>
//@@ step 16
#include <Pipelines/GraphicsPipelineBuilder.hpp>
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
constexpr uint32_t kSky    = 0xB7D4ECu;   // the clear colour, stored as it is (the target is UNORM)
//@@ step 16
constexpr uint32_t kTrees  = 512u;        // the trees
constexpr uint32_t kLand   = kTrees;      // object 512: the land, a tree of height and spread 1 at the origin
//@@ step 18
constexpr uint32_t kGroup  = 64u;         // cull.comp's local size
constexpr uint32_t kStride = sizeof(VkDrawIndexedIndirectCommand);   // 20 bytes, one command after another
//@@ step 17
constexpr uint32_t kTableSize = 12u;      // rows of the table of materials
//@@ step 16
constexpr VkFormat kDepthFormat = VK_FORMAT_D32_SFLOAT;
constexpr float    kNear = 0.1f, kFar = 500.f;
constexpr float    kHalf = 150.f;         // the forest: from -150 to 150 along x and z
//@@ step 19
constexpr float    kDot  = 5.5f;          // a tree's radius on the map, in the forest's units
constexpr VkRect2D kMap{{304, 8}, {200u, 200u}};   // the map's place on the picture
//@@ step 16
const glm::vec3    kEye{0.f, 14.f, 70.f};
const glm::vec3    kLookAt{0.f, 9.f, 10.f};
//@@ step 17

// A year, a season a frame (given in the README): each season's colours for the birches, the maples and the ground,
// each from low to high. Spring and summer have the same ground.
struct Season final
{
    uint32_t birchLow, birchHigh, mapleLow, mapleHigh, groundLow, groundHigh;
};
constexpr std::array<Season, 4> kYear{{
    {0x7FBF4Fu, 0xB6E06Au, 0x5FAF5Au, 0xF2A7C3u, 0x3F7A3Au, 0x6FA050u},   // spring
    {0x4F9A3Cu, 0x7FC050u, 0x2F7F3Au, 0x4FA046u, 0x3F7A3Au, 0x6FA050u},   // summer
    {0xD9A520u, 0xFFD84Au, 0xA62B1Fu, 0xF0642Au, 0x7A6A35u, 0xA89050u},   // autumn
    {0x8A8078u, 0xB5ADA5u, 0x6F625Au, 0x94877Du, 0xD5DEE6u, 0xF2F6FAu},   // winter
}};
//@@ step 16

// The tree's mesh (given in the README): a trunk, a box from the ground to 0.3, and a crown, a cone of six faces from
// 0.22 to the top at 1. uv.x says which, 0 bark and 1 crown; uv.y runs from 0 to 1 up each.
Common::Mesh MakeTree()
{
    Common::Mesh tree = Common::MakeCube(1.f);
    for (Common::Vertex3D& v : tree.vertices)
        v = {{v.position.x * 0.07f, (v.position.y + 0.5f) * 0.3f, v.position.z * 0.07f},
             v.normal,
             {0.f, v.position.y + 0.5f}};
    const glm::vec3 top{0.f, 1.f, 0.f};
    for (int side = 0; side < 6; ++side)
    {
        const float a = static_cast<float>(side) * Common::kPi / 3.f, b = a + Common::kPi / 3.f;
        const glm::vec3 first{0.3f * std::cos(b), 0.22f, 0.3f * std::sin(b)};
        const glm::vec3 second{0.3f * std::cos(a), 0.22f, 0.3f * std::sin(a)};
        const glm::vec3 normal = glm::normalize(glm::cross(second - first, top - first));
        for (const glm::vec3& corner : {first, second, top})
        {
            tree.indices.push_back(static_cast<uint32_t>(tree.vertices.size()));
            tree.vertices.push_back({corner, normal, {1.f, corner.y > 0.5f ? 1.f : 0.f}});
        }
    }
    return tree;
}

// The land's mesh (given in the README): the ground; twelve mountains far behind the forest, each one's snow, a
// triangle over its top 35 percent, 0.03 nearer the forest than its rock; then the rock. uv.x: 2 ground, 3 rock,
// 4 snow.
Common::Mesh MakeLandMesh()
{
    Common::Mesh land;
    // One triangle: its three corners, what it is, and how far up it each corner is, 0 to 1.
    const auto triangle = [&](std::array<glm::vec3, 3> corners, float what, std::array<float, 3> up) {
        const glm::vec3 normal = what == 2.f ? glm::vec3(0.f, 1.f, 0.f) : glm::vec3(0.f, 0.f, 1.f);
        for (size_t k = 0; k < 3u; ++k)
        {
            land.indices.push_back(static_cast<uint32_t>(land.vertices.size()));
            land.vertices.push_back({corners[k], normal, {what, up[k]}});
        }
    };
    // The ground, 1200 across: low at its near edge, high at its far one.
    triangle({{{-600.f, 0.f, 600.f}, {600.f, 0.f, 600.f}, {600.f, 0.f, -600.f}}}, 2.f, {0.f, 0.f, 1.f});
    triangle({{{-600.f, 0.f, 600.f}, {600.f, 0.f, -600.f}, {-600.f, 0.f, -600.f}}}, 2.f, {0.f, 1.f, 1.f});
    Common::CpuRandom random(7u);
    std::vector<glm::vec4> peaks;   // x, height, half its width, z
    for (int k = 0; k < 12; ++k)
    {
        const float x      = -330.f + 60.f * static_cast<float>(k) + random.Range(-20.f, 20.f);
        const float height = random.Range(60.f, 130.f);
        const float half   = random.Range(60.f, 110.f);
        peaks.push_back({x, height, half, -330.f - random.Range(0.f, 60.f)});
    }
    // The snow first, then the rock behind it: where the depth buffer cannot tell them apart, the rock, drawn last,
    // takes the pixel.
    for (const glm::vec4& p : peaks)
        triangle({{{p.x - 0.35f * p.z, 0.65f * p.y, p.w + 0.03f}, {p.x + 0.35f * p.z, 0.65f * p.y, p.w + 0.03f},
                   {p.x, p.y, p.w + 0.03f}}},
                 4.f, {0.f, 0.f, 1.f});
    for (const glm::vec4& p : peaks)
        triangle({{{p.x - p.z, 0.f, p.w}, {p.x + p.z, 0.f, p.w}, {p.x, p.y, p.w}}}, 3.f, {0.f, 0.f, 1.f});
    return land;
}

// The forest (given in the README): 512 trees from the seed, none in the clearing round the camera; last, the land.
std::vector<Forest::Tree> MakeForest(uint32_t seed)
{
    std::vector<Forest::Tree> trees;
    Common::CpuRandom random(seed);
    while (trees.size() < kTrees)
    {
        const float    x       = random.Range(-kHalf, kHalf);
        const float    z       = random.Range(-kHalf, kHalf);
        const float    height  = random.Range(7.f, 15.f);
        const float    spread  = random.Range(0.6f, 1.1f);
        const uint32_t species = random.Below(3u);
        if (x * x + (z - kEye.z) * (z - kEye.z) < 12.f * 12.f)
            continue;
        trees.push_back({{x, 0.f, z}, height, spread, species, {0u, 0u}});
    }
    trees.push_back({{0.f, 0.f, 0.f}, 1.f, 1.f, 0u, {0u, 0u}});
    return trees;
}
//@@ step 18

// One plane of the camera's volume, from one of the volume's inequalities (Lesson 24): a row of the matrix, or a row
// added to row 3 or taken from it, scaled so that its normal has length 1.
glm::vec4 Plane(const glm::vec4& row)
{
    return row / glm::length(glm::vec3(row));
}
//@@ step 15
} // namespace

//@@ step 15 until 17
Forest::Forest() : App("Forest", "A forest culled to the camera by a compute shader, with a map of what was kept")
//@@ step 17
Forest::Forest()
    : App("Forest", "A forest culled to the camera by a compute shader, with a map of what was kept"),
      slots_(kTableSize, 1u)   // one frame in flight: the one just submitted, drawn while the next season is made ready
//@@ step 15
{
//@@ step 16
    AddOption("seed", "Which forest: the trees' places, sizes and species come from this", seed_);
//@@ step 15
}

Result<void> Forest::Setup()
{
    return RunSteps("Setup", {
        {"device", [&] {
             Devices::DeviceFeatureSet features;
//@@ step 15 until 18
             features.GraphicsOperations();
//@@ step 18
             features.GraphicsOperations()
                 .ComputeOperations()
                 .Require(&VkPhysicalDeviceFeatures::multiDrawIndirect)
                 .Require(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance)
                 .Require(&VkPhysicalDeviceVulkan12Features::drawIndirectCount);
//@@ step 15
             return CreateDevice(std::move(features));
         }},
//@@ step 16
        {"pool", [&] { return MakePool(); }},
        {"trees", [&] { return MakeTrees(); }},
        {"depth", [&] { return MakeDepth(); }},
//@@ step 17
        {"materials", [&] { return MakeMaterials(); }},
//@@ step 16
        {"set", [&] { return MakeSet(); }},
        {"land", [&] { return MakeLand(); }},
//@@ step 18
        {"cull", [&] { return MakeCull(); }},
//@@ step 15
    });
}
//@@ step 16

Result<void> Forest::MakePool()
{
    // Two meshes in one vertex buffer and one index buffer: the tree, then the land.
    const Common::Mesh tree = MakeTree(), land = MakeLandMesh();
    std::vector<Common::Vertex3D> vertices = tree.vertices;
    std::vector<uint32_t> indices = tree.indices;
    treeIndices_      = static_cast<uint32_t>(tree.indices.size());
    landFirstIndex_   = treeIndices_;
    landVertexOffset_ = static_cast<int32_t>(tree.vertices.size());
    landIndices_      = static_cast<uint32_t>(land.indices.size());
    vertices.insert(vertices.end(), land.vertices.begin(), land.vertices.end());
    indices.insert(indices.end(), land.indices.begin(), land.indices.end());
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Common::Vertex3D>(vertices),
                                          VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "pool vertices")
                        .MoveInto(vertices_);
        !made)
        return made;
    return Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(indices),
                                 VK_BUFFER_USAGE_INDEX_BUFFER_BIT, "pool indices")
        .MoveInto(indices_);
}

Result<void> Forest::MakeTrees()
{
    if (TargetWidth() != 512u || TargetHeight() != 512u)
        return Failed(ErrorCode::InvalidArgument, "the picture is 512 x 512: leave --width and --height alone");
    // The camera among the trees, its depth reversed: given the two planes the other way round, the projection's
    // depth is 1 at the near plane and 0 at the far one.
    camera_ = Common::Perspective(glm::radians(50.f), 1.f, kFar, kNear) * Common::LookAt(kEye, kLookAt);
//@@ step 19
    // The map's camera: straight down on the forest, the main camera's way ahead up the picture; reversed too.
    overhead_ = Common::Orthographic(-kHalf, kHalf, -kHalf, kHalf, 200.f, 1.f) *
                Common::LookAt({0.f, 100.f, 0.f}, {0.f, 0.f, 0.f}, {0.f, 0.f, -1.f});
//@@ step 18
    // The six planes of the camera's volume, -w <= x <= w, -w <= y <= w and 0 <= z <= w, for the culling.
    const glm::mat4 rows = glm::transpose(camera_);
    const std::array<glm::vec4, 6> planes{Plane(rows[3] + rows[0]), Plane(rows[3] - rows[0]), Plane(rows[3] + rows[1]),
                                          Plane(rows[3] - rows[1]), Plane(rows[2]),           Plane(rows[3] - rows[2])};
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const glm::vec4>(planes),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "frustum")
                        .MoveInto(frustum_);
        !made)
        return made;
//@@ step 16
    const std::vector<Tree> trees = MakeForest(seed_);
    return Resources::HostBuffer(Device(), Allocator(), std::span<const Tree>(trees),
                                 VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "trees")
        .MoveInto(trees_);
}

Result<void> Forest::MakeDepth()
{
    // 32-bit float: reversed depth keeps its precision only in a float buffer (Lesson 43).
    return Resources::ImageBuilder()
        .SetExtent(TargetWidth(), TargetHeight())
        .SetFormat(kDepthFormat)
        .AddUsage(VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)
        .SetDebugName("depth")
        .Build(Device(), Allocator())
        .MoveInto(depth_);
}
//@@ step 17

Result<uint32_t> Forest::AddMaterial(uint32_t low, uint32_t high)
{
    // A free row of the table, and the material written into it: no frame in flight reads a free row.
    const std::optional<uint32_t> slot = slots_.Acquire();
    if (!slot)
        return Failed(ErrorCode::OutOfMemory, "the table of materials is full").GetError();
    const Material material{Common::Colour::FromHex(low).AsVec4(), Common::Colour::FromHex(high).AsVec4()};
    const auto bytes = std::as_bytes(std::span<const Material>(&material, 1u));
    if (auto written = materials_->Write(bytes, *slot * sizeof(Material)); !written)
        return written.GetError();
    return *slot;
}

Result<void> Forest::MakeMaterials()
{
    // The table, every row empty; then the materials that last the whole year, and the first season's.
    const std::array<Material, kTableSize> empty{};
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const Material>(empty),
                                          VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "materials")
                        .MoveInto(materials_);
        !made)
        return made;
    if (auto added = AddMaterial(0x4A3728u, 0x6B5138u).MoveInto(slotOf_[Bark]); !added)
        return added;
    if (auto added = AddMaterial(0x1F4D2Eu, 0x2F6B3Cu).MoveInto(slotOf_[Pine]); !added)
        return added;
    if (auto added = AddMaterial(0x5B5F6Bu, 0x8A8E99u).MoveInto(slotOf_[RockFace]); !added)
        return added;
    if (auto added = AddMaterial(0xDDE6EEu, 0xFFFFFFu).MoveInto(slotOf_[Snow]); !added)
        return added;
    if (auto added = AddMaterial(0x6A6A6Au, 0x8C8C8Cu).MoveInto(slotOf_[Culled]); !added)
        return added;
    const Season& spring = kYear[0];
    if (auto added = AddMaterial(spring.birchLow, spring.birchHigh).MoveInto(slotOf_[Birch]); !added)
        return added;
    if (auto added = AddMaterial(spring.mapleLow, spring.mapleHigh).MoveInto(slotOf_[Maple]); !added)
        return added;
    return AddMaterial(spring.groundLow, spring.groundHigh).MoveInto(slotOf_[Ground]);
}

Result<void> Forest::TurnSeason(uint32_t season)
{
    // A material that changes gives its slot back and takes another. The frame just submitted may still be reading the
    // row given back, so the allocator keeps that slot waiting (Lesson 41), and the new colours go into another row.
    // A material that stays the same keeps its slot.
    const Season& was = kYear[season_];
    const Season& now = kYear[season];
    const auto turn = [&](Use use, uint32_t wasLow, uint32_t wasHigh, uint32_t low, uint32_t high) -> Result<void> {
        if (low == wasLow && high == wasHigh)
            return Ok();
        if (!slots_.Release(slotOf_[use]))
            return Failed(ErrorCode::InvalidArgument, "a slot given back that was not in use");
        return AddMaterial(low, high).MoveInto(slotOf_[use]);
    };
    if (auto turned = turn(Birch, was.birchLow, was.birchHigh, now.birchLow, now.birchHigh); !turned)
        return turned;
    if (auto turned = turn(Maple, was.mapleLow, was.mapleHigh, now.mapleLow, now.mapleHigh); !turned)
        return turned;
    if (auto turned = turn(Ground, was.groundLow, was.groundHigh, now.groundLow, now.groundHigh); !turned)
        return turned;
    season_ = season;
    return Ok();
}
//@@ step 16

Result<void> Forest::MakeSet()
{
//@@ step 18
    // The commands the culling writes and the draw reads, and their count, which the CPU reads at the end as well.
    if (auto made = Resources::BufferBuilder()
                        .SetSize(kTrees * kStride)
                        .AddUsage(VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT)
                        .SetDebugName("commands")
                        .Build(Device(), Allocator())
                        .MoveInto(commands_);
        !made)
        return made;
    const std::array<uint32_t, 1> zero{};
    if (auto made = Resources::HostBuffer(Device(), Allocator(), std::span<const uint32_t>(zero),
                                          VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                                              VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                                          "count")
                        .MoveInto(count_);
        !made)
        return made;

//@@ step 16
    if (auto made = Descriptors::DescriptorSetLayoutBuilder()
//@@ step 16 until 18
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_VERTEX_BIT)
//@@ step 18
                        .AddBinding(0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                    VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_COMPUTE_BIT)
//@@ step 17
                        .AddBinding(1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_FRAGMENT_BIT)
//@@ step 18 until 19
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
//@@ step 19
                        .AddBinding(2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                                    VK_SHADER_STAGE_FRAGMENT_BIT | VK_SHADER_STAGE_COMPUTE_BIT)
//@@ step 18
                        .AddBinding(3, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
                        .AddBinding(4, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT)
//@@ step 16
                        .Build(Device())
                        .MoveInto(setLayout_);
        !made)
        return made;
    if (auto made = Descriptors::DescriptorAllocatorBuilder()
                        .SetSetsPerPool(1)
                        .SetDescriptorsPerSet(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 5)
                        .Build(Device())
                        .MoveInto(sets_);
        !made)
        return made;
    if (auto made = sets_->Allocate(*setLayout_).MoveInto(set_); !made)
        return made;
    Descriptors::DescriptorWriter()
        .WriteBuffer(0, trees_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
//@@ step 17
        .WriteBuffer(1, materials_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
//@@ step 18
        .WriteBuffer(2, frustum_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(3, commands_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
        .WriteBuffer(4, count_->Handle(), 0, VK_WHOLE_SIZE, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER)
//@@ step 16
        .Update(Device(), set_);
    return Ok();
}

Result<void> Forest::MakeLand()
{
//@@ step 16 until 19
    // Depth reversed: the nearer surface has the greater depth, so the test is GREATER.
//@@ step 19
    // Depth reversed: the nearer surface has the greater depth. GREATER_OR_EQUAL, for the map's trees: the ones the
    // culling kept are drawn a second time in the very place of their grey copies.
//@@ step 16
    const Common::VertexLayout layout = Common::Vertex3D::Layout();
    Pipelines::GraphicsPipelineBuilder builder;
    builder.AddShader(ShaderPath("Shaders/land.vert"))
        .AddShader(ShaderPath("Shaders/land.frag"))
        .AddVertexBinding(0u, layout.stride);
    for (const auto& a : layout.attributes)
        builder.AddVertexAttribute(a.location, 0u, a.format, a.offset);
    return builder.SetCullMode(Pipelines::CullMode::None)
        .SetColorFormat(TargetFormat())
        .SetDepthFormat(kDepthFormat)
//@@ step 16 until 19
        .SetDepthTest(true, VK_COMPARE_OP_GREATER)
//@@ step 19
        .SetDepthTest(true, VK_COMPARE_OP_GREATER_OR_EQUAL)
//@@ step 16
        .SetDepthWrite(true)
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u, sizeof(Draw))
        .SetDebugName("land")
        .Build(Device())
        .MoveInto(land_);
}
//@@ step 18

Result<void> Forest::MakeCull()
{
    // The device's limits, before anything is recorded: the dispatch's groups, and the one draw of up to 512 commands,
    // each naming its tree as its first instance.
    groups_ = Pipelines::DispatchFor({kTrees, 1u, 1u}, {kGroup, 1u, 1u});
    const Pipelines::ComputeLimits computeLimits = Pipelines::QueryComputeLimits(Device().PhysicalHandle());
    const auto dispatchProblems = Pipelines::ValidateDispatch(groups_, {kGroup, 1u, 1u}, computeLimits);
    if (!dispatchProblems.empty())
        return Failed(ErrorCode::NotSupported, dispatchProblems.front());
    Commands::IndirectLimits limits = Commands::QueryIndirectLimits(Device().PhysicalHandle());
    limits.multiDrawIndirect =
        limits.multiDrawIndirect && Features().IsEnabled(&VkPhysicalDeviceFeatures::multiDrawIndirect);
    limits.drawIndirectFirstInstance =
        limits.drawIndirectFirstInstance && Features().IsEnabled(&VkPhysicalDeviceFeatures::drawIndirectFirstInstance);
    const auto drawProblems =
        Commands::ValidateIndirectDraw(commands_->Size(), commands_->Usage(), 0u, kTrees, kStride, kStride, limits);
    if (!drawProblems.empty())
        return Failed(ErrorCode::NotSupported, drawProblems.front());
    if (!limits.drawIndirectFirstInstance)
        return Failed(ErrorCode::NotSupported,
                      "each command's firstInstance is its tree: drawIndirectFirstInstance is needed");
    return Pipelines::ComputePipelineBuilder()
        .SetShader(ShaderPath("Shaders/cull.comp"))
        .AddDescriptorSetLayout(*setLayout_)
        .AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(uint32_t))
        .SetDebugName("cull")
        .Build(Device())
        .MoveInto(cull_);
}
//@@ step 15

Result<void> Forest::ExecuteIteration(Frame& frame)
{
//@@ step 17
    // The last frame is over, the framework waited for it: the slots given back while it was drawn are free now.
    slots_.EndFrame();

//@@ step 15
    const VkCommandBuffer cb = frame.CommandBuffer();
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cb, &begin);
//@@ step 18

    // The culling. The count from 0, since the shader only adds; then one invocation a tree.
    vkCmdFillBuffer(cb, count_->Handle(), 0u, sizeof(uint32_t), 0u);
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
    cull_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_COMPUTE, cull_->Layout(), 0, 1, &set_, 0, nullptr);
    vkCmdPushConstants(cb, cull_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(uint32_t), &treeIndices_);
    vkCmdDispatch(cb, groups_.x, groups_.y, groups_.z);
    // The draws read the commands and the count as their parameters; the CPU reads the count, at the end.
    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                              VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT, VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT);
    Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
//@@ step 15

    const VkImage target = frame.Target().Image();
//@@ step 15 until 16
    // The sky, and nothing under it yet.
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    const VkClearColorValue sky = Common::Colour::FromHex(kSky).AsClearColor();
    const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};
    vkCmdClearColorImage(cb, target, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &sky, 1u, &all);
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 16
    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    Resources::TransitionImage(cb, depth_->Handle(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
                               VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL);
//@@ step 16 until 19
    // A rendering on the target and the depth buffer. The depth is cleared to 0: reversed, 0 is the far plane.
    const auto beginRendering = [&](VkAttachmentLoadOp colourLoad) {
//@@ step 19
    // A rendering on the target and the depth buffer. The depth is cleared to 0 each time: reversed, 0 is the far
    // plane. The colour is cleared for the first rendering and kept for the second.
    const auto beginRendering = [&](VkAttachmentLoadOp colourLoad) {
//@@ step 16
        VkRenderingAttachmentInfo colour{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        colour.imageView   = frame.Target().View();
        colour.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colour.loadOp      = colourLoad;
        colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;
        colour.clearValue  = Common::Colour::FromHex(kSky).AsClearValue();
        VkRenderingAttachmentInfo depth{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        depth.imageView               = depth_->View();
        depth.imageLayout             = VK_IMAGE_LAYOUT_DEPTH_ATTACHMENT_OPTIMAL;
        depth.loadOp                  = VK_ATTACHMENT_LOAD_OP_CLEAR;
        depth.storeOp                 = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depth.clearValue.depthStencil = {0.f, 0u};
        VkRenderingInfo rendering{VK_STRUCTURE_TYPE_RENDERING_INFO};
        rendering.renderArea           = frame.Target().Area();
        rendering.layerCount           = 1u;
        rendering.colorAttachmentCount = 1u;
        rendering.pColorAttachments    = &colour;
        rendering.pDepthAttachment     = &depth;
        vkCmdBeginRendering(cb, &rendering);
    };
    const auto push = [&](const Draw& draw) {
        vkCmdPushConstants(cb, land_->Layout(), VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0u,
                           sizeof(Draw), &draw);
    };

//@@ step 16 until 18
    // The picture: the land, then every tree, one instance each.
//@@ step 18
    // The picture: the land, by the CPU's own draw; then every tree the culling kept, by one call.
//@@ step 16
    beginRendering(VK_ATTACHMENT_LOAD_OP_CLEAR);
    frame.SetViewportAndScissor(cb);
    land_->Bind(cb);
    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, land_->Layout(), 0, 1, &set_, 0, nullptr);
    vertices_->BindAsVertexBuffer(cb);
    indices_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);
//@@ step 16 until 17
    push({camera_});
//@@ step 17 until 19
    push({camera_, slotOf_});
//@@ step 19
    push({camera_, slotOf_, 0.f, 0u, 0u, 0u});
//@@ step 16
    vkCmdDrawIndexed(cb, landIndices_, 1u, landFirstIndex_, landVertexOffset_, kLand);
//@@ step 16 until 18
    vkCmdDrawIndexed(cb, treeIndices_, kTrees, 0u, 0, 0u);
//@@ step 18
    vkCmdDrawIndexedIndirectCount(cb, commands_->Handle(), 0u, count_->Handle(), 0u, kTrees, kStride);
//@@ step 16
    vkCmdEndRendering(cb);
//@@ step 19

    // The map, in its corner: the ground, darker where the camera's planes leave it out; every tree as a grey dot;
    // then the trees the culling kept, by the same commands, in their own colours.
    beginRendering(VK_ATTACHMENT_LOAD_OP_LOAD);
    const VkViewport viewport{static_cast<float>(kMap.offset.x), static_cast<float>(kMap.offset.y),
                              static_cast<float>(kMap.extent.width), static_cast<float>(kMap.extent.height), 0.f, 1.f};
    vkCmdSetViewport(cb, 0u, 1u, &viewport);
    vkCmdSetScissor(cb, 0u, 1u, &kMap);
    push({overhead_, slotOf_, kDot, 0u, 1u, 0u});
    vkCmdDrawIndexed(cb, landIndices_, 1u, landFirstIndex_, landVertexOffset_, kLand);
    push({overhead_, slotOf_, kDot, 1u, 0u, 0u});
    vkCmdDrawIndexed(cb, treeIndices_, kTrees, 0u, 0, 0u);
    push({overhead_, slotOf_, kDot, 0u, 0u, 0u});
    vkCmdDrawIndexedIndirectCount(cb, commands_->Handle(), 0u, count_->Handle(), 0u, kTrees, kStride);
    vkCmdEndRendering(cb);
//@@ step 16

    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                               frame.Target().FinalLayout());
//@@ step 15
    vkEndCommandBuffer(cb);
//@@ step 18
    culled_ = true;
//@@ step 15 until 17
    return frame.Submit(cb);
//@@ step 17
    if (auto submitted = frame.Submit(cb); !submitted)
        return submitted;
    // While that frame is drawn, the next frame's season: spring, summer, autumn, winter, and round again.
    return TurnSeason(static_cast<uint32_t>((frame.Index() + 1u) % kYear.size()));
//@@ step 15
}
//@@ step 18

Result<void> Forest::Cleanup()
{
    // The last frame has run and the device is idle: read what the culling counted.
    if (!culled_ || !count_)
        return Ok();
    if (auto ready = count_->Invalidate(); !ready)
        return ready;
    uint32_t kept = 0u;
    std::memcpy(&kept, count_->MappedData(), sizeof kept);
    LogInfo() << LogCategory() << "the culling kept " << kept << " of " << kTrees << " trees" << End();
    return Ok();
}
//@@ step 15

} // namespace Apps
//@@ end
