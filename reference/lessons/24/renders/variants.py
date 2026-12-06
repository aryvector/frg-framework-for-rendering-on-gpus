# Lesson 24: the page blocks that are not run, the wrong versions its By-hand answers describe, and what the compiler
# says. Read by frgtools/traces.py 24. Every function changed here is one this lesson's answer defines, so each wrong
# version is one text change to the answer's own file (C8); where renders/mutations.py has the same mistake, it is the
# same change, written against the answer's text.
from pathlib import Path
D = 'answer:src/Devices/Device.cpp'
P = 'answer:src/Pipelines/GraphicsPipelineBuilder.cpp'
R = 'answer:src/Rasterizer/Clipping.cpp'
CLIP = (Path(__file__).resolve().parent.parent / 'answer' / 'src' / 'Rasterizer' / 'Clipping.cpp').read_text()

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

KEEP = '            if (da >= 0.0f)\n                out.push_back(a);\n'
_s = CLIP.index('            if ((da > 0.0f && db < 0.0f)')
CROSS = CLIP[_s:CLIP.index('            }\n', _s) + len('            }\n')]
# Step 14: every check after the first joined by else
FIRST = '    if (!(v.width > 0.0f)) problems.push_back('
CHECKS = CLIP[CLIP.index(FIRST):CLIP.index('    return problems;')]
ELSE = CHECKS.replace('\n    if (', '\n    else if (')

VARIANTS = [
    # Step 9
    ('cull_sets_clip', D, '    desc_.features.shaderCullDistance = enabled;', '    desc_.features.shaderClipDistance = enabled;'),
    ('clamp_row_out', D,
     '    {&DeviceFeatures::depthClamp, &VkPhysicalDeviceFeatures::depthClamp, "depthClamp"},                       // Lesson 24\n', ''),
    ('clip_row_out', D,
     '    {&DeviceFeatures::shaderClipDistance, &VkPhysicalDeviceFeatures::shaderClipDistance, "shaderClipDistance"},\n', ''),
    # Step 10
    ('rule_ignores_device', P,
     '    if (desc.rasterization.depthClampEnable && !enabled.depthClamp)          // Lesson 24',
     '    if (desc.rasterization.depthClampEnable)          // Lesson 24'),
    # Step 9's point: Step 10's rule not written yet
    ('no_rule_yet', P,
     '    if (desc.rasterization.depthClampEnable && !enabled.depthClamp)          // Lesson 24\n'
     '        missing.push_back("depth clamp needs the depthClamp feature: DeviceBuilder::SetDepthClamp(true)");\n', ''),
    # Step 11
    ('near_at_most_0', R, '        if (p.z < 0.0f) outside |= ClipPlane::Near;', '        if (p.z <= 0.0f) outside |= ClipPlane::Near;'),
    ('size_of_w', R,
     '    if (p.x < -p.w) outside |= ClipPlane::MinusX;\n    if (p.x > p.w)  outside |= ClipPlane::PlusX;',
     '    if (p.x < -std::fabs(p.w)) outside |= ClipPlane::MinusX;\n    if (p.x > std::fabs(p.w))  outside |= ClipPlane::PlusX;'),
    ('clamp_low_as_is', R,
     '    const float low = std::min(viewport.minDepth, viewport.maxDepth);    // the range may run either way',
     '    const float low = viewport.minDepth;'),
    # Step 12
    ('x_as_centre', R,
     'FramebufferPosition{viewport.width * 0.5f * xd + viewport.x + viewport.width * 0.5f,',
     'FramebufferPosition{viewport.width * 0.5f * xd + viewport.x,'),
    ('flipped_y0', R,
     '    return VkViewport{0.0f, height, width, -height, minDepth, maxDepth};',
     '    return VkViewport{0.0f, 0.0f, width, -height, minDepth, maxDepth};'),
    # Step 13
    ('gl_near', R, '    case 4: return p.z;', '    case 4: return p.w + p.z;'),
    ('no_closing_edge', R,
     '            const ClipPosition& b = in[(i + 1) % in.size()];',
     '            if (i + 1 == in.size()) { if (Distance(a, plane) >= 0.0f) out.push_back(a); continue; }\n'
     '            const ClipPosition& b = in[i + 1];'),
    ('new_before_a', R, KEEP + CROSS, CROSS + KEEP),
    ('loose_crossing', R,
     '            if ((da > 0.0f && db < 0.0f) || (da < 0.0f && db > 0.0f))',
     '            if ((da >= 0.0f) != (db >= 0.0f))'),
    ('keep_only_above_0', R, KEEP, KEEP.replace('da >= 0.0f', 'da > 0.0f')),
    ('w_from_a', R, 'a.z + t * (b.z - a.z), a.w + t * (b.w - a.w)});', 'a.z + t * (b.z - a.z), a.w});'),
    ('t_from_b', R, '                const float t = da / (da - db);', '                const float t = db / (db - da);'),
    # Step 14
    ('nan_width_passes', R, '    if (!(v.width > 0.0f)) problems.push_back(', '    if (v.width <= 0.0f) problems.push_back('),
    ('negative_height_refused', R,
     '    if (std::fabs(v.height) > maxH)',
     '    if (v.height < 0.0f) problems.push_back("the height is negative");\n    if (std::fabs(v.height) > maxH)'),
    ('else_if', R, CHECKS, ELSE),
]

NARROW = ('#include <Rasterizer/Clipping.hpp>\n'
          'FRG::Rasterizer::FramebufferPosition Half(float width) { return FRG::Rasterizer::FramebufferPosition{width * 0.5, 0.0f, 0.0f}; }\n')
# Step 12, Also required: a double inside FramebufferPosition's braces; cl (TestEngine.bat's flags) refuses it, and the
# page quotes its words. With 0.5f it builds.
COMPILES = [
    ('narrowing_cl', NARROW, 'error', "error C2397: conversion from 'double' to 'float' requires a narrowing conversion"),
    ('half_as_float_ok', NARROW.replace('width * 0.5,', 'width * 0.5f,'), 'ok', ''),
]
