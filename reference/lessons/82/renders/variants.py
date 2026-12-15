# Lesson 82: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl says.
# Read by frgtools/traces.py 82. Each wrong version is one change to the answer's IndirectCommands.cpp.
A = 'answer:src/Commands/IndirectCommands.cpp'
SIZE = '    if (drawCount > 0u && bufferSize < needed)'
STRIDE = '    if (drawCount > 1u && (stride % 4u != 0u || stride < commandSize))'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 7, By hand
    ('multi_from_first', A, '    return {features.multiDrawIndirect == VK_TRUE,',
     '    return {features.drawIndirectFirstInstance == VK_TRUE,'),
    ('max_one', A, '            properties.limits.maxDrawIndirectCount};', '            1u};'),
    # Step 8, By hand
    ('stop_at_first', A,
     '        problems.push_back("the buffer was made without VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT" + vuid + "buffer-02709)");',
     '        return {"the buffer was made without VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT" + vuid + "buffer-02709)"};'),
    ('size_strict', A, SIZE, '    if (drawCount > 0u && bufferSize <= needed)'),
    ('size_no_draws', A, SIZE, '    if (bufferSize < needed)'),
    ('stride_20', A, STRIDE,
     '    if (drawCount > 1u && (stride % 4u != 0u || stride < sizeof(VkDrawIndexedIndirectCommand)))'),
]

COMPILES = []
