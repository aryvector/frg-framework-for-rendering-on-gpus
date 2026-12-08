# Lesson 55: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl (MSVC
# 19.51, TestEngine.bat's flags) says about the definition Step 9's "Also required" warns of. Read by frgtools/traces.py 55.
# Each wrong version is one change to the lesson's answer (answer/src/Pipelines/...), linked before the reference.
C = 'answer:src/Pipelines/Compute.cpp'
G = 'answer:src/Pipelines/GraphicsPipelineBuilder.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 9
    ('round_down', C, 'return items / local + (items % local != 0u ? 1u : 0u);', 'return items / local;'),
    ('textbook', C, 'return items / local + (items % local != 0u ? 1u : 0u);', 'return (items + local - 1u) / local;'),
    ('y_by_x', C, 'groups(problem.y, localSize.y)', 'groups(problem.y, localSize.x)'),
    ('zero_is_one', C, 'return 0u;                                          // no work per group',
     'return 1u;                                          // no work per group'),
    # Step 10
    ('count_from_size', C, 'limits.maxWorkGroupCount[axis] = l.maxComputeWorkGroupCount[axis];',
     'limits.maxWorkGroupCount[axis] = l.maxComputeWorkGroupSize[axis];'),
    ('axis0_for_all', C,
     'limits.maxWorkGroupCount[axis] = l.maxComputeWorkGroupCount[axis];\n'
     '        limits.maxWorkGroupSize[axis] = l.maxComputeWorkGroupSize[axis];',
     'limits.maxWorkGroupCount[axis] = l.maxComputeWorkGroupCount[0];\n'
     '        limits.maxWorkGroupSize[axis] = l.maxComputeWorkGroupSize[0];'),
    ('invocations_lost', C, '    limits.maxWorkGroupInvocations = l.maxComputeWorkGroupInvocations;\n', ''),
    # Step 11
    ('at_limit_refused', C, 'if (count[i] > limits.maxWorkGroupCount[i])', 'if (count[i] >= limits.maxWorkGroupCount[i])'),
    ('count_against_x', C, 'if (count[i] > limits.maxWorkGroupCount[i])', 'if (count[i] > limits.maxWorkGroupCount[0])'),
    ('product_32', C, 'uint64_t(localSize.x) * localSize.y * localSize.z;',
     'uint64_t(localSize.x * localSize.y * localSize.z);'),
    ('first_only', C, '    const uint64_t invocations =',
     '    if (!problems.empty())\n        return problems;\n    const uint64_t invocations ='),
    ('shared_lt', C, 'return bytesPerGroup <= limits.maxSharedMemorySize;', 'return bytesPerGroup < limits.maxSharedMemorySize;'),
    # Step 12
    ('words_keep', G,
     'SetShader(std::span<const uint32_t> spirv)\n{\n    desc_.shader = ShaderStageDesc{};\n',
     'SetShader(std::span<const uint32_t> spirv)\n{\n'),
    ('no_stage', G,
     'SetShader(std::span<const uint32_t> spirv)\n{\n    desc_.shader = ShaderStageDesc{};\n    desc_.shader.stage = ShaderStage::Compute;\n',
     'SetShader(std::span<const uint32_t> spirv)\n{\n    desc_.shader = ShaderStageDesc{};\n'),
    ('flags_assign', G, 'desc_.shader.flags |= flags;', 'desc_.shader.flags = flags;'),
    ('empty_range', G, '    if (reflection.pushConstantSize == 0u)\n        return *this;', '    if (false)\n        return *this;'),
    # Step 13
    ('graphics_bind_point', G, 'pipeline.bindPoint_ = VK_PIPELINE_BIND_POINT_COMPUTE;', 'pipeline.bindPoint_ = VK_PIPELINE_BIND_POINT_GRAPHICS;'),
    ('module_kept', G, 'made.emplace(std::move(*m));', '(void)new ShaderModule(std::move(*m));'),
    ('your_layout_destroyed', G, 'Pipeline::LayoutDeleter{});   // yours', 'Pipeline::LayoutDeleter{device.Handle()});   // yours'),
    ('no_specialization', G, '        info.stage.pSpecializationInfo = &specialization;\n', ''),
    ('no_cache', G, 'vkCreateComputePipelines(device.Handle(), desc_.cache, 1u,', 'vkCreateComputePipelines(device.Handle(), VK_NULL_HANDLE, 1u,'),
]

COMPILES = [
    ('noexcept_dropped',
     'struct DispatchSize { unsigned x; };\n'
     'DispatchSize DispatchFor(DispatchSize problem) noexcept;\n'
     'DispatchSize DispatchFor(DispatchSize problem) { return problem; }\n'
     'int main() { return static_cast<int>(DispatchFor(DispatchSize{1u}).x); }\n',
     'error', "error C2382: 'DispatchFor': redefinition; different exception specifications"),
]
