# Lesson 23: the page blocks that are not run, the wrong versions its By-hand answers describe, and what the compiler
# says about the lines the page says it refuses or warns about. Read by frgtools/traces.py 23. Every wrong version is
# one change to the lesson answer's own files (CORRECTIONS C8).
D = 'answer:src/Devices/Device.cpp'
G = 'answer:src/Pipelines/GraphicsPipelineBuilder.cpp'
P = 'answer:src/Rasterizer/LinesAndPoints.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 10: your VkPhysicalDeviceFeatures2 never reaches its case, so it is chained beside Create's own
    ('chained_not_merged', D, 'case VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2:', 'case VK_STRUCTURE_TYPE_MAX_ENUM:'),
    # Step 10: Create's own structure chained only when a setter asked
    ('setter_only_chain', D, 'if (AnyWanted10(desc.features) || merged10)', 'if (AnyWanted10(desc.features))'),
    # Step 10: the merge's walk ends at inheritedQueries's offset, not just past it
    ('merge_stops_short', D, 'features + offsetof(VkPhysicalDeviceFeatures, inheritedQueries) + sizeof(VkBool32),',
     'features + offsetof(VkPhysicalDeviceFeatures, inheritedQueries),'),
    # Step 10: pEnabledFeatures also set, beside the chain (a macro: the one later create-info line gains it)
    ('enabled_features_too', D,
     "        chain.Add(reinterpret_cast<ChainNode*>(&on10));           // every Vulkan version has Vulkan 1.0's features",
     "        chain.Add(reinterpret_cast<ChainNode*>(&on10));\n"
     "#define ppEnabledExtensionNames pEnabledFeatures = &on10.features; info.ppEnabledExtensionNames"),
    # Step 11: stops at the first missing feature
    ('first_only', G, '    if (desc.rasterization.lineWidth != 1.0f && !dynamicWidth && !enabled.wideLines)',
     '    if (missing.empty() && desc.rasterization.lineWidth != 1.0f && !dynamicWidth && !enabled.wideLines)'),
    # Step 11: wideLines asked for however the width is given
    ('dynamic_ignored', G, '    if (desc.rasterization.lineWidth != 1.0f && !dynamicWidth && !enabled.wideLines)',
     '    if (desc.rasterization.lineWidth != 1.0f && !enabled.wideLines)'),
    # Step 11: the width printed with %f
    ('width_f', G, '"%g"', '"%f"'),
    # Step 11: the device's features asked before Validate's refusal
    ('features_first', G,
     '        return fail(Error(ErrorCode::InvalidArgument, "the pipeline description is not valid:" + all));\n    }\n    // What the device',
     '        if (!MissingDeviceFeatures(desc_, device.EnabledFeatures()).empty())\n'
     '            return fail(Error(ErrorCode::FeatureUnsupported, "the device lacks what the pipeline needs"));\n'
     '        return fail(Error(ErrorCode::InvalidArgument, "the pipeline description is not valid:" + all));\n    }\n    // What the device'),
    # Step 12: "on an edge?" asked before "outside?"
    ('onedge_first', P,
     '    if (dx > half || dy > half)\n        return PointCoverage::Outside;\n'
     '    if (dx == half || dy == half)                               // on the square\'s boundary: the GPU\'s choice\n'
     '        return PointCoverage::OnEdge;\n',
     '    if (dx == half || dy == half)\n        return PointCoverage::OnEdge;\n'
     '    if (dx > half || dy > half)\n        return PointCoverage::Outside;\n'),
    # Step 13: the loop draws `to` too
    ('last_drawn', P, 'for (int64_t k = 0; k < steps; ++k)', 'for (int64_t k = 0; k <= steps; ++k)'),
    # Step 13: rounded down, not to the nearest
    ('round_down', P, '    return 2 * r > den ? q + 1 : q;', '    return q;'),
    # Step 13: the line's y in float, slope first
    ('float_slope', P,
     '            int64_t y = Nearest(sign * (int64_t(from.y) * dx + (x - from.x) * dy), sign * dx, tie);',
     '            int64_t y = std::lround(from.y + (x - from.x) * (float(dy) / float(dx))); (void)sign;'),
    # Step 13: every tie the larger y
    ('every_tie_larger', P, '            if (tie && dx * dy > 0)', '            if (tie)'),
    # Step 13: no floor for a negative remainder
    ('no_floor', P, '    if (r < 0)  ', '    if (false)  '),
    # Step 14: the sizes subtracted unsigned
    ('count_unsigned', P, '    const int64_t difference = int64_t(drawn.size()) - int64_t(rule.size());',
     '    const size_t difference = drawn.size() - rule.size();'),
    # Step 14: every line judged by its columns
    ('by_columns', P, '    const bool xMajor = std::llabs(int64_t(to.y) - from.y) <= std::llabs(int64_t(to.x) - from.x);',
     '    const bool xMajor = true;'),
    # Step 14: two units allowed in y
    ('two_units_y', P, 'std::llabs(int64_t(r.y) - p.y) <= 1', 'std::llabs(int64_t(r.y) - p.y) <= 2'),
    # Step 10: the request copied whole into EnabledFeatures, only the rows corrected (the answer before 29 November)
    ('copy_then_rows', D,
     "    out.enabledFeatures_ = DeviceFeatures{};                    // every Vulkan 1.0 field false\n",
     "    out.enabledFeatures_ = desc.features;\n"),
    # Step 12: on an edge decided by x alone
    ('onedge_x_only', P, '    if (dx == half || dy == half)  ', '    if (dx == half)  '),
    # Step 15: bit 0 taken as the highest
    ('bit_from_high', P, '    return ((pattern >> bit) & 1u) != 0u;', '    return ((pattern >> (15u - bit)) & 1u) != 0u;'),
]

COMPILES = [
    # Step 10's reminder: .* binds more loosely than !
    ('not_binds_tighter', '#include <vulkan/vulkan.h>\n'
     'bool F(const VkPhysicalDeviceMeshShaderFeaturesEXT& s) {\n'
     '    VkBool32 VkPhysicalDeviceMeshShaderFeaturesEXT::* p = &VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader;\n'
     '    return !s.*p;\n}\n', 'error',
     "error C2678: binary '!': no operator found which takes a left-hand operand of type 'const VkPhysicalDeviceMeshShaderFeaturesEXT'"),
    ('not_with_brackets', '#include <vulkan/vulkan.h>\n'
     'bool F(const VkPhysicalDeviceMeshShaderFeaturesEXT& s) {\n'
     '    VkBool32 VkPhysicalDeviceMeshShaderFeaturesEXT::* p = &VkPhysicalDeviceMeshShaderFeaturesEXT::meshShader;\n'
     '    return !(s.*p);\n}\n', 'ok', ''),
    # Step 13: a Pixel in braces from two int64_t: cl refuses it
    ('pixel_narrowing', '#include <Rasterizer/LinesAndPoints.hpp>\n#include <cstdint>\n'
     'FRG::Rasterizer::Pixel F(int64_t x, int64_t y) { return FRG::Rasterizer::Pixel{x, y}; }\n',
     'error', "error C2397: conversion from 'int64_t' to 'int32_t' requires a narrowing conversion"),
    ('pixel_cast', '#include <Rasterizer/LinesAndPoints.hpp>\n#include <cstdint>\n'
     'FRG::Rasterizer::Pixel F(int64_t x, int64_t y) { return FRG::Rasterizer::Pixel{int32_t(x), int32_t(y)}; }\n',
     'ok', ''),
]
