# Lesson 84: the page blocks that are not run, and the wrong versions its By-hand answers describe.
# Read by frgtools/traces.py 84. Each wrong version is one change to the answer's ConditionalRendering.cpp.
A = 'answer:src/Commands/ConditionalRendering.cpp'
COPY = '    vkCmdCopyQueryPoolResults(cmd, pool, query, 1u, predicate, offset, 4u, VK_QUERY_RESULT_WAIT_BIT);'
ROOM = '    if (offset > bufferSize || bufferSize - offset < 4u)   // no 32-bit value fits from the offset'
EXEC = '    return (predicate != 0u) != inverted;   // the flag turns the test round'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 7, By hand
    ('inherited_from_other', A, '    support.inheritedConditionalRendering = conditional.inheritedConditionalRendering == VK_TRUE;',
     '    support.inheritedConditionalRendering = conditional.conditionalRendering == VK_TRUE;'),
    ('feature_struct_no_stype', A, '    conditional.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONDITIONAL_RENDERING_FEATURES_EXT;\n', ''),
    ('features2_no_stype', A, '    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;\n', ''),
    ('low_bit_only', A, EXEC, '    return ((predicate & 1u) != 0u) != inverted;'),
    ('inverted_ignored', A, EXEC, '    return predicate != 0u;'),
    # Step 8, By hand
    ('end_strict', A, ROOM, '    if (offset > bufferSize || bufferSize - offset <= 4u)'),
    ('room_no_past_test', A, ROOM, '    if (bufferSize - offset < 4u)'),
    ('stops_at_first', A, '"(VUID-VkConditionalRenderingBeginInfoEXT-buffer-01982)");\n',
     '"(VUID-VkConditionalRenderingBeginInfoEXT-buffer-01982)");\n    if (!problems.empty()) return problems;\n'),
    ('copy_usage_always', A, '    if (writtenByCopy && (usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) == 0u)',
     '    if ((usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) == 0u)'),
    # Step 9, By hand
    ('load_no_check', A, '    if (out.begin_ == nullptr || out.end_ == nullptr)', '    if (false)'),
    ('begin_inverted_ignored', A,
     '    info.flags = inverted ? VkConditionalRenderingFlagsEXT(VK_CONDITIONAL_RENDERING_INVERTED_BIT_EXT) : 0u;',
     '    info.flags = 0u;'),
    ('begin_offset_0', A, '    info.offset = offset;', '    info.offset = 0u;'),
    # Step 10, By hand
    ('copy_offset_0', A, COPY, COPY.replace('predicate, offset,', 'predicate, 0u,')),
    ('copy_64bit', A, COPY, COPY.replace('VK_QUERY_RESULT_WAIT_BIT', 'VK_QUERY_RESULT_WAIT_BIT | VK_QUERY_RESULT_64_BIT')),
]

COMPILES = []
