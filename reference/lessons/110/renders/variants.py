# Lesson 110: the page blocks that are not run, and the wrong versions its By-hand answers describe.
# Read by frgtools/traces.py 110. Each wrong version is one change to the answer's CommandTally.cpp.
A = 'answer:src/Profiling/CommandTally.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 7, By hand
    ('push_calls', A, '            case CmdOp::PushConstants: t.pushConstantBytes += c.arg; break;',
     '            case CmdOp::PushConstants: ++t.pushConstantBytes; break;'),
    ('indirect_by_draws', A, '            case CmdOp::DrawIndirect: ++t.indirectDraws; break;',
     '            case CmdOp::DrawIndirect: t.indirectDraws += c.arg; break;'),
    ('no_indirect_case', A,
     '            case CmdOp::DrawIndirect: ++t.indirectDraws; break;               // calls; arg is the draws in each\n', ''),
    # Step 8, By hand
    ('no_flag', A, '        if (!anyBound || o.material != bound)', '        if (o.material != bound)'),
    ('unstable', A, '    std::stable_sort(objects.begin(), objects.end(),', '    std::sort(objects.begin(), objects.end(),'),
    ('mesh_first', A, '        return a.material != b.material ? a.material < b.material : a.mesh < b.mesh;',
     '        return a.mesh != b.mesh ? a.mesh < b.mesh : a.material < b.material;'),
    # Step 9, By hand
    ('culling_arg_0', A,
     '{CmdOp::BindPipeline, UINT32_MAX}, {CmdOp::BindDescriptors, UINT32_MAX}, {CmdOp::Dispatch, 1u}};',
     '{CmdOp::BindPipeline, 0u}, {CmdOp::BindDescriptors, 0u}, {CmdOp::Dispatch, 1u}};'),
    ('draws_per_mesh', A, '        cmds.push_back({CmdOp::DrawIndirect, meshCount});',
     '        for (uint32_t k = 0; k < meshCount; ++k) cmds.push_back({CmdOp::DrawIndirect, 1u});'),
]

_TALLY_NO_INDIRECT = (
    '#include <Profiling/CommandTally.hpp>\nnamespace FRG::Profiling\n{\n'
    'CommandTally Tally(const std::vector<RecordedCmd>& cmds) noexcept\n{\n    CommandTally t;\n'
    '    for (const RecordedCmd& c : cmds)\n    {\n        ++t.commands;\n        switch (c.op)\n        {\n'
    '            case CmdOp::BindPipeline: ++t.pipelineBinds; break;\n'
    '            case CmdOp::BindDescriptors: ++t.descriptorBinds; break;\n'
    '            case CmdOp::PushConstants: t.pushConstantBytes += c.arg; break;\n'
    '            case CmdOp::Draw: ++t.draws; break;\n'
    '            case CmdOp::Dispatch: ++t.dispatches; break;\n'
    '        }\n    }\n    return t;\n}\n}\n')

COMPILES = [
    # Step 7, By hand: a switch with no case for DrawIndirect and no default: cl at TestEngine.bat's /W3 says nothing
    ('no_indirect_case_quiet', _TALLY_NO_INDIRECT, 'ok', ''),
    # Step 7, Also required: Tally defined without the header's noexcept
    ('noexcept_dropped', _TALLY_NO_INDIRECT.replace(') noexcept\n{', ')\n{'),
     'error', "error C2382: 'FRG::Profiling::Tally': redefinition; different exception specifications"),
]
