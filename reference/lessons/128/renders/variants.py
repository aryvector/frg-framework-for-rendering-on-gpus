# Lesson 128: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 128. Each wrong version is one text change to the lesson's own answer file.
A = 'answer:src/RayTracing/HybridFrame.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8, By hand 2: the fragment trace given the compute stage
    ('frag_as_compute', A, '    case HybridStep::TraceFromFragment: return VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;',
     '    case HybridStep::TraceFromFragment: return VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;'),
    # Step 9, By hand 1: a new barrier for every reader
    ('every_reader', A, '            HybridBarrier* b = latestSince(t.lastWrite, i);\n            if (!b) b = &before(i);',
     '            HybridBarrier* b = &before(i);'),
    # Step 9, By hand 2: the resources looked at in the other order
    ('other_order', A, 'constexpr AsResource kOrder[] = {AsResource::Tlas, AsResource::Blas, AsResource::Instances};',
     'constexpr AsResource kOrder[] = {AsResource::Instances, AsResource::Blas, AsResource::Tlas};'),
    # Step 9, By hand 3: the readers kept past a write
    ('readers_kept', A, '                t.written = write;\n                t.readStages = 0u;', '                t.written = write;'),
    # Step 10, the table's three-build row: the check's readers kept past a write
    ('readers_kept_check', A, '                t.lastWrite = int(i);\n                t.readersSince.clear();',
     '                t.lastWrite = int(i);'),
    # Step 10, the contract's "a step's reads before its rewrites": the check walks the rewrites first
    ('writes_first', A, '        for (AsResource r : kOrder)                               // read after write\n        {\n            const SyncScope read = ReadScope(steps[i], r);\n            const Track& t = tracks[size_t(r)];\n            if (read.stage && t.lastWrite >= 0) check(uint32_t(t.lastWrite), i, WriteScope(steps[size_t(t.lastWrite)], r), read, true, r, "reads");\n        }\n        for (AsResource r : kOrder)                               // write after read, an execution dependency; write after write\n        {\n            const SyncScope write = WriteScope(steps[i], r);\n            const Track& t = tracks[size_t(r)];\n            if (!write.stage) continue;\n            for (uint32_t c : t.readersSince) check(c, i, SyncScope{ReadScope(steps[c], r).stage, 0u}, SyncScope{write.stage, 0u}, false, r, "rewrites");\n            if (t.lastWrite >= 0) check(uint32_t(t.lastWrite), i, WriteScope(steps[size_t(t.lastWrite)], r), write, true, r, "rewrites");\n        }\n',
     '        for (AsResource r : kOrder)                               // write after read, an execution dependency; write after write\n        {\n            const SyncScope write = WriteScope(steps[i], r);\n            const Track& t = tracks[size_t(r)];\n            if (!write.stage) continue;\n            for (uint32_t c : t.readersSince) check(c, i, SyncScope{ReadScope(steps[c], r).stage, 0u}, SyncScope{write.stage, 0u}, false, r, "rewrites");\n            if (t.lastWrite >= 0) check(uint32_t(t.lastWrite), i, WriteScope(steps[size_t(t.lastWrite)], r), write, true, r, "rewrites");\n        }\n        for (AsResource r : kOrder)                               // read after write\n        {\n            const SyncScope read = ReadScope(steps[i], r);\n            const Track& t = tracks[size_t(r)];\n            if (read.stage && t.lastWrite >= 0) check(uint32_t(t.lastWrite), i, WriteScope(steps[size_t(t.lastWrite)], r), read, true, r, "reads");\n        }\n'),
    # Step 10, By hand 2: the same bits exactly
    ('same_bits', A, 'bool Covers(VkFlags64 have, VkFlags64 need) { return (have & need) == need; }',
     'bool Covers(VkFlags64 have, VkFlags64 need) { return have == need; }'),
]

COMPILES = [
    # Step 8, Also required: a definition without the noexcept its declaration has
    ('readscope_no_noexcept', '#include <RayTracing/HybridFrame.hpp>\n'
     'namespace FRG::RayTracing\n{\nSyncScope ReadScope(HybridStep, AsResource) { return {}; }\n}\n', 'error', 'C2382'),
]
