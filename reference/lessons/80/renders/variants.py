# Lesson 80: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl says.
# Read by frgtools/traces.py 80. Each wrong version is one change to the answer's Timestamps.cpp.
A = 'answer:src/Profiling/Timestamps.cpp'
MASK = '    const uint64_t mask = props.validBits >= 64u ? ~0ull : (1ull << props.validBits) - 1ull;'
DELTA = '    const uint64_t delta = ((end & mask) - (begin & mask)) & mask;'
AVAIL = '        if (begin[1] != 0u && end[1] != 0u) times[k] = ElapsedNanoseconds(begin[0], end[0], props_);'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 7, By hand
    ('wrap_not_masked', A, DELTA, '    const uint64_t delta = (end & mask) - (begin & mask);'),
    ('mask_short', A, MASK,
     '    const uint64_t mask = props.validBits >= 64u ? ~0ull : (1ull << (props.validBits - 1u)) - 1ull;'),
    ('period_ignored', A, '    return double(delta) * double(props.period);', '    return double(delta);'),
    ('float_ticks', A, '    return double(delta) * double(props.period);',
     '    return double(float(delta) * props.period);'),
    # Step 8, By hand
    ('bits_always_64', A,
     '    return TimestampProperties{properties.limits.timestampPeriod, families[queueFamily].timestampValidBits};',
     '    return TimestampProperties{properties.limits.timestampPeriod, 64u};'),
    # Step 9, By hand
    ('begin_no_check', A,
     '    FRG_ASSERT(region < regions_, "a region past the timer\'s last");\n'
     '    if (region >= regions_) return;   // past the pool: nothing recorded, under a handler that lets the program go on\n'
     '    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT',
     '    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT'),
    # Step 10, By hand
    ('not_ready_error', A, '    if (r != VK_SUCCESS && r != VK_NOT_READY) return', '    if (r != VK_SUCCESS) return'),
    ('swapped', A, AVAIL,
     '        if (begin[1] != 0u && end[1] != 0u) times[k] = ElapsedNanoseconds(end[0], begin[0], props_);'),
    ('one_too_many', A, '    }\n    return times;', '    }\n    times.push_back(std::nullopt);\n    return times;'),
    ('begin_avail_only', A, AVAIL, '        if (begin[1] != 0u) times[k] = ElapsedNanoseconds(begin[0], end[0], props_);'),
    ('avail_ignored', A, AVAIL, '        times[k] = ElapsedNanoseconds(begin[0], end[0], props_);'),
    # Step 11, By hand
    ('zero_allowed', A, '        if (region.nanoseconds <= 0.0)', '        if (region.nanoseconds < 0.0)'),
    ('frame_ge', A, '        else if (region.nanoseconds > frameNanoseconds)',
     '        else if (region.nanoseconds >= frameNanoseconds)'),
    ('first_from_zero', A, '    if (!previous) return sample;', '    if (!previous) return alpha * sample;'),
    ('weights_swapped', A, '    return *previous + alpha * (sample - *previous);',
     '    return sample + alpha * (*previous - sample);'),
]

COMPILES = [
    # Step 9, Also required: a definition without the header's noexcept
    ('noexcept_dropped', 'struct Timer { unsigned Regions() const noexcept; unsigned regions_ = 2u; };\n'
     'unsigned Timer::Regions() const { return regions_; }\nint main() { return int(Timer{}.Regions()); }\n', 'error',
     "error C2382: 'Timer::Regions': redefinition; different exception specifications"),
]
