/**
 * @file    CommandTally.hpp
 * @brief   Counting what the CPU records for a frame, driven by the CPU or by the GPU.
 * @details Design discussion: lessons/110-measuring-what-the-cpu-stopped-doing.html
 *
 *          GPU-driven rendering is justified by what the CPU no longer does. This makes that countable: the commands
 *          each way records, for the same visible objects. The binds, pushes, draws and dispatches only. The rendering's
 *          begin and end and the barriers around the picture are the same either way; the GPU-driven frame also records
 *          a fill of its count and two barriers around the culling pass. None of these grows with the scene, and none
 *          is counted (Lesson 110, Step 1).
 */
#pragma once

#include <cstdint>
#include <vector>

namespace FRG::Profiling
{

enum class CmdOp : uint8_t { BindPipeline, BindDescriptors, PushConstants, Draw, Dispatch, DrawIndirect };

/// @brief One recorded command. arg: the pipeline or set bound, the bytes pushed,
///        the instances drawn, the workgroups dispatched, or the draws in an indirect call.
struct RecordedCmd final
{
    CmdOp    op{CmdOp::Draw};
    uint32_t arg{0u};
};

/// @brief A visible object, as the CPU-driven path sees it.
struct ObjectDraw final
{
    uint32_t object{0u};
    uint32_t material{0u};   ///< Its pipeline and descriptor set.
    uint32_t mesh{0u};
};

struct CommandTally final
{
    uint32_t pipelineBinds{0u};
    uint32_t descriptorBinds{0u};
    uint32_t pushConstantBytes{0u};
    uint32_t draws{0u};
    uint32_t dispatches{0u};
    uint32_t indirectDraws{0u};
    uint32_t commands{0u};
};

/**
 * @brief   What a CPU-driven frame records: for each object in the order given, its material's pipeline and descriptor
 *          set bound, only when they differ from what is bound; @p pushBytes of constants pushed; one draw.
 *
 * @par What must hold
 * Nothing is bound before the first object, so the first object binds whatever its material. For each object, in order:
 * when its material is not the one bound, a BindPipeline and a BindDescriptors of that material; then a PushConstants
 * of @p pushBytes; then a Draw of 1 instance.
 *
 * @warning Binding for every object whatever is already bound works and does the most work. Skipping a bind is worth
 *          something only when the objects arrive grouped, which is SortForState's job: measured on Lesson 93's scene,
 *          29 pipeline binds unsorted and 3 sorted, for the same 32 draws and the same picture (Lesson 110, Step 3).
 */
[[nodiscard]] std::vector<RecordedCmd> RecordCpuDriven(const std::vector<ObjectDraw>& visible,
                                                       uint32_t pushBytes);

/// @brief The objects grouped by material, then mesh; objects with the same material and mesh keep their order (a stable
///        sort).
[[nodiscard]] std::vector<ObjectDraw> SortForState(std::vector<ObjectDraw> objects);

/**
 * @brief   What a GPU-driven frame records: the culling pass's pipeline and set bound and its dispatch; then, for each
 *          material, its pipeline and set bound and one indirect draw of @p meshCount draws. @p meshCount is the meshes
 *          each material draws, the same number for every material in this model.
 *
 * @par What must hold
 * First a BindPipeline and a BindDescriptors with arg UINT32_MAX, the culling pass's, not a material's, and a Dispatch
 * of 1. Then, for each material m from 0: BindPipeline m, BindDescriptors m, DrawIndirect with arg @p meshCount.
 *
 * @details None of it depends on how many objects there are: 3 + 3 x materials commands. Measured on Lesson 93's scene,
 *          three materials: 12 commands recorded, as this says (Lesson 110, Step 2), and 12 again with the scene a
 *          hundred times over, 3200 visible objects (Lesson 110, Step 4). In that scene each mesh is its own material,
 *          so each indirect draw holds one draw: RecordGpuDriven(3, 1).
 */
[[nodiscard]] std::vector<RecordedCmd> RecordGpuDriven(uint32_t materialCount, uint32_t meshCount);

/// @brief Totals by kind: a bind of each kind counted, the pushes' bytes added up, the draws and dispatches counted, the
///        indirect draws counted as calls; commands counts every recorded command.
[[nodiscard]] CommandTally Tally(const std::vector<RecordedCmd>& cmds) noexcept;

} // namespace FRG::Profiling