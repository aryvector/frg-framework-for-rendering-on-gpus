# Lesson 138: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 138. Each wrong version is one text change to the lesson's own answer file.
A = 'answer:src/PathTracing/Accumulation.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8, By hand 1: the weight worked out after the frame is counted
    ('weight_after', A,
     '    step.weight = float(double(samplesPerFrame) / double(state.samples + samplesPerFrame));   // before adding this frame\n'
     '    state.frames += 1u;\n    state.samples += samplesPerFrame;\n',
     '    state.frames += 1u;\n    state.samples += samplesPerFrame;\n'
     '    step.weight = float(double(samplesPerFrame) / double(state.samples + samplesPerFrame));\n'),
    # Step 8, By hand 2: weighted by frames, not samples
    ('by_frames', A, 'float(double(samplesPerFrame) / double(state.samples + samplesPerFrame))',
     'float(1.0 / double(state.frames + 1u))'),
    # Step 8, By hand 3: the new key not kept on a reset
    ('key_not_kept', A, '        state.key = now;\n', ''),
    # Step 10, By hand 1: no step back
    ('no_step_back', A,
     '    while (n > 1u && ExpectedNoise(sigmaPerSample, samplesPerFrame, n - 1u) <= targetNoise * (1.0 + 1e-12)) --n;\n',
     ''),
    # Step 10, By hand 2: the step back compares with the target exactly
    ('no_allowance', A, '<= targetNoise * (1.0 + 1e-12)) --n;', '<= targetNoise) --n;'),
    # Step 10, By hand 3: no "at least 1"
    ('no_at_least_1', A, 'uint64_t n = frames <= 1.0 ? 1u : uint64_t(std::ceil(frames));',
     'uint64_t n = uint64_t(std::ceil(frames));'),
    # Step 10, By hand 4: 1 - alpha for 2 - alpha
    ('one_minus_alpha', A, 'std::sqrt(alpha / (2.0 - alpha))', 'std::sqrt(alpha / (1.0 - alpha))'),
]

COMPILES = [
    # Step 8, Also required: NextAccumulationFrame defined without the header's noexcept
    ('noexcept_dropped',
     '#include <PathTracing/Accumulation.hpp>\nnamespace FRG::PathTracing\n{\n'
     'AccumulationStep NextAccumulationFrame(AccumulationState& state, const AccumulationKey& now, uint32_t samplesPerFrame)\n'
     '{\n    return {};\n}\n}\n',
     'error', "error C2382: 'FRG::PathTracing::NextAccumulationFrame': redefinition; different exception specifications"),
]
