# Lesson 104: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl says.
# Read by frgtools/traces.py 104. Each wrong version is one change to the answer's ConservativeRasterization.cpp.
A = 'answer:src/Rasterizer/ConservativeRasterization.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 6
    ('always_found', A, '    if (!support.extension) return support;\n    VkPhysicalDeviceConservativeRasterizationPropertiesEXT c{};',
     '    support.extension = true;\n    VkPhysicalDeviceConservativeRasterizationPropertiesEXT c{};'),
    ('size_without', A, '    if (!support.extension) return support;\n    VkPhysicalDeviceConservativeRasterizationPropertiesEXT c{};',
     '    if (!support.extension) { support.maxExtraPrimitiveOverestimationSize = 0.5f; return support; }\n'
     '    VkPhysicalDeviceConservativeRasterizationPropertiesEXT c{};'),
    ('never_found', A,
     '        if (std::strcmp(e.extensionName, VK_EXT_CONSERVATIVE_RASTERIZATION_EXTENSION_NAME) == 0) support.extension = true;',
     '        (void)e;'),
    ('props_always', A, '    if (!support.extension) return support;\n    VkPhysicalDeviceConservativeRasterizationPropertiesEXT c{};',
     '    VkPhysicalDeviceConservativeRasterizationPropertiesEXT c{};'),
    ('degenerate_not_copied', A,
     '    support.degenerateTrianglesRasterized = c.degenerateTrianglesRasterized == VK_TRUE;\n', ''),
    # Step 7
    ('returns_early', A, '    if (!support.extension)\n        problems.push_back(',
     '    if (!support.extension)\n        return {"the device lacks VK_EXT_conservative_rasterization"};\n'
     '    if (false)\n        problems.push_back('),
    ('disabled_checked', A,
     '    if (mode == VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT) return problems;   // nothing asked of the device', ''),
    ('upper_only', A,
     '    if (!(extraSize >= 0.0f && extraSize <= support.maxExtraPrimitiveOverestimationSize))   // in every mode; NaN fails both',
     '    if (extraSize > support.maxExtraPrimitiveOverestimationSize)'),
    ('nan_through', A,
     '    if (!(extraSize >= 0.0f && extraSize <= support.maxExtraPrimitiveOverestimationSize))   // in every mode; NaN fails both',
     '    if (extraSize < 0.0f || extraSize > support.maxExtraPrimitiveOverestimationSize)'),
    ('size_only_over', A,
     '    if (!(extraSize >= 0.0f && extraSize <= support.maxExtraPrimitiveOverestimationSize))   // in every mode; NaN fails both',
     '    if (mode == VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT &&\n'
     '        !(extraSize >= 0.0f && extraSize <= support.maxExtraPrimitiveOverestimationSize))'),
    ('adjacency_not_checked', A,
     '                               topology == VK_PRIMITIVE_TOPOLOGY_LINE_STRIP ||\n'
     '                               topology == VK_PRIMITIVE_TOPOLOGY_LINE_LIST_WITH_ADJACENCY ||\n'
     '                               topology == VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY;',
     '                               topology == VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;'),
    ('mode_dropped', A, '    state.conservativeRasterizationMode = mode;\n', ''),
    # Step 8
    ('touching_separates', A, '    return tmax < smin || smax < tmin;', '    return tmax <= smin || smax <= tmin;'),
    ('grow_ignored', A,
     '    const double x0 = double(x) - grow, y0 = double(y) - grow, x1 = double(x) + 1.0 + grow, y1 = double(y) + 1.0 + grow;',
     '    const double x0 = double(x), y0 = double(y), x1 = double(x) + 1.0, y1 = double(y) + 1.0;'),
    ('one_winding', A,
     '        return (s[0] >= 0.0 && s[1] >= 0.0 && s[2] >= 0.0) || (s[0] <= 0.0 && s[1] <= 0.0 && s[2] <= 0.0);',
     '        return s[0] >= 0.0 && s[1] >= 0.0 && s[2] >= 0.0;'),
    ('edges_excluded', A,
     '        return (s[0] >= 0.0 && s[1] >= 0.0 && s[2] >= 0.0) || (s[0] <= 0.0 && s[1] <= 0.0 && s[2] <= 0.0);',
     '        return (s[0] > 0.0 && s[1] > 0.0 && s[2] > 0.0) || (s[0] < 0.0 && s[1] < 0.0 && s[2] < 0.0);'),
    ('centre_only', A,
     '    return inside(x, y) && inside(x + 1.0, y) && inside(x, y + 1.0) && inside(x + 1.0, y + 1.0);',
     '    return inside(x + 0.5, y + 0.5);'),
    ('no_normals', A, '        if (Separated(v, x0, y0, x1, y1, -ey, ex)) return false;', '        (void)ex; (void)ey;'),
    ('no_square_axes', A,
     "    if (Separated(v, x0, y0, x1, y1, 1.0, 0.0) || Separated(v, x0, y0, x1, y1, 0.0, 1.0)) return false;   // the square's axes",
     ''),
    ('grid_too_large', A, '    for (uint32_t y = 0; y < height; ++y)\n        for (uint32_t x = 0; x < width; ++x)',
     '    for (uint32_t y = 0; y <= height; ++y)\n        for (uint32_t x = 0; x <= width; ++x)'),
    ('disabled_counted', A, '    if (mode == VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT) return 0u;\n', ''),
]

COMPILES = [
    # Step 7, By hand: ConservativeState defined without the header's noexcept
    ('noexcept_dropped',
     '#include <Rasterizer/ConservativeRasterization.hpp>\nnamespace FRG::Rasterizer\n{\n'
     'VkPipelineRasterizationConservativeStateCreateInfoEXT ConservativeState(VkConservativeRasterizationModeEXT mode, '
     'float extraSize)\n{\n    VkPipelineRasterizationConservativeStateCreateInfoEXT state{};\n'
     '    state.conservativeRasterizationMode = mode;\n    state.extraPrimitiveOverestimationSize = extraSize;\n'
     '    return state;\n}\n}\n',
     'error', "error C2382: 'FRG::Rasterizer::ConservativeState': redefinition; different exception specifications"),
]
