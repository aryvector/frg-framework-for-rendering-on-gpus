# Lesson 89: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl says.
# Read by frgtools/traces.py 89. Each wrong version is one change to the answer's MeshPipeline.cpp.
A = 'answer:src/MeshShading/MeshPipeline.cpp'
SPLIT_IF = '    if (rows > count[1] || columns * rows > total) return {};'
ROWS = '    const uint64_t rows = (uint64_t(groups) + count[0] - 1u) / count[0];   // 64 bits: the sum can pass 2^32'
M4 = '        if (opcode == 331u && words >= 3u && spirv[i + 2u] == 38u) return true;   // OpExecutionModeId LocalSizeId'
GUARD = '        if (words == 0u || i + words > spirv.size()) return false;   // malformed: stop rather than loop or overrun'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 7
    ('never_found', A, '        if (std::strcmp(e.extensionName, VK_EXT_MESH_SHADER_EXTENSION_NAME) == 0) support.extension = true;',
     '        (void)e;'),
    ('total_not_read', A, '    l.maxMeshWorkGroupTotalCount = properties.maxMeshWorkGroupTotalCount;\n', ''),
    ('no_stype', A, '    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT;\n', ''),
    ('task_from_mesh', A, '    support.taskShader = features.taskShader == VK_TRUE;',
     '    support.taskShader = features.meshShader == VK_TRUE;'),
    ('mesh_from_task', A, '        l.maxMeshWorkGroupCount[k] = properties.maxMeshWorkGroupCount[k];',
     '        l.maxMeshWorkGroupCount[k] = properties.maxTaskWorkGroupCount[k];'),
    # Step 8
    ('fragment_required', A, '    if (!stages.mesh && !stages.vertex)',
     '    if (!stages.fragment)\n        problems.push_back("no fragment shader");\n    if (!stages.mesh && !stages.vertex)'),
    ('vertex_added', A, '    return flags;   // never VERTEX: there is no vertex stage to read it',
     '    return flags | VK_SHADER_STAGE_VERTEX_BIT;'),
    ('task_counts', A, '    if (!stages.mesh && !stages.vertex)', '    if (!stages.mesh && !stages.task && !stages.vertex)'),
    ('vertex_beside_mesh_only', A, '    if (stages.vertex && (stages.task || stages.mesh))',
     '    if (stages.vertex && stages.mesh)'),
    ('task_left_out', A, '    if (stages.task) flags |= VK_SHADER_STAGE_TASK_BIT_EXT;\n', ''),
    # Step 9
    ('rows_on_x', A, '    return {uint32_t(columns), uint32_t(rows), 1u};', '    return {uint32_t(rows), uint32_t(columns), 1u};'),
    ('not_rounded', A, ROWS, '    const uint64_t rows = groups / count[0];'),
    ('one_row_on_y', A, '    if (groups <= count[0]) return {groups, 1u, 1u};', '    if (groups <= count[0]) return {1u, groups, 1u};'),
    ('zero_not_empty', A, '    if (groups == 0u) return {};', '    if (groups == 0u) return {0u, 1u, 1u};'),
    ('columns_the_limit', A,
     '    const uint64_t columns = (uint64_t(groups) + rows - 1u) / rows;   // as few as cover groups in that many rows',
     '    const uint64_t columns = count[0];'),
    ('y_unchecked', A, SPLIT_IF, '    if (columns * rows > total) return {};'),
    ('y_or_equal', A, SPLIT_IF, '    if (rows >= count[1] || columns * rows > total) return {};'),
    ('total_unchecked', A, SPLIT_IF, '    if (rows > count[1]) return {};'),
    ('total_or_equal', A, SPLIT_IF, '    if (rows > count[1] || columns * rows >= total) return {};'),
    ('mesh_always', A,
     '    const uint32_t* count = taskShader ? limits.maxTaskWorkGroupCount : limits.maxMeshWorkGroupCount;',
     '    const uint32_t* count = limits.maxMeshWorkGroupCount;'),
    # Step 10
    ('from_word_0', A, '    size_t i = 5u;   // past the header', '    size_t i = 0u;'),
    ('mode_unchecked', A, M4, '        if (opcode == 331u && words >= 3u) return true;'),
    ('swapped', A, '        const uint32_t words = spirv[i] >> 16u, opcode = spirv[i] & 0xFFFFu;',
     '        const uint32_t words = spirv[i] & 0xFFFFu, opcode = spirv[i] >> 16u;'),
    ('localsize_too', A, M4,
     '        if ((opcode == 331u && words >= 3u && spirv[i + 2u] == 38u) || opcode == 16u) return true;'),
    ('overrun', A, GUARD, '        if (words == 0u) return false;'),
    ('no_length_guard', A, M4, '        if (opcode == 331u && spirv[i + 2u] == 38u) return true;'),
]

COMPILES = [
    # Steps 8, 9 and 10, Also required: a definition without the header's noexcept
    ('noexcept_dropped', 'unsigned Flags(bool mesh) noexcept;\n'
     'unsigned Flags(bool mesh) { return mesh ? 128u : 0u; }\n'
     'int main() { return int(Flags(false)); }\n', 'error',
     "error C2382: 'Flags': redefinition; different exception specifications"),
]
