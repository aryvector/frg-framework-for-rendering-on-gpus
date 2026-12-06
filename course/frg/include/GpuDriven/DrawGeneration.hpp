/**
 * @file    DrawGeneration.hpp
 * @brief   Turning a list of visible objects into one instanced draw per mesh, checking such draws, and comparing a
 *          GPU's with the reference.
 * @details Design discussion: lessons/93-indirect-command-generation.html
 *
 *          Lesson 85 wrote one command per visible object. Objects that share a mesh can share one instanced command
 *          instead: its instanceCount is how many of them are visible, and an instance list, read in the vertex shader
 *          at gl_InstanceIndex, says which object each instance is. Made in three phases, count, prefix sum, place: a
 *          counting sort with the mesh as the key (Lesson 93, Steps 1 to 4).
 */
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <vulkan/vulkan.h>

namespace FRG::GpuDriven
{

/// @brief Where one mesh's vertices sit in the shared vertex pool.
struct MeshRange final
{
    uint32_t firstVertex{0u};
    uint32_t vertexCount{0u};
};

/// @brief What to do with a mesh that has no visible object this frame.
enum class EmptyMeshes
{
    KeepSlot,   ///< A command with instanceCount 0: command m is always mesh m, and the number of commands is known.
    Compact,    ///< No command: fewer commands, and a number of them only the generator knows.
};

/// @brief The generated draws, and the list their instances index into.
struct GeneratedDraws final
{
    std::vector<VkDrawIndirectCommand> commands;
    /// @brief Object ids, grouped by mesh. Instance k of a command is instances[command.firstInstance + k], read in the
    ///        vertex shader as instances[gl_InstanceIndex].
    std::vector<uint32_t> instances;
};

/**
 * @brief   The CPU reference: one instanced draw per mesh for the visible objects.
 *
 * @par What must hold
 * Each mesh's @c firstInstance is the sum of the visible counts of the meshes before it (an exclusive prefix sum: the
 * first is 0). One command per mesh, in mesh order, or, when compacting, per mesh with a visible object: the mesh's
 * vertex range, its visible count as @c instanceCount. Each mesh's range of @c instances holds its visible objects in
 * the order given.
 *
 * @return  Nothing, if a visible object has no mesh: its id at or past @c meshOfObject.size(), or its mesh at or past
 *          @c meshes.size().
 */
[[nodiscard]] GeneratedDraws GenerateInstancedDraws(const std::vector<uint32_t>& visibleObjects,
                                                    const std::vector<uint32_t>& meshOfObject,
                                                    const std::vector<MeshRange>& meshes,
                                                    EmptyMeshes mode);

/**
 * @brief   Every way a set of generated draws is wrong for these inputs, with nothing to compare against.
 *
 * @par What to check, in this order
 * - Each command's vertex range is a mesh's: "command 2: 6 vertices from 8 are no mesh's".
 * - Each command's instances within the list: "command 2: instances 32 to 42, past the list's 32"; and each slot in one
 *   range only: "instance 5: in command 0's range and command 1's".
 * - Each instance an object of its command's mesh: "instance 3: object 7 is mesh 1's, in command 0's range"; or
 *   "instance 3: object 70, past the 64 objects".
 * - Every slot in some range, each run of slots in none said once: "instances 0 to 9: in no command's range", or
 *   "instance 20: in no command's range".
 * - The list holds each visible object once, by object: "object 12: visible, not in the list"; "object 12: in the list
 *   2 times"; "object 0: in the list, not visible".
 */
[[nodiscard]] std::vector<std::string> ValidateGeneratedDraws(const GeneratedDraws& draws,
                                                              const std::vector<uint32_t>& visibleObjects,
                                                              const std::vector<uint32_t>& meshOfObject,
                                                              const std::vector<MeshRange>& meshes);

/**
 * @brief   Differences between a GPU's generated draws and the CPU reference's.
 *
 * @details The GPU places objects with atomics, and Vulkan does not order a workgroup's invocations, so the order of
 *          the objects within a range is not the reference's on every GPU. The commands must match exactly; each range
 *          must hold the same objects, in any order.
 *
 * @par What to report, in this order
 * - "the GPU wrote 2 commands, the reference 3"; then the commands both have, each by itself.
 * - Each field of a command that differs: "command 1: firstInstance 21, the reference 10". Its range is then not read.
 * - A range past its list: "command 2: instances 32 to 42, past the GPU's list of 32" (or "the reference's").
 * - Each object one range holds more times than the other: "command 0: object 7 in the GPU's range, not the
 *   reference's"; "command 0: object 12 in the reference's range, not the GPU's".
 */
[[nodiscard]] std::vector<std::string> CompareGeneratedDraws(const GeneratedDraws& expected,
                                                             const GeneratedDraws& actual);

} // namespace FRG::GpuDriven