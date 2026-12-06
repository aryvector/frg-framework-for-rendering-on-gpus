/**
 * @file    RtPipelineBuilder.hpp
 * @brief   Shader stages and shader groups for a ray tracing pipeline, by the rules.
 * @details Design discussion: lessons/119-the-ray-tracing-pipeline-builder.html
 *
 * A ray tracing pipeline is a list of stages and a list of groups that name
 * stages by index. Validate checks the specification's rules for groups
 * (VUIDs 03474, 03476, 03478 and 03479; 03475 and 03477 hold by construction: each
 * Add...Group sets every field its type does not use to VK_SHADER_UNUSED_KHR)
 * and its recursion limit (03589) in the framework's own
 * words, and one rule of the framework's: a ray generation group to start rays.
 */
#pragma once

#include <cstdint>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>

#include <Pipelines/GraphicsPipelineBuilder.hpp>   // ShaderStageDesc, Pipeline
#include <Core/Log.hpp>

namespace FRG::Devices
{
class Device;
} // namespace FRG::Devices

namespace FRG::RayTracing
{

/// @brief   True for the six ray tracing stages: ray generation, miss, closest hit, any hit, intersection, callable.
[[nodiscard]] bool IsRayTracingStage(Shaders::ShaderStage stage) noexcept;

/// Everything a ray tracing pipeline is made of.
struct RayTracingPipelineDesc final
{
    std::vector<Pipelines::ShaderStageDesc>                      stages;          ///< each: a file, SPIR-V, or a module of yours
    std::vector<VkRayTracingShaderGroupCreateInfoKHR> groups;          ///< referring to stages by index
    uint32_t                                          maxRecursionDepth{1u};
    std::vector<VkDescriptorSetLayout>                setLayouts;
    std::vector<VkPushConstantRange>                  pushConstants;
    VkPipelineLayout                                  layout{VK_NULL_HANDLE};   ///< yours; otherwise Build makes one
    std::vector<VkDynamicState>                       dynamicStates;            ///< RAY_TRACING_PIPELINE_STACK_SIZE, say
    VkPipelineCreateFlags                             flags{0u};
    VkPipelineCache                                   cache{VK_NULL_HANDLE};
    std::string                                       debugName;
    std::vector<void*>                                extensionStructs;         ///< extend VkRayTracingPipelineCreateInfoKHR
};

/// The pointer-linked structures one vkCreateRayTracingPipelinesKHR reads. Not copyable or movable. Its stages and
/// groups may be edited in place before the create call, to break one on purpose, as Lesson 119's measurements do
/// to the same Vulkan structures (in plain Vulkan: renders/measure119.cpp).
class RtPipelineAssembly final
{
public:
    RtPipelineAssembly() = default;
    RtPipelineAssembly(const RtPipelineAssembly&) = delete;
    RtPipelineAssembly& operator=(const RtPipelineAssembly&) = delete;
    RtPipelineAssembly(RtPipelineAssembly&&) = delete;
    RtPipelineAssembly& operator=(RtPipelineAssembly&&) = delete;

    VkRayTracingPipelineCreateInfoKHR                 info{};
    std::vector<VkPipelineShaderStageCreateInfo>      stages;
    std::vector<VkRayTracingShaderGroupCreateInfoKHR> groups;
    VkPipelineDynamicStateCreateInfo                  dynamic{};
};

/**
 * @brief   Fills @p out with the create-info @p desc describes: one stage per desc.stages entry — its module the
 *          matching non-null entry of @p modules, else the stage's own module — named by its entry point; the groups;
 *          the recursion depth; @p layout; a dynamic state only when there are dynamic states; your structures in pNext.
 * @warning @p out points into @p desc — entry point names — so @p desc must outlive it.
 */
void AssembleRayTracingPipeline(const RayTracingPipelineDesc& desc, std::span<const VkShaderModule> modules,
                                VkPipelineLayout layout, RtPipelineAssembly& out);

/**
 * @brief   Collects ray tracing stages and groups, checks them against the rules, and builds the pipeline.
 * @details AddShader and the Add...Group functions return the index the stage or group was given — groups refer to
 *          stages by index, and the shader binding table (Lesson 123) to groups — so those calls do not chain. A stage
 *          that is not a ray tracing stage is a bug: FRG_ASSERT.
 * @code
 * RtPipelineBuilder rt;
 * const uint32_t gen  = rt.AddShader("shaders/gen.rgen");
 * const uint32_t miss = rt.AddShader("shaders/sky.rmiss");
 * const uint32_t hit  = rt.AddShader("shaders/lit.rchit");
 * rt.AddGeneralGroup(gen); rt.AddGeneralGroup(miss); rt.AddTriangleHitGroup(hit);
 * auto pipeline = rt.SetMaxRecursionDepth(1u).AddDescriptorSetLayout(sceneLayout).Build(device);
 * @endcode
 */
class RtPipelineBuilder final
{
public:
    /// The class's log category: every member function's LogCategory() says "RayTracingPipeline".
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory() noexcept { return {"RayTracingPipeline"}; }
    /// Another category, named on the spot.
    [[nodiscard]] static constexpr Core::LogCategoryName LogCategory(std::string_view other) noexcept { return {other}; }
    uint32_t AddShader(const std::filesystem::path& file);                   ///< the stage from the extension
    uint32_t AddShader(const std::filesystem::path& file, Shaders::ShaderStage stage, std::vector<Shaders::ShaderDefine> defines = {});
    uint32_t AddShader(const Shaders::ShaderCode& code);
    uint32_t AddShader(VkShaderModule module, Shaders::ShaderStage stage, std::string entryPoint = "main");
    /// Ray generation, miss or callable: one stage on its own.
    uint32_t AddGeneralGroup(uint32_t stage);
    uint32_t AddTriangleHitGroup(uint32_t closestHit, uint32_t anyHit = VK_SHADER_UNUSED_KHR);
    uint32_t AddProceduralHitGroup(uint32_t intersection, uint32_t closestHit = VK_SHADER_UNUSED_KHR,
                                   uint32_t anyHit = VK_SHADER_UNUSED_KHR);

    RtPipelineBuilder& SetMaxRecursionDepth(uint32_t depth);
    RtPipelineBuilder& AddDescriptorSetLayout(VkDescriptorSetLayout layout);
    RtPipelineBuilder& AddPushConstantRange(VkShaderStageFlags stages, uint32_t offset, uint32_t size);
    RtPipelineBuilder& SetLayout(VkPipelineLayout layout);
    RtPipelineBuilder& AddDynamicState(VkDynamicState state);
    RtPipelineBuilder& AddFlags(VkPipelineCreateFlags flags);
    RtPipelineBuilder& SetCache(VkPipelineCache cache);
    RtPipelineBuilder& SetDebugName(std::string name);
    RtPipelineBuilder& AddExtensionStruct(void* structure);

    [[nodiscard]] const RayTracingPipelineDesc& Desc() const & noexcept { return desc_; }
    [[nodiscard]] RayTracingPipelineDesc Desc() && { return std::move(desc_); }

    /**
     * @brief   Every rule the stages and groups break, one sentence each. For each group in order:
     *          a stage index past the stages, "group 1: stage 7 does not exist; there are 3", for any field that names
     *          one; a general group's stage of another kind, "group 1: a general group's stage must be ray generation,
     *          miss or callable; stage 2 is a closest-hit stage"; a hit group's stages, in the order closest hit, any
     *          hit, intersection: "group 2: its closest hit, stage 1, is a miss stage", "group 2: its any hit, stage 2,
     *          is a closest-hit stage", "group 3: its intersection, stage 1, is a miss stage"; a procedural hit group
     *          without one, "group 3: a procedural hit group needs an intersection stage". Then, without a general
     *          group of a ray generation stage, "no ray generation group: nothing can start a ray"; and recursion deeper
     *          than @p deviceMaxRecursion, "recursion depth 32 exceeds the device's 31". Empty when it can be built.
     * @details Measured (Lesson 119): a closest hit naming the miss stage built a pipeline whose hits set no payload
     *          (it came back 0), recursion past the device's limit built one that traced, and no ray generation group
     *          built one nothing could trace with. The validation layer reported the first two, and stops them when its messenger answers
     *          VK_TRUE, as the tests' does; with the calls let through, Vulkan returned success for all three.
     */
    [[nodiscard]] std::vector<std::string> Validate(uint32_t deviceMaxRecursion) const;

    /**
     * @brief   Refuses what Validate reports, against the device's maxRayRecursionDepth (InvalidArgument, every
     *          sentence on its own line); loads or compiles each stage as the graphics builder does; makes the layout
     *          unless given one, and never destroys one given; assembles, and calls vkCreateRayTracingPipelinesKHR: a
     *          negative VkResult is VulkanCallFailed. Without the extension, ExtensionMissing. Logs "Ray tracing
     *          pipeline built: 3 stages, 3 groups" at Info; a failure once.
     */
    [[nodiscard]] Core::Result<Pipelines::Pipeline> Build(const Devices::Device& device) const;

private:
    uint32_t AddStage(Pipelines::ShaderStageDesc stage);
    RayTracingPipelineDesc desc_;
};

} // namespace FRG::RayTracing