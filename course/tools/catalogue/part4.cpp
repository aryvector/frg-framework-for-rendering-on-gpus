// Part 4 catalogue — what the engine can do after Part 4. Compiled by tools/make_catalogues.py --check.
#include <Devices/Device.hpp>
#include <Profiling/CommandTally.hpp>
#include <Commands/ConditionalRendering.hpp>
#include <GpuDriven/DrawGeneration.hpp>
#include <FrameGraph/FramePlan.hpp>
#include <GpuDriven/GpuScene.hpp>
#include <Pipelines/GraphicsPipelineBuilder.hpp>
#include <Pipelines/DynamicState.hpp>
#include <Commands/IndirectCommands.hpp>
#include <MeshShading/MeshPipeline.hpp>
#include <MeshShading/MeshletStats.hpp>
#include <MeshShading/Meshlets.hpp>
#include <Shaders/PipelineVariants.hpp>
#include <FrameGraph/RenderTargets.hpp>
#include <GpuDriven/SceneUpdate.hpp>

#include <array>
#include <cstddef>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::Commands;
using namespace FRG::Profiling;
using namespace FRG::Shaders;
using namespace FRG::Pipelines;
using namespace FRG::MeshShading;
using namespace FRG::FrameGraph;
using namespace FRG::GpuDriven;
struct Material { float colour[4]; float roughness; uint32_t texture; };

/// @component Indirect draws
/// @lesson 82
/// @header Commands/IndirectCommands.hpp
/// @what Draws whose parameters live in a GPU buffer, so a compute shader can decide what is drawn: the call checked
/// @what against the buffer and the device before it is recorded, and draws that find their place by gl_InstanceIndex.
void IndirectExample(VkCommandBuffer cmd, VkBuffer draws, uint64_t bufferBytes, const IndirectLimits& limits)
{
    // [show]
    const uint32_t count = 1024u, stride = sizeof(VkDrawIndirectCommand);
    const VkBufferUsageFlags usage = VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT;   // as made
    const auto problems = ValidateIndirectDraw(bufferBytes, usage, 0u, count, stride,
                                               sizeof(VkDrawIndirectCommand), limits);
    if (problems.empty()) vkCmdDrawIndirect(cmd, draws, 0u, count, stride);
    // [/show]
}

/// @component Conditional rendering
/// @lesson 84
/// @header Commands/ConditionalRendering.hpp
/// @what Draws that run or not by a 32-bit value in a buffer, written on the GPU from an occlusion query: an object
/// @what drawn only if its box was seen, with nothing read back by the CPU.
void ConditionalExample(VkCommandBuffer cmd, const ConditionalRendering& conditional,
                        VkQueryPool boxes, VkBuffer predicates, uint32_t object)
{
    // [show]
    // outside the rendering, after the boxes were drawn in queries:
    RecordPredicateFromOcclusion(cmd, boxes, object, predicates, 4u * object);
    // inside the next rendering:
    conditional.Begin(cmd, predicates, 4u * object);   // runs only if not 0
    vkCmdDrawIndexed(cmd, 36u, 1u, 0u, 0, object);      // the object itself
    conditional.End(cmd);
    // [/show]
}

/// @component std430 layouts
/// @lesson 88
/// @header GpuDriven/GpuScene.hpp
/// @what Where GLSL puts each member of a buffer's struct, std430 or std140, compared with where C++ puts it — so the
/// @what two agree before a byte is uploaded, instead of every record after the first being read from the wrong place.
std::vector<std::string> LayoutExample()
{
    // [show]
    // GLSL: struct Material { vec4 colour; float roughness; uint texture; };
    const StructLayout glsl =
        LayoutStruct({GlslType::Vec4, GlslType::Float, GlslType::Uint});
    const auto mismatches = CompareLayout(glsl,
        {offsetof(Material, colour), offsetof(Material, roughness),
         offsetof(Material, texture)},
        sizeof(Material));
    // [/show]
    return mismatches;
}

/// @component Mesh pipelines
/// @lesson 89
/// @header MeshShading/MeshPipeline.hpp
/// @what Task and mesh shaders in place of the vertex pipeline, built with the graphics builder — and the rules checked
/// @what first: a mesh shader and no vertex stage beside it, push constants for the stages that read them.
Result<void> MeshPipelineExample(const Device& device)
{
    // [show]
    const MeshPipelineStages stages{.task = true, .mesh = true, .fragment = true};
    for (const std::string& problem : ValidateMeshStages(stages))
        LogError() << LogCategoryName{"Mesh"} << problem << End();
    auto pipeline = GraphicsPipelineBuilder()
        .AddShader("shaders/cull.task")
        .AddShader("shaders/draw.mesh")
        .AddShader("shaders/lit.frag")
        .AddPushConstantRange(PushConstantStages(stages), 0u, 64u)
        .AddColorAttachment(VK_FORMAT_B8G8R8A8_SRGB)
        .Build(device);
    // [/show]
    if (!pipeline) return pipeline.GetError();
    return {};
}

/// @component Meshlets
/// @lesson 91
/// @header MeshShading/Meshlets.hpp
/// @what A mesh cut into meshlets small enough for one mesh-shader workgroup each, checked for completeness, with a cone of
/// @what normals per meshlet so a whole cluster facing away can be culled at once.
bool MeshletExample(const std::vector<uint32_t>& indices, uint32_t vertexCount,
                    const std::vector<std::array<float, 3>>& normals)
{
    // [show]
    // at most 64 vertices and 124 triangles per meshlet
    const MeshletBuild build = BuildMeshlets(indices, 64u, 124u);
    for (const std::string& problem :
         ValidateMeshlets(build, indices, vertexCount, 64u, 124u))
        LogError() << LogCategoryName{"Meshlets"} << problem << End();
    const NormalCone cone = ComputeCone(normals);
    const bool facingAway = ConeCulled(cone, {0.0f, 0.0f, -1.0f});
    // [/show]
    return facingAway;
}

/// @component Meshlet statistics
/// @lesson 92
/// @header MeshShading/MeshletStats.hpp
/// @what How good a meshlet build is: how many vertices are transformed more than once, how full the meshlets are, how
/// @what many of a workgroup's lanes do useful work — the numbers that decide the build's limits.
float MeshletStatsExample(const MeshletBuild& build)
{
    // [show]
    // 124 triangles at most per meshlet, 32 lanes per workgroup
    const MeshletStats stats = ComputeMeshletStats(build, 124u, 32u);
    LogInfo() << LogCategoryName{"Meshlets"} << stats.meshlets << " meshlets, "
              << stats.duplication << "x vertex duplication, "
              << stats.vertexLaneUse * 100.0f << "% lanes busy" << End();
    // [/show]
    return stats.triangleFill;
}

/// @component Draw generation
/// @lesson 93
/// @header GpuDriven/DrawGeneration.hpp
/// @what Turning a list of visible objects into indirect draws — one per mesh, instanced over the objects that use it — the
/// @what CPU reference for what the culling shader writes, and the check that compares the two.
size_t DrawGenerationExample(const std::vector<uint32_t>& visible, const std::vector<uint32_t>& meshOfObject,
                             const std::vector<MeshRange>& meshes)
{
    // [show]
    const GeneratedDraws draws = GenerateInstancedDraws(visible, meshOfObject, meshes,
                                                        EmptyMeshes::Compact);
    for (const std::string& problem :
         ValidateGeneratedDraws(draws, visible, meshOfObject, meshes))
        LogError() << LogCategoryName{"Draws"} << problem << End();
    // [/show]
    return draws.commands.size();
}

/// @component Render targets
/// @lesson 94
/// @header FrameGraph/RenderTargets.hpp
/// @what Targets sized relative to the output — half resolution, rounded as you say — with the usage their uses require,
/// @what and a plan for sharing memory between targets that are never alive at the same time.
VkDeviceSize RenderTargetExample(VkExtent2D output, const std::vector<TargetLifetime>& targets)
{
    // [show]
    const TargetSize half{.mode = TargetSize::Mode::RelativeToOutput, .scale = 0.5f};
    const VkExtent2D bloomSize = ResolveExtent(half, output);        // 960 x 540 at 1080p
    const VkImageUsageFlags usage =
        RequiredUsage({TargetUse::ColourWrite, TargetUse::Sampled});
    const AliasPlan plan = PlanAliases(targets);                     // slots shared in time
    // [/show]
    return plan.totalBytes + bloomSize.width + usage;
}

/// @component Frame plan
/// @lesson 98
/// @header FrameGraph/FramePlan.hpp
/// @what A whole frame planned at once: passes that contribute nothing to the outputs dropped, the rest ordered, each target's
/// @what lifetime found and memory shared — and a check that nothing read was never written.
VkDeviceSize FramePlanExample(const std::vector<PassDescription>& passes, const std::vector<VkDeviceSize>& bytes)
{
    // [show]
    const std::vector<uint32_t> outputs{7u};          // the swapchain image
    const std::vector<uint32_t> history{3u};          // last frame's colour, for TAA
    const FramePlan plan = PlanFrame(passes, outputs, {}, history, bytes);
    for (const std::string& problem : ValidateFrame(passes, plan, outputs, history))
        LogError() << LogCategoryName{"Frame"} << problem << End();
    // [/show]
    return plan.totalBytes;
}

/// @component Pipeline variants
/// @lesson 99
/// @header Shaders/PipelineVariants.hpp
/// @what Shader features as bits that need, exclude or only make sense with each other — so the variants worth building are
/// @what counted and listed, and each becomes specialisation constants rather than another shader file.
VkSpecializationInfo VariantExample(const std::vector<uint32_t>& keysUsedByMaterials)
{
    // [show]
    enum : uint32_t { Normals = 1u, Parallax = 2u, Alpha = 4u };
    const std::vector<Feature> features{
        {"normal maps"}, {"parallax", Normals}, {"alpha test"}};   // parallax needs normals
    const std::vector<uint32_t> build = VariantsToBuild(features, keysUsedByMaterials);
    const Specialization spec = SpecializationFor(features, Normals | Parallax);
    // [/show]
    (void)build; (void)Alpha;
    return spec.Info();
}

/// @component Draw-time state
/// @lesson 100
/// @header Pipelines/DynamicState.hpp
/// @what The states one pipeline leaves to each draw — culling, front face, topology, depth, and a stencil when there
/// @what is one — recorded together, with a tracker that names any state a draw would find unset.
void DrawStateExample(VkCommandBuffer cmd)
{
    // [show]
    // the pipeline lists DrawStateDynamics() and StencilStateDynamics() as dynamic
    DrawState outline;
    outline.cullMode = VK_CULL_MODE_NONE;
    StencilState stencil;                  // both faces: pass where the stencil is not 1
    stencil.front.compareOp = VK_COMPARE_OP_NOT_EQUAL;
    stencil.front.reference = 1u;
    stencil.back = stencil.front;
    outline.stencil = stencil;
    RecordDrawState(cmd, outline);         // the six, then the stencil's five
    // [/show]
}

/// @component Scene updates
/// @lesson 106
/// @header GpuDriven/SceneUpdate.hpp
/// @what Which objects changed since each frame in flight last saw them, turned into as few copies as possible — nearby
/// @what dirty objects merged into one range — so only what moved is uploaded.
VkDeviceSize SceneUpdateExample(uint32_t slot)
{
    // [show]
    DirtyTracker dirty(10000u, 2u);                    // objects, frames in flight
    dirty.MarkDirty(17u);
    dirty.MarkDirty(19u);
    const std::vector<CopyRange> copies = dirty.TakeUploads(slot, sizeof(Material), 4u);
    // 17 and 19 are close enough to go as one copy
    // [/show]
    return UploadBytes(copies);
}

/// @component Command tally
/// @lesson 110
/// @header Profiling/CommandTally.hpp
/// @what The commands a frame records, counted — pipeline binds, descriptor binds, draws — for the CPU-driven way and the
/// @what GPU-driven way, so the difference Part 4 makes is a number rather than a claim.
uint32_t TallyExample(const std::vector<ObjectDraw>& visible)
{
    // [show]
    const CommandTally cpu = Tally(RecordCpuDriven(SortForState(visible), 64u));
    const CommandTally gpu = Tally(RecordGpuDriven(12u, 40u));   // materials, meshes
    LogInfo() << LogCategoryName{"Tally"} << cpu.commands << " commands CPU-driven, "
              << gpu.commands << " GPU-driven" << End();
    // [/show]
    return cpu.commands - gpu.commands;
}
