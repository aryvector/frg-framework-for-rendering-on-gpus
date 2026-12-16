# Lesson 100: the page blocks that are not run, and the wrong versions its By-hand answers describe.
# Read by frgtools/traces.py 100. Each wrong version is one change to the answer's DynamicState.cpp.
A = 'answer:src/Pipelines/DynamicState.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 9, By hand
    ('unrestricted_never_read', A,
     '    support.topologyUnrestricted = limits.dynamicPrimitiveTopologyUnrestricted == VK_TRUE;',
     '    support.topologyUnrestricted = false;'),
    ('chained_without_it', A, '    if (!support.extension3) return support;\n', ''),
    # Step 10, By hand
    ('one_column', A, '    const float a = m[0], b = m[4], c = m[8];', '    const float a = m[0], b = m[1], c = m[2];'),
    ('sign_of_x', A, '    return determinant < 0.0f;', '    return a < 0.0f;'),
    ('at_or_below', A, '    return determinant < 0.0f;', '    return determinant <= 0.0f;'),
    # Step 11, By hand
    ('static_never_invalidates', A,
     '    std::erase_if(valid_, [&](VkDynamicState s) { return !Has(dynamic_, s); });', ''),
    ('everything_invalidated', A,
     '    std::erase_if(valid_, [&](VkDynamicState s) { return !Has(dynamic_, s); });', '    valid_.clear();'),
    ('since_bind_not_once', A, '    if (!Has(sinceBind_, state)) sinceBind_.push_back(state);',
     '    sinceBind_.push_back(state);'),
    ('no_pipeline_then_rest', A, '        problems.push_back("no pipeline is bound");\n        return problems;',
     '        problems.push_back("no pipeline is bound");'),
    ('static_lines_first', A,
     '    for (const VkDynamicState s : dynamic_)\n        if (!Has(valid_, s))\n            problems.push_back(Named(s) + " is dynamic in the bound pipeline and has no value set" + MissingVuid(s));\n'
     '    for (const VkDynamicState s : sinceBind_)\n        if (!Has(dynamic_, s))\n            problems.push_back(Named(s) + " was set, but the bound pipeline has it static (VUID-vkCmdDraw-None-08608)");',
     '    for (const VkDynamicState s : sinceBind_)\n        if (!Has(dynamic_, s))\n            problems.push_back(Named(s) + " was set, but the bound pipeline has it static (VUID-vkCmdDraw-None-08608)");\n'
     '    for (const VkDynamicState s : dynamic_)\n        if (!Has(valid_, s))\n            problems.push_back(Named(s) + " is dynamic in the bound pipeline and has no value set" + MissingVuid(s));'),
    # Step 12, By hand
    ('tracker_not_told', A, '        for (const VkDynamicState s : DrawStateDynamics()) tracker->Set(s);', '        (void)tracker;'),
    ('stencil_never_recorded', A, '    if (state.stencil)\n        RecordStencilState(cmd, *state.stencil, tracker);', '    (void)0;'),
]

COMPILES = [
    # Step 10, Also required: Mirrors defined without the header's noexcept
    ('noexcept_dropped',
     '#include <Pipelines/DynamicState.hpp>\nnamespace FRG::Pipelines\n{\n'
     'bool Mirrors(std::span<const float, 16> m)\n{\n    return m[0] < 0.0f;\n}\n}\n',
     'error', "error C2382: 'FRG::Pipelines::Mirrors': redefinition; different exception specifications"),
]
