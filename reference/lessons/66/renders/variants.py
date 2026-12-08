# Lesson 66: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl says of
# Step 7's three requirements. Read by frgtools/traces.py 66. Each wrong version is one change to the answer's
# RenderGraph.cpp.
A = 'answer:src/FrameGraph/RenderGraph.cpp'
WRITES = 'const bool writes = ((a.access | b.access) & kWriteAccesses) != 0u;'
RET = 'return Barrier{a.stage, a.access & kWriteAccesses, b.stage, b.access, a.layout, b.layout};'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8, By hand
    ('needs_same_usage_none', A, 'bool NeedsBarrier(Usage before, Usage after) noexcept\n{\n',
     'bool NeedsBarrier(Usage before, Usage after) noexcept\n{\n    if (before == after)\n        return false;\n'),
    ('needs_earlier_write_only', A, WRITES, 'const bool writes = (a.access & kWriteAccesses) != 0u;'),
    # Step 8's further case StorageWrite then StorageRead: the one mistake only that case catches
    ('needs_later_write_only', A, WRITES, 'const bool writes = (b.access & kWriteAccesses) != 0u;'),
    ('needs_layouts_ignored', A, 'return writes || a.layout != b.layout;', 'return writes;'),
    ('needs_any_access', A, WRITES, 'const bool writes = ((a.access | b.access) & (kWriteAccesses | kReadAccesses)) != 0u;'),
    # Step 9: the source keeps the reads; the destination keeps only the writes
    ('barrier_reads_in_source', A, RET, 'return Barrier{a.stage, a.access, b.stage, b.access, a.layout, b.layout};'),
    ('barrier_dst_writes_only', A, RET,
     'return Barrier{a.stage, a.access & kWriteAccesses, b.stage, b.access & kWriteAccesses, a.layout, b.layout};'),
    # Step 10, By hand
    ('over_all_commands_plain', A,
     '    if ((wide & VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT) != 0u)\n'
     '        return true;                                             // a bit of its own, not the others ORed together\n', ''),
    ('over_differs_only', A, 'return covers && differs;', 'return differs;'),
    ('over_layouts_compared', A, 'proposed.srcAccess != required.srcAccess || proposed.dstAccess != required.dstAccess;',
     'proposed.srcAccess != required.srcAccess || proposed.dstAccess != required.dstAccess ||\n'
     '                         proposed.oldLayout != required.oldLayout;'),
    ('over_shader_read_everything', A,
     'need &= ~(VK_ACCESS_2_SHADER_SAMPLED_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT);',
     'need &= ~(kReadAccesses | kWriteAccesses);'),
    ('over_graphics_vertex', A, 'VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);',
     'VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT |\n'
     '                  VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT);'),
]

# Step 7's "Also required": what cl (MSVC 19.51, TestEngine.bat's flags, /W3) says of a switch over an enum class
SW = 'enum class U { A, B, C };\n'
COMPILES = [
    # (no `return` after the switch: C4715 comes from code generation, which these checks (cl /Zs) never reach; it is
    # measured with cl /c in renders/switch.out, noreturn.cpp)
    # a definition without the declaration's noexcept is refused
    ('definition_without_noexcept_refused', SW + 'int F(U u) noexcept;\nint F(U u) { return u == U::A; }\n', 'error', 'C2382'),
    # a missed enumerator, at TestEngine.bat's /W3: nothing (renders/switch.out has /W4 and /w14062)
    ('missed_enumerator_silent', SW + 'int F(U u) noexcept { switch (u) { case U::A: return 1; case U::B: return 2; } return 0; }\n',
     'ok', ''),
]
