# Lesson 145: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 145. Each wrong version is one text change to the lesson's own answer file.
A = 'answer:src/PathTracing/Reservoir.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8, By hand 1: the weight added to the sum after the keep test
    ('sum_after', A,
     '    reservoir.weightSum += weight;                                 // the total first: the candidate\'s share is of it\n'
     '    reservoir.count += 1u;\n'
     '    if (u * reservoir.weightSum < weight)                          // u < weight / weightSum, as a multiplication',
     '    const bool keep = u * reservoir.weightSum < weight;\n'
     '    reservoir.weightSum += weight;\n'
     '    reservoir.count += 1u;\n'
     '    if (keep)'),
    # Step 8, By hand 2: <= in the keep test
    ('le', A, '    if (u * reservoir.weightSum < weight)', '    if (u * reservoir.weightSum <= weight)'),
    # Step 8, By hand 3: the target not kept with the sample
    ('target_not_kept', A, '        reservoir.targetPdf = targetPdf;\n', ''),
    # Step 8, further case: the keep test as a division
    ('division', A, '    if (u * reservoir.weightSum < weight)', '    if (u < weight / reservoir.weightSum)'),
    # Step 9, By hand 1: W without the count
    ('w_without_m', A, 'reservoir.weightSum / (float(reservoir.count) * reservoir.targetPdf);',
     'reservoir.weightSum / reservoir.targetPdf;'),
    # Step 9, By hand 2: no guard at all
    ('no_guard', A,
     '    reservoir.contributionWeight = (reservoir.count == 0u || reservoir.targetPdf <= 0.0f)\n'
     '                                       ? 0.0f                      // nothing kept: no estimate, not infinity\n'
     '                                       : reservoir.weightSum',
     '    reservoir.contributionWeight = reservoir.weightSum'),
    # Step 9, By hand 3: the target half of the guard only
    ('no_count_guard', A, '(reservoir.count == 0u || reservoir.targetPdf <= 0.0f)', '(reservoir.targetPdf <= 0.0f)'),
    # Step 9, Also required: a finalise that clears the sum as well
    ('sum_cleared', A, 'reservoir.weightSum / (float(reservoir.count) * reservoir.targetPdf);',
     'reservoir.weightSum / (float(reservoir.count) * reservoir.targetPdf);\n    reservoir.weightSum = 0.0f;'),
    # Step 10, By hand 1: the other's count left out of the weight
    ('without_m', A, 'targetPdfHere * other.contributionWeight * float(other.count),',
     'targetPdfHere * other.contributionWeight,'),
    # Step 10, By hand 2: the other's own target in the weight
    ('other_target', A, 'UpdateReservoir(into, other.sample, targetPdfHere * other.contributionWeight',
     'UpdateReservoir(into, other.sample, other.targetPdf * other.contributionWeight'),
    # Step 10, By hand 2: the other's own target kept
    ('other_target_kept', A, '                                      targetPdfHere, u);',
     '                                      other.targetPdf, u);'),
    # Step 10, By hand 3: the count not summed
    ('count_not_summed', A,
     '    into.count = before + other.count;                             // other stood for its count, not for one\n', ''),
    # Step 10, By hand 4: into finalised in the combine
    ('finalises', A, '    return kept;', '    FinalizeReservoir(into);\n    return kept;'),
    # Step 11, By hand 1: the product worked in 32 bits
    ('bits32', A, 'uint64_t(extent.width) * extent.height * sizeof(GpuReservoir)',
     'extent.width * extent.height * sizeof(GpuReservoir)'),
    # Step 11, By hand 2: the total one buffer's bytes
    ('one_buffer', A, 'plan.totalBytes = plan.bytesPerBuffer * plan.buffers;', 'plan.totalBytes = plan.bytesPerBuffer;'),
    # Step 11, By hand 3: W and the sum swapped
    ('swapped', A, 'return {reservoir.sample, reservoir.weightSum, reservoir.count, reservoir.contributionWeight};',
     'return {reservoir.sample, reservoir.contributionWeight, reservoir.count, reservoir.weightSum};'),
]

COMPILES = [
    # Step 8, Also required: UpdateReservoir defined without the header's noexcept
    ('update_no_noexcept',
     '#include <PathTracing/Reservoir.hpp>\nnamespace FRG::PathTracing\n{\n'
     'bool UpdateReservoir(Reservoir& r, uint32_t c, float w, float t, float u) { return u < w; }\n}\n',
     'error', "error C2382: 'FRG::PathTracing::UpdateReservoir': redefinition; different exception specifications"),
]
