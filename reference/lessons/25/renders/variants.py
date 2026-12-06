# Lesson 25: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl (MSVC
# 19.51, TestEngine.bat's flags) says about the lines the page says it refuses. Read by frgtools/traces.py 25.
# Each wrong version is one change to the lesson's answer (C8); most are mutations.py's mistakes, made in the answer.
D = 'answer:src/Devices/Device.cpp'
G = 'answer:src/Pipelines/GraphicsPipelineBuilder.cpp'
R = 'answer:src/Rasterizer/Rasterization.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 11
    ('row_left_out', D,
     '    {&DeviceFeatures::depthBiasClamp, &VkPhysicalDeviceFeatures::depthBiasClamp, "depthBiasClamp"},                 // Lesson 25\n',
     ''),
    ('row_name_misspelt', D,
     '"depthBiasClamp"},',
     '"depthBiasClmap"},'),
    # Step 12
    ('clamp_gt_zero', G,
     'desc.rasterization.depthBiasClamp != 0.0f',
     'desc.rasterization.depthBiasClamp > 0.0f'),
    ('dynamic_not_asked', G,
     ' && !dynamicBias && ',
     ' && '),
    ('clamp_percent_f', G,
     '"%g", static_cast<double>(desc.rasterization.depthBiasClamp)',
     '"%f", static_cast<double>(desc.rasterization.depthBiasClamp)'),
    ('rule_left_out', G,
     'if (desc.rasterization.depthBiasEnable && desc.rasterization.depthBiasClamp',
     'if (false && desc.rasterization.depthBiasEnable && desc.rasterization.depthBiasClamp'),
    # Step 13
    ('snap_truncate', R,
     'std::llrint(static_cast<double>(x) * scale), std::llrint(static_cast<double>(y) * scale)',
     'static_cast<int64_t>(static_cast<double>(x) * scale), static_cast<int64_t>(static_cast<double>(y) * scale)'),
    ('snap_llround', R,
     'std::llrint(static_cast<double>(x) * scale), std::llrint(static_cast<double>(y) * scale)',
     'std::llround(static_cast<double>(x) * scale), std::llround(static_cast<double>(y) * scale)'),
    ('snap_always_8', R,
     'std::ldexp(1.0, static_cast<int>(bits))',
     'std::ldexp(1.0, 8)'),
    ('edge_sign_turned', R,
     'return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);',
     'return (b.y - a.y) * (p.x - a.x) - (b.x - a.x) * (p.y - a.y);'),
    ('edge_in_float', R,
     'return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);',
     'return static_cast<int64_t>(float(b.x - a.x) * float(p.y - a.y) - float(b.y - a.y) * float(p.x - a.x));'),
    # Step 14
    ('classify_unturned', R,
     '    if (area < 0)\n        std::swap(v[1], v[2]);\n',
     ''),
    ('classify_no_area_kept', R,
     'return area != 0;',
     'return true;'),
    ('classify_sample_floored', R,
     'const SubpixelPosition p = SnapToSubpixel(x, y, bits);\n    bool onEdge = false;',
     'const SubpixelPosition p{static_cast<int64_t>(std::floor(double(x) * std::ldexp(1.0, int(bits)))),\n'
     '                             static_cast<int64_t>(std::floor(double(y) * std::ldexp(1.0, int(bits))))};\n    bool onEdge = false;'),
    ('classify_vertices_at_8', R,
     'v[i] = SnapToSubpixel(triangle[i].x, triangle[i].y, bits);',
     'v[i] = SnapToSubpixel(triangle[i].x, triangle[i].y, 8u);'),
    # Step 15
    ('topleft_y_up', R,
     'return dy < 0 || (dy == 0 && dx > 0);',
     'return dy > 0 || (dy == 0 && dx > 0);'),
    ('topleft_first_true', R,
     '        if (e < 0 || (e == 0 && !IsTopLeftEdge(v[i], v[(i + 1) % 3])))\n            return false;',
     '        if (e < 0)\n            return false;\n        if (e == 0)\n            return IsTopLeftEdge(v[i], v[(i + 1) % 3]);'),
    ('topleft_any_edge', R,
     '(e == 0 && !IsTopLeftEdge(v[i], v[(i + 1) % 3]))',
     'false'),
    # Step 16
    ('locations_swapped', R,
     '{0.875f, 0.375f}, {0.125f, 0.625f}, {0.625f, 0.875f}};',
     '{0.125f, 0.625f}, {0.875f, 0.375f}, {0.625f, 0.875f}};'),
    # Step 17
    ('slope_swapped', R,
     'DepthSlope{static_cast<float>((z1 * y2 - z2 * y1) / det), static_cast<float>((x1 * z2 - x2 * z1) / det)}',
     'DepthSlope{static_cast<float>((x1 * z2 - x2 * z1) / det), static_cast<float>((z1 * y2 - z2 * y1) / det)}'),
    ('maxslope_sum', R,
     'return std::max(std::fabs(slope.dzdx), std::fabs(slope.dzdy));',
     'return std::fabs(slope.dzdx) + std::fabs(slope.dzdy);'),
    ('maxslope_approx_ignored', R,
     '    if (approximate)\n        return std::max(std::fabs(slope.dzdx), std::fabs(slope.dzdy));\n',
     '    (void)approximate;\n'),
    # Step 18
    ('r_frexp', R,
     'std::ldexp(1.0f, std::ilogb(maxDepth) - 23)',
     'std::ldexp(1.0f, [&] { int e = 0; std::frexp(maxDepth, &e); return e; }() - 23)'),
    ('r_hidden_bit', R,
     'std::ilogb(maxDepth) - 23)',
     'std::ilogb(maxDepth) - 24)'),
    ('r_eq_zero', R,
     'if (!std::isnormal(maxDepth))',
     'if (maxDepth == 0.0f)'),
    ('bias_zero_ceiling', R,
     'if (clamp > 0.0f)',
     'if (clamp >= 0.0f)'),
    ('bias_slope_part_only', R,
     '        return std::min(bias, clamp);',
     '        return std::min(maxSlope * slopeFactor, clamp) + r * constantFactor;'),
]

H = '#include <Rasterizer/Rasterization.hpp>\n'
COMPILES = [
    # Step 13: the definitions outside namespace FRG::Rasterizer, with no using line
    ('outside_namespace', H + 'SubpixelPosition SnapToSubpixel(float x, float y, uint32_t bits) noexcept { return {int64_t(x), int64_t(y + bits)}; }\n',
     'error', 'error C4430: missing type specifier - int assumed'),
    # Step 13: noexcept left out of a definition
    ('noexcept_left_out', H + 'namespace FRG::Rasterizer {\n'
     'int64_t EdgeFunction(SubpixelPosition a, SubpixelPosition b, SubpixelPosition p) { return a.x + b.x + p.x; }\n}\n',
     'error', "error C2382: 'FRG::Rasterizer::EdgeFunction': redefinition; different exception specifications"),
    # Step 14: the default argument written again on the definition
    ('default_repeated', H + 'namespace FRG::Rasterizer {\n'
     'SampleCoverage ClassifySample(const std::array<FramebufferPosition, 3>& t, float x, float y, uint32_t bits = 8u) noexcept\n'
     '{ return t[0].x + x + y + bits > 0 ? SampleCoverage::Inside : SampleCoverage::Outside; }\n}\n',
     'error', "error C2572: 'FRG::Rasterizer::ClassifySample': redefinition of default argument: parameter 1"),
    # Step 14: cl's number is not the parameter's place: two repeated, on parameters 3 and 4, are its 1 and 2
    ('default_numbering', 'int f(int a, int b, int c = 2, int d = 3);\nint f(int a, int b, int c = 2, int d = 3) { return a + b + c + d; }\n',
     'error', "error C2572: 'f': redefinition of default argument: parameter 2"),
    # Step 14: cl counts only the default arguments written again: c, h's second default, repeated alone, is its 1
    # (were it counting every default argument, this would say "parameter 2")
    ('default_numbering_repeated', 'int h(int a, int b = 1, int c = 2);\nint h(int a, int b, int c = 2) { return a + b + c; }\n',
     'error', "error C2572: 'h': redefinition of default argument: parameter 1"),
]
