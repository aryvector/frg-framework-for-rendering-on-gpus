# Lesson 94: the page blocks that are not run, and the wrong versions its By-hand answers describe.
# Read by frgtools/traces.py 94. Each wrong version is one change to the answer's RenderTargets.cpp.
A = 'answer:src/FrameGraph/RenderTargets.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 7, By hand
    ('in_double', A, '    const float exact = float(size) * scale;',
     '    const double exact = double(size) * double(scale);'),
    ('up_as_round', A, 'rounding == TargetSize::Rounding::Up ? std::ceil(exact) : std::floor(exact);',
     'rounding == TargetSize::Rounding::Up ? std::round(exact) : std::floor(exact);'),
    ('width_only', A, '        if (before.width != after.width || before.height != after.height) recreate.push_back(i);',
     '        if (before.width != after.width) recreate.push_back(i);'),
    # Step 8, By hand
    ('plus_storage', A, '            case TargetUse::Storage: flags |= VK_IMAGE_USAGE_STORAGE_BIT; break;',
     '            case TargetUse::Storage: flags += VK_IMAGE_USAGE_STORAGE_BIT; break;'),
    # Step 9, By hand
    ('no_sort', A, '    std::stable_sort(order.begin(), order.end(),', '    if (false) std::stable_sort(order.begin(), order.end(),'),
    ('same_pass', A, '                if (!own[s] && busyUntil[s] < t.firstPass) slot = s;',
     '                if (!own[s] && busyUntil[s] <= t.firstPass) slot = s;'),
    ('last_free', A, '            for (size_t s = 0; s < busyUntil.size() && slot == busyUntil.size(); ++s)',
     '            for (size_t s = 0; s < busyUntil.size(); ++s)'),
    ('slot_by_place', A, '        plan.slotOf[i] = uint32_t(slot);',
     '        plan.slotOf[size_t(std::find(order.begin(), order.end(), i) - order.begin())] = uint32_t(slot);'),
    # Step 10, By hand
    ('overlap_lt', A, '            if (from <= to)\n', '            if (from < to)\n'),
]

COMPILES = [
    # Step 7, Also required: the definition without the header's noexcept
    ('noexcept_dropped',
     '#include <FrameGraph/RenderTargets.hpp>\nnamespace FRG::FrameGraph\n{\n'
     'VkExtent2D ResolveExtent(const TargetSize& size, VkExtent2D output)\n{\n'
     '    return size.mode == TargetSize::Mode::Absolute ? VkExtent2D{size.width, size.height} : output;\n}\n}\n',
     'error', "error C2382: 'FRG::FrameGraph::ResolveExtent': redefinition; different exception specifications"),
]
