# Lesson 118: the page blocks that are not run, and the wrong versions its By-hand answers describe.
# Read by frgtools/traces.py 118. Each wrong version is one change to the answer's AsMemory.cpp; Step 10's wrong
# versions are measured whole by renders/mutations.py instead (they need the tests' GPU runs and the layer's words).
A = 'answer:src/RayTracing/AsMemory.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8, By hand
    ('counts_updates', A, '            scratch += b.buildScratch;', '            scratch += b.updateScratch;'),
    ('storage_rounded', A, '        plan.storageBytes = storage;', '        plan.storageBytes = RoundUp(storage, kAsOffsetAlignment);'),
    ('aligned_once', A, '            scratch = RoundUp(scratch, scratchAlignment);',
     '            if (scratch == 0u) scratch = RoundUp(scratch, scratchAlignment);'),
    # Step 9, By hand
    ('overlap_le', A, '            if (from < to) problems.push_back("structures "', '            if (from <= to) problems.push_back("structures "'),
    ('from_min', A, '            const VkDeviceSize from = std::max(plan.structureOffsets[i], plan.structureOffsets[j]);',
     '            const VkDeviceSize from = std::min(plan.structureOffsets[i], plan.structureOffsets[j]);'),
    ('count_goes_on', A, '        return problems;                                               // nothing else can be checked',
     '        if (plan.structureOffsets.size() < n || plan.scratchOffsets.size() < n) return problems;'),
    ('end_batched_only', A, '        if (send > plan.scratchBytes)',
     '        if (recording == BuildRecording::Batched && send > plan.scratchBytes)'),
]

COMPILES = []
