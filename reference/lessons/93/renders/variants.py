# Lesson 93: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl says.
# Read by frgtools/traces.py 93. Each wrong version is one change to the answer's DrawGeneration.cpp.
A = 'answer:src/GpuDriven/DrawGeneration.cpp'
PLACE = '    for (const uint32_t object : visibleObjects) draws.instances[cursor[meshOfObject[object]]++] = object;'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8
    ('cursor_not_moved', A, PLACE,
     '    for (const uint32_t object : visibleObjects) draws.instances[cursor[meshOfObject[object]]] = object;'),
    ('order_of_visibility', A, PLACE, '    draws.instances = visibleObjects;'),
    ('compact_always', A, '        if (mode == EmptyMeshes::Compact && count[m] == 0u) continue;',
     '        if (count[m] == 0u) continue;'),
    # Step 9
    ('gaps_none', A, '        problems.push_back(Slots("instance", s, e) + ": in no command\'s range");', '        (void)e;'),
    ('firstvertex_only', A,
     '            if (meshes[m].firstVertex == cmd.firstVertex && meshes[m].vertexCount == cmd.vertexCount) mesh = m;',
     '            if (meshes[m].firstVertex == cmd.firstVertex) mesh = m;'),
    ('owner_overwritten', A, '            else\n                owner[s] = int64_t(c);', '            owner[s] = int64_t(c);'),
    # Step 10
    ('differing_range_read', A,
     '        if (!same) continue;   // already reported: its objects would say the same again, or add nothing',
     '        (void)same;'),
    ('once_per_object', A, '            for (int64_t k = 0; k < (extra < 0 ? -extra : extra); ++k)', '            if (extra != 0)'),
]

COMPILES = []
