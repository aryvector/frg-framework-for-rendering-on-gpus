# Lesson 123: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 123. Each wrong version is one text change to the lesson's own answer file.
A = 'answer:src/RayTracing/ShaderBindingTable.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 9, By hand 2: the ray generation region not rounded up to the base alignment
    ('raygen_not_rounded', A, '    const VkDeviceSize first = SbtAlign(stride, limits.baseAlignment);',
     '    const VkDeviceSize first = stride;'),
    # Step 9, By hand 3: an empty region moves the place reached
    ('empty_moves_end', A, '        if (count > 0u) end = region.offset + region.size;', '        end = region.offset + region.size;'),
    # Step 10, By hand 1: the walk stops at the first sentence
    ('first_only', A, '        if (r.region.size == 0u) continue;\n',
     '        if (r.region.size == 0u || !problems.empty()) continue;\n'),
    # Step 10, By hand 3: the remainder of the offset alone
    ('offset_alone', A, '(tableAddress + r.region.offset) % limits.baseAlignment', 'r.region.offset % limits.baseAlignment'),
    # Step 10, By hand 4: a region ending at the total said to be past it
    ('end_ge', A, '        if (end > layout.totalSize)', '        if (end >= layout.totalSize)'),
    # Step 11, By hand 2: records a handle apart, not a stride apart
    ('records_handle_apart', A, '            std::memcpy(&table[p.region.offset + k * p.region.stride]',
     '            std::memcpy(&table[p.region.offset + k * limits.handleSize]'),
    # Step 11, By hand 3: each record written as soon as it is checked
    ('write_while_checking', A,
     '            if (end > p.region.size || p.region.offset + end > table.size()) return false;\n',
     '            if (end > p.region.size || p.region.offset + end > table.size()) return false;\n'
     '            std::memcpy(&table[p.region.offset + k * p.region.stride], &handles[size_t(p.ids[k]) * limits.handleSize],\n'
     '                        limits.handleSize);\n'),
]

COMPILES = []
