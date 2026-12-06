# Lesson 22: the page blocks that are not run, the wrong versions its By-hand answers describe, and what the compiler
# says about the lines the page says it warns about or refuses. Read by frgtools/traces.py 22.
PA = 'answer:src/Rasterizer/PrimitiveAssembly.cpp'
GB = 'answer:src/Pipelines/GraphicsPipelineBuilder.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

# Each wrong version is one change to the answer's own file (traces.py links answer/src before the reference engine).
VARIANTS = [
    # Step 8
    ('strip_no_compare', PA, 'VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN:                   return n >= 2u ? n - 2u : 0u;',
     'VK_PRIMITIVE_TOPOLOGY_TRIANGLE_FAN:                   return n - 2u;'),
    ('list_rounds_up', PA, 'return n / 3u;', 'return (n + 2u) / 3u;'),
    ('stripadj_no_halve', PA, 'return n >= 4u ? (n - 4u) / 2u : 0u;', 'return n >= 4u ? n - 4u : 0u;'),
    ('stripadj_no_compare', PA, 'return n >= 4u ? (n - 4u) / 2u : 0u;', 'return (n - 4u) / 2u;'),
    # Step 9
    ('vertices_no_exist', PA, '    if (index >= count)\n        return {};\n', ''),
    ('strip_plain', PA, 'return {i, i + 1u + i % 2u, i + 2u - i % 2u};', 'return {i, i + 1u, i + 2u};'),
    ('fan_shared_first', PA, 'return {i + 1u, i + 2u, 0u};', 'return {0u, i + 1u, i + 2u};'),
    ('patch_from_i', PA, 'patch.push_back(patchControlPoints * i + k);', 'patch.push_back(i + k);'),
    # Step 10
    ('adj_alone_as_first', PA, '        if (count == 1u)\n            return {0u, 1u, 2u, 5u, 4u, 3u};', '        if (false)\n            return {0u, 1u, 2u, 5u, 4u, 3u};'),
    ('adj_last_v6', PA, 'i == count - 1u ? v + 5u : v + 6u', 'v + 6u'),
    ('adj_odd_even_swapped', PA, 'if (i % 2u == 1u)', 'if (i % 2u == 0u)'),
    ('linestripadj_as_list', PA, 'return {i, i + 1u, i + 2u, i + 3u};', 'return {4u * i, 4u * i + 1u, 4u * i + 2u, 4u * i + 3u};'),
    # Step 11
    ('provoking_from_list', PA, '    const bool first = mode == ProvokingVertex::First;\n',
     '    const bool first = mode == ProvokingVertex::First;\n'
     '    {\n        const std::vector<uint32_t> listed = PrimitiveVertices(topology, vertexCount, index, patchControlPoints);\n'
     '        return first ? listed.front() : listed.back();\n    }\n'),
    ('provoking_no_exist', PA,
     'if (topology == VK_PRIMITIVE_TOPOLOGY_PATCH_LIST || index >= PrimitiveCount(topology, vertexCount, patchControlPoints))',
     'if (topology == VK_PRIMITIVE_TOPOLOGY_PATCH_LIST)'),
    ('provoking_patch_default', PA,
     'if (topology == VK_PRIMITIVE_TOPOLOGY_PATCH_LIST || index >= PrimitiveCount(topology, vertexCount, patchControlPoints))',
     'if (index >= PrimitiveCount(topology, vertexCount, patchControlPoints))'),
    ('point_last_i1', PA, 'case VK_PRIMITIVE_TOPOLOGY_POINT_LIST:                     return i;',
     'case VK_PRIMITIVE_TOPOLOGY_POINT_LIST:                     return first ? i : i + 1u;'),
    # Step 12
    ('split_fixed_ffff', PA, '(restart != 0u && indices[k] == restart)', '(indices[k] == 0xFFFFu)'),
    ('split_no_zero_check', PA, '(restart != 0u && indices[k] == restart)', '(indices[k] == restart)'),
    ('split_restart_in_next', PA, 'start = k + 1u;', 'start = k;'),
    ('split_empty_kept', PA, 'if (k > start)', 'if (true)'),
    ('split_stops_early', PA, 'k <= indices.size()', 'k < indices.size()'),
    # Step 13
    ('validate_all', GB, 'if (desc_.primitiveRestart && !RestartAllowedWithoutFeature(desc_.topology))', 'if (desc_.primitiveRestart)'),
]

_ALL = ''.join(f'    case VK_PRIMITIVE_TOPOLOGY_{t}:\n' for t in [
    'POINT_LIST', 'LINE_LIST', 'LINE_STRIP', 'TRIANGLE_LIST', 'TRIANGLE_STRIP', 'TRIANGLE_FAN', 'LINE_LIST_WITH_ADJACENCY',
    'LINE_STRIP_WITH_ADJACENCY', 'TRIANGLE_LIST_WITH_ADJACENCY', 'TRIANGLE_STRIP_WITH_ADJACENCY', 'PATCH_LIST'])
_SWITCH = 'int f(VkPrimitiveTopology t)\n{\n    switch (t)\n    {\n' + _ALL + '        return 1;\n    }\n    return 0;\n}\n'

# What cl says, with TestEngine.bat's flags (/W3), as traces.py compiles each snippet.
COMPILES = [
    # Step 8's Deeper box: a switch over every topology but no default: cl says nothing at /W3 (renders/switch.out:
    # nothing at /W4 either; warning C4062 only with /w14062)
    ('maxenum_silent_w3', '#include <vulkan/vulkan.h>\nstatic_assert(VK_HEADER_VERSION == 357);\n' + _SWITCH, 'ok', ''),
    # Step 12's table: the 1.4.357 headers name 8-bit indices both ways, one value
    ('uint8_same_1_4', '#include <vulkan/vulkan.h>\nstatic_assert(VK_HEADER_VERSION == 357);\n'
     'static_assert(VK_INDEX_TYPE_UINT8 == VK_INDEX_TYPE_UINT8_EXT);\n', 'ok', ''),
    # Step 12: an IndexRun written in braces from two size_t values: cl refuses the narrowing
    ('indexrun_narrowing', '#include <Rasterizer/PrimitiveAssembly.hpp>\n#include <cstddef>\n'
     'FRG::Rasterizer::IndexRun f(std::size_t start, std::size_t length) { return FRG::Rasterizer::IndexRun{start, length}; }\n',
     'error', "error C2397: conversion from 'size_t' to 'uint32_t' requires a narrowing conversion"),
]
