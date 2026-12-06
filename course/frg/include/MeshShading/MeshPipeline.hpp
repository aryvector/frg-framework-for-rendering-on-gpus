/**
 * @file    MeshPipeline.hpp
 * @brief   A pipeline with no vertex stage: what the device offers for it, the rules of its stages, the stages its
 *          push constants are for, a launch spread within the limits, and the SPIR-V that needs maintenance4.
 * @details Design discussion: lessons/89-the-meshlet-pipeline-builder.html
 *
 *          A mesh pipeline replaces the vertex input, the vertex shader and primitive assembly with one stage: each
 *          mesh workgroup writes its own vertices and primitives. vkCmdDrawMeshTasksEXT launches the workgroups by a
 *          count on three axes. A task stage, optional, runs first and launches the mesh workgroups itself. Both are
 *          VK_EXT_mesh_shader's, with features of their own.
 */
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>

namespace FRG::MeshShading
{

/// @brief The launch limits of a mesh pipeline: for the mesh stage, and for a task stage when there is one. All 0 until
///        read from a device: a device without mesh shaders launches nothing.
struct MeshLimits final
{
    uint32_t maxMeshWorkGroupCount[3]{0u, 0u, 0u};
    uint32_t maxMeshWorkGroupTotalCount{0u};
    uint32_t maxTaskWorkGroupCount[3]{0u, 0u, 0u};
    uint32_t maxTaskWorkGroupTotalCount{0u};
    uint32_t maxMeshOutputVertices{0u};
    uint32_t maxMeshOutputPrimitives{0u};
};

/// @brief What the device offers for mesh pipelines.
struct MeshSupport final
{
    bool       extension{false};    ///< VK_EXT_mesh_shader
    bool       meshShader{false};   ///< the meshShader feature
    bool       taskShader{false};   ///< the taskShader feature
    MeshLimits limits;              ///< VkPhysicalDeviceMeshShaderPropertiesEXT's; all 0 without the extension
};

/**
 * @brief   What @p physical offers for mesh pipelines.
 *
 * @par What must hold
 * @c extension is whether VK_EXT_mesh_shader is among the device's extensions. Without it, nothing more is asked of the
 * device, and the rest stays false and 0. With it, @c meshShader and @c taskShader are the two features of its
 * VkPhysicalDeviceMeshShaderFeaturesEXT, from vkGetPhysicalDeviceFeatures2, and @c limits come from its
 * VkPhysicalDeviceMeshShaderPropertiesEXT, from vkGetPhysicalDeviceProperties2.
 */
[[nodiscard]] MeshSupport QueryMeshSupport(VkPhysicalDevice physical);

/// @brief Which shader stages a pipeline is being given.
struct MeshPipelineStages final
{
    bool task{false};
    bool mesh{false};
    bool fragment{false};
    bool vertex{false};   ///< present only so that a vertex stage beside a task or mesh shader can be reported
};

/**
 * @brief   Every way these stages would be rejected.
 *
 * @par What to check
 * - A vertex stage beside a task or mesh shader: "a vertex shader beside a task or mesh shader
 *   (VUID-VkGraphicsPipelineCreateInfo-pStages-02095)".
 * - No mesh shader, and no vertex shader: "no mesh shader and no vertex shader
 *   (VUID-VkGraphicsPipelineCreateInfo-stage-02096)"; a task shader alone is not enough.
 *
 * A task shader is optional, and so is a fragment shader, as in a classic pipeline. Vertex input and input assembly
 * state are not checked: with a mesh shader Vulkan ignores them (Lesson 89, Step 3).
 */
[[nodiscard]] std::vector<std::string> ValidateMeshStages(const MeshPipelineStages& stages);

/**
 * @brief   The stage flags a push-constant range shared by the pipeline's stages must cover.
 *
 * @par What must hold
 * @c TASK, @c MESH and @c FRAGMENT, for whichever of them are present; never @c VERTEX.
 */
[[nodiscard]] VkShaderStageFlags PushConstantStages(const MeshPipelineStages& stages) noexcept;

/// @brief A workgroup count for vkCmdDrawMeshTasksEXT.
struct GroupCount final
{
    uint32_t x{0u};
    uint32_t y{0u};
    uint32_t z{0u};
};

/**
 * @brief   @p groups workgroups spread over x and y within the limits: the task limits when the pipeline has a task
 *          shader, the mesh limits when not.
 *
 * @par What must hold
 * None, or an x limit of 0: {0, 0, 0}. Within the x limit: {groups, 1, 1}. Otherwise {columns, rows, 1}: rows is
 * @p groups over the x limit rounded up, and columns @p groups over rows rounded up, both worked out in 64 bits. More
 * rows than the y limit, or columns times rows above the total limit: {0, 0, 0}, as one launch cannot hold them.
 *
 * @warning Columns times rows can be more than @p groups. The shader must make its number from its place,
 *          gl_WorkGroupID.x + gl_WorkGroupID.y * gl_NumWorkGroups.x, and do nothing past @p groups.
 */
[[nodiscard]] GroupCount SplitGroupCount(uint32_t groups, const MeshLimits& limits, bool taskShader = false) noexcept;

/**
 * @brief   Whether this SPIR-V declares its workgroup size with LocalSizeId, which needs the maintenance4 feature.
 *
 * @details glslang writes OpExecutionModeId LocalSizeId for a mesh or task shader compiled for Vulkan 1.3, and
 *          OpExecutionMode LocalSize for 1.2, from the same source; a compute shader of literal sizes gets LocalSize
 *          from both (Lesson 89, Step 4).
 *
 * @par What must hold
 * True when an instruction after the five-word header is opcode 331 (OpExecutionModeId) whose third word, the mode, is
 * 38 (LocalSizeId). An instruction's first word has its word count in the high 16 bits and its opcode in the low 16. A
 * word count of 0, or one that runs past the end, ends the walk: false, unless a LocalSizeId came before it.
 */
[[nodiscard]] bool NeedsMaintenance4(const std::vector<uint32_t>& spirv) noexcept;

} // namespace FRG::MeshShading