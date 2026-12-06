// Part 5 catalogue — what the engine can do after Part 5. Compiled by tools/make_catalogues.py --check.
#include <Devices/Device.hpp>
#include <RayTracing/AccelerationInputs.hpp>
#include <RayTracing/AsMemory.hpp>
#include <RayTracing/HitRecordPlan.hpp>
#include <RayTracing/HybridFrame.hpp>
#include <RayTracing/RtPipelineBuilder.hpp>
#include <RayTracing/ShaderBindingTable.hpp>
#include <RayTracing/ShadowRays.hpp>
#include <RayTracing/TraceBudget.hpp>

#include <array>
#include <optional>
#include <vector>

using namespace FRG::Core;
using namespace FRG::Devices;
using namespace FRG::RayTracing;

/// @component Triangle geometry
/// @lesson 114
/// @header RayTracing/AccelerationInputs.hpp
/// @what A mesh described for a bottom-level acceleration structure — where its vertices and indices are, their format and
/// @what count, opaque or not — and checked, because a wrong stride builds a structure of garbage without a word.
BlasGeometry GeometryExample(VkDeviceAddress vertices, VkDeviceAddress indices)
{
    // [show]
    const TriangleMeshDesc mesh{.vertexAddress = vertices, .vertexCount = 24u,
                                .vertexStride = 12u, .indexAddress = indices,
                                .indexCount = 36u};
    for (const std::string& problem : ValidateTriangles(mesh))
        LogError() << LogCategoryName{"BLAS"} << problem << End();
    const BlasGeometry geometry = DescribeTriangles(mesh);   // ready for the build
    // [/show]
    return geometry;
}

/// @component Instances
/// @lesson 114
/// @header RayTracing/AccelerationInputs.hpp
/// @what One placement of a bottom-level structure in the scene — its transform, the index shaders see, a visibility mask
/// @what and where its hit records start — packed as Vulkan wants it, or refused if a field does not fit its bits.
std::optional<VkAccelerationStructureInstanceKHR> InstanceExample(VkDeviceAddress blas)
{
    // [show]
    AsInstanceDesc desc;
    // column-major: the identity, moved 4 along x
    desc.transform = {1, 0, 0, 0,  0, 1, 0, 0,  0, 0, 1, 0,  4, 0, 0, 1};
    desc.customIndex = 17u;                      // gl_InstanceCustomIndexEXT
    desc.mask = 0x01u;                           // seen by rays whose mask includes bit 0
    desc.sbtOffset = 0u;
    desc.blas = blas;
    const auto instance = MakeInstance(desc);    // nothing if a field is out of range
    // [/show]
    return instance;
}

/// @component Acceleration structure memory
/// @lesson 118
/// @header RayTracing/AsMemory.hpp
/// @what Many structures packed into one buffer at the alignment Vulkan requires, with scratch planned for how the builds are
/// @what recorded — shared when one at a time, separate when batched — and a check that nothing overlaps.
VkDeviceSize AsMemoryExample(const std::vector<AsSizes>& sizes, VkDeviceSize scratchAlignment)
{
    // [show]
    const AsMemoryPlan plan =
        PlanAsMemory(sizes, scratchAlignment, BuildRecording::Batched);
    for (const std::string& problem :
         ValidateAsPlan(plan, sizes, scratchAlignment, BuildRecording::Batched))
        LogError() << LogCategoryName{"AS"} << problem << End();
    // [/show]
    return plan.storageBytes + plan.scratchBytes;
}

/// @component RtPipelineBuilder
/// @lesson 119
/// @header RayTracing/RtPipelineBuilder.hpp
/// @what A ray tracing pipeline: shaders by path, grouped as Vulkan needs — ray generation and miss on their own, hit groups
/// @what of closest and any hit — checked against the rules, with the indices the shader binding table refers to.
Result<void> RtPipelineExample(const Device& device, VkDescriptorSetLayout scene)
{
    // [show]
    RtPipelineBuilder rt;
    const uint32_t gen  = rt.AddShader("shaders/gen.rgen");
    const uint32_t sky  = rt.AddShader("shaders/sky.rmiss");
    const uint32_t lit  = rt.AddShader("shaders/lit.rchit");
    rt.AddGeneralGroup(gen);
    rt.AddGeneralGroup(sky);
    rt.AddTriangleHitGroup(lit);
    auto pipeline = rt.SetMaxRecursionDepth(1u).AddDescriptorSetLayout(scene).Build(device);
    // [/show]
    if (!pipeline) return pipeline.GetError();
    return {};
}

/// @component Shader binding table
/// @lesson 123
/// @header RayTracing/ShaderBindingTable.hpp
/// @what The device's limits read, the table laid out by them and checked at the address it will live at, and a
/// @what region as vkCmdTraceRaysKHR takes it.
VkStridedDeviceAddressRegionKHR SbtExample(VkPhysicalDevice physical, VkDeviceAddress tableAddress)
{
    // [show]
    const SbtLimits limits = QuerySbtLimits(physical);
    const SbtLayout layout = PlanSbt(limits, 2u, 3u, 0u);   // 2 miss, 3 hit, 0 callable
    for (const std::string& problem : ValidateSbt(layout, limits, tableAddress))
        LogError() << LogCategoryName{"SBT"} << problem << End();
    // The hit region for vkCmdTraceRaysKHR: the table's address added.
    const VkStridedDeviceAddressRegionKHR hit = StridedRegion(layout.hit, tableAddress);
    // [/show]
    return hit;
}

/// @component Hit records
/// @lesson 124
/// @header RayTracing/HitRecordPlan.hpp
/// @what One hit record per geometry per ray type, laid out so the instance offsets and the trace call's stride find the
/// @what right one — with instances that share geometry sharing records.
uint32_t HitPlanExample()
{
    // [show]
    const std::vector<InstanceHitRequest> instances{{.geometryCount = 3u},
                                                    {.geometryCount = 1u}};
    const HitRecordPlan plan = PlanHitRecords(instances, 2u);   // two ray types
    for (const std::string& problem : ValidateHitPlan(plan, instances))
        LogError() << LogCategoryName{"Hits"} << problem << End();
    const uint32_t shadowHitOfGeometry2 = RecordFor(plan, 0u, 2u, 1u);
    // [/show]
    return shadowHitOfGeometry2;
}

/// @component Hybrid frames
/// @lesson 128
/// @header RayTracing/HybridFrame.hpp
/// @what The barriers between writing instances, building the top-level structure and tracing from a fragment or compute
/// @what shader, each with the stages and access it needs, and a check that a set of barriers covers every hazard.
size_t HybridExample()
{
    // [show]
    const std::vector<HybridStep> frame{HybridStep::WriteInstances, HybridStep::BuildTlas,
                                        HybridStep::TraceFromFragment,
                                        HybridStep::TraceFromCompute};
    const std::vector<HybridBarrier> barriers = PlanHybridBarriers(frame);
    for (const std::string& problem : ValidateHybridBarriers(frame, barriers))
        LogError() << LogCategoryName{"Hybrid"} << problem << End();
    // [/show]
    return barriers.size();
}

/// @component Shadow rays
/// @lesson 129
/// @header RayTracing/ShadowRays.hpp
/// @what A shadow ray that does not hit the surface it starts on, its origin moved off it by 256 float steps, and stops
/// @what just short of the light; how far a scene may reach before the lift matters; which lights get a ray, budget allowing.
ShadowRay ShadowExample(const std::vector<LightCandidate>& lights)
{
    // [show]
    const Vec3 point{12.0f, 0.5f, -3.0f}, normal{0.0f, 1.0f, 0.0f};
    const Vec3 light{10.0f, 8.0f, -2.0f};
    const ShadowRay ray = MakeShadowRay(point, normal, light);   // origin, direction, range
    // of many lights, the 4 that matter most at this point get a ray
    const std::vector<uint32_t> traced = ChooseShadowedLights(lights, point, 4u);
    // [/show]
    (void)traced;
    return ray;
}

/// @component Trace budget
/// @lesson 133
/// @header RayTracing/TraceBudget.hpp
/// @what What tracing costs on this GPU, fitted from measurements, and the best combination of effects (shadows,
/// @what reflections, ambient occlusion, at the settings each offers) that fits the milliseconds a frame can spare.
std::optional<std::vector<uint32_t>> BudgetExample(const std::vector<CostSample>& measured,
                                                   const std::vector<std::vector<EffectOption>>& effects)
{
    // [show]
    const auto cost = FitLinearCost(measured);   // fixed ms + ms per million rays
    if (!cost) return std::nullopt;
    const auto choice = ChooseEffects(effects, *cost, 1920u, 1080u, 6.0);   // 6 ms to spend
    // [/show]
    return choice;
}
