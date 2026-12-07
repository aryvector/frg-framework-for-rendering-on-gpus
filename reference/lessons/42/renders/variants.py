# Lesson 42: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 42. Each wrong version is one change to the lesson's answer (answer/src); most are mutations.py's
# mistakes, made in the answer.
A = 'answer:src/Descriptors/BindlessTable.cpp'
D = 'answer:src/Descriptors/DescriptorSetLayout.cpp'
V = 'answer:src/Devices/Device.cpp'

NOT_CODE = {
    '#version 450': "GLSL, not C++: the tests' bindless.comp, as frg/tests/RawCompute.hpp quotes it above its SPIR-V "
                    "(lines 86-91); traces.cpp compiles the same text and dispatches it (step11)",
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8
    ('flag_missing', A,
     '         | VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT     // Add while a frame that binds it is in flight\n',
     ''),
    ('unsorted', A,
     '    std::sort(updates.begin(), updates.end(),\n'
     '              [](const BindlessUpdate& a, const BindlessUpdate& b) { return a.index < b.index; });\n',
     ''),
    ('dup_as_gap', A,
     '        if (index == run.firstIndex + run.count - 1u)    // the same slot again: the run does not grow\n'
     '            continue;\n',
     ''),
    ('last_lost', A,
     '    runs.push_back(run);\n    return runs;',
     '    return runs;'),
    ('gap_spanned', A,
     '        runs.push_back(run);                             // a gap: this run ends, a new one starts\n'
     '        run = WriteRun{index, 1u};\n',
     '        run.count = index - run.firstIndex + 1u;\n'),
    ('empty_one_zero', A,
     '    if (updates.empty())\n        return runs;',
     '    if (updates.empty())\n        return {WriteRun{0u, 0u}};'),
    # Step 9
    ('setter_not_stored', V,
     '    desc_.features.descriptorIndexing = enabled;',
     '    (void)enabled;'),
    ('no_count', D,
     'info.pNext = variableCount != 0u ? &variable : nullptr;',
     'info.pNext = nullptr;'),
    ('set_count_zero', D,
     '    variable.descriptorSetCount = 1u;\n',
     ''),
    # Step 10
    ('missing_no_comma', A,
     'missing += (missing.empty() ? "" : ", ") + std::string(name);',
     'missing += std::string(name);'),
    ('missing_last_left_out', A,
     '        {enabled.shaderSampledImageArrayNonUniformIndexing, "shaderSampledImageArrayNonUniformIndexing"},\n',
     ''),
    ('judged_by_flag', A,
     'const std::string missing = MissingDescriptorIndexing(device.EnabledVulkan12Features());',
     'const std::string missing = device.EnabledFeatures().descriptorIndexing ? "" : "descriptorIndexing";'),
    ('no_layout_flag', A,
     '                      .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT)\n',
     ''),
    ('no_pool_flag', A,
     '                    .AddFlags(VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT)\n',
     ''),
    ('slots_no_wait', A,
     'table.slots_ = BindlessIndexAllocator{capacity, framesInFlight};',
     'table.slots_ = BindlessIndexAllocator{capacity, 0u};'),
    # Step 11
    ('full_takes_zero', A,
     'const std::optional<uint32_t> index = slots_.Acquire();',
     'const std::optional<uint32_t> index = slots_.Acquire().value_or(0u);'),
    ('remove_always_true', A,
     '    return slots_.Release(index);',
     '    (void)slots_.Release(index);\n    return true;'),
    ('endframe_dropped', A,
     'void BindlessTable::EndFrame()\n{\n    slots_.EndFrame();\n}',
     'void BindlessTable::EndFrame()\n{\n}'),
    ('used_counts_pending', A,
     'uint32_t BindlessTable::Used() const noexcept\n{\n    return slots_.InUse();',
     'uint32_t BindlessTable::Used() const noexcept\n{\n    return slots_.InUse() + slots_.Pending();'),
]

COMPILES = []
