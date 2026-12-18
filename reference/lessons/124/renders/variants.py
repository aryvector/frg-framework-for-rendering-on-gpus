# Lesson 124: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 124. Each wrong version is one text change to the lesson's own answer file.
A = 'answer:src/RayTracing/HitRecordPlan.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8, By hand 1: the offset taken after the block is added
    ('offset_after', A, '        plan.instanceOffsets.push_back(plan.recordCount);\n        plan.recordCount += instance.geometryCount * rayTypes;',
     '        plan.recordCount += instance.geometryCount * rayTypes;\n        plan.instanceOffsets.push_back(plan.recordCount);'),
    # Step 8, By hand 2: kUniqueBlock looked up in the map like any key
    ('unique_as_key', A, '        if (instance.shareKey != kUniqueBlock)\n        {\n            const auto found',
     '        if (true)\n        {\n            const auto found'),
    # Step 9, By hand 2: the end worked out in 32 bits
    ('end32', A, 'end = begin + uint64_t(instance.geometryCount) * plan.rayTypes;',
     'end = begin + instance.geometryCount * plan.rayTypes;'),
    # Step 9, By hand 3: blocks that touch taken to meet
    ('touching', A, 'begin < otherEnd && otherBegin < end)', 'begin <= otherEnd && otherBegin <= end)'),
    # Step 10, By hand 1: a shared block asked of every instance that shares it
    ('asked_again', A, '        if (instances[i].shareKey != kUniqueBlock && !filled.insert(instances[i].shareKey).second) continue;\n', ''),
]

COMPILES = []
