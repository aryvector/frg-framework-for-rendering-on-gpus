# Lesson 45: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 45. Each wrong version is one change to the lesson's answer (answer/src); most are mutations.py's
# mistakes, made in the answer.
D = 'answer:src/Devices/Device.cpp'
P = 'answer:src/Pipelines/GraphicsPipelineBuilder.cpp'
M = 'answer:src/Rasterizer/Multisample.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 9
    ('alpha_setter_nothing', D, '    desc_.features.alphaToOne = enabled;\n', '    (void)enabled;\n'),
    ('row_left_out', D,
     '    {&DeviceFeatures::sampleRateShading, &VkPhysicalDeviceFeatures::sampleRateShading, "sampleRateShading"},    // Lesson 45\n',
     ''),
    ('name_misspelt', D, '"sampleRateShading"},    // Lesson 45', '"sampleRateShadin"},    // Lesson 45'),
    ('alpha_sets_both', D, '    desc_.features.alphaToOne = enabled;\n',
     '    desc_.features.alphaToOne = enabled;\n    desc_.features.sampleRateShading = enabled;\n'),
    # Step 10
    ('shading_unchecked', P,
     '    if (desc.multisample.sampleShadingEnable && !enabled.sampleRateShading)\n',
     '    if (false)\n'),
    ('alpha_else', P,
     '    if (desc.multisample.alphaToOneEnable && !enabled.alphaToOne)\n',
     '    else if (desc.multisample.alphaToOneEnable && !enabled.alphaToOne)\n'),
    # Step 11
    ('not_chained', M, '    properties.pNext = &v12;\n', ''),
    ('depth_from_colour', M, 'out.depth = limits.framebufferDepthSampleCounts;', 'out.depth = limits.framebufferColorSampleCounts;'),
    ('integer_from_colour', M, 'out.integerColor = v12.framebufferIntegerColorSampleCounts;',
     'out.integerColor = limits.framebufferColorSampleCounts;'),
    ('independent_swapped', M, 'out.independentResolveNone = v12.independentResolveNone == VK_TRUE;',
     'out.independentResolveNone = v12.independentResolve == VK_TRUE;'),
    # Step 12
    ('at_most_ignored', M, 'if (bit <= static_cast<uint32_t>(atMost) && (allowed & bit) != 0u)', 'if ((allowed & bit) != 0u)'),
    ('zero_when_none', M, '    return VK_SAMPLE_COUNT_1_BIT;           // one sample',
     '    return static_cast<VkSampleCountFlagBits>(0);           // one sample'),
    ('at_most_excluded', M, 'if (bit <= static_cast<uint32_t>(atMost) && (allowed & bit) != 0u)',
     'if (bit < static_cast<uint32_t>(atMost) && (allowed & bit) != 0u)'),
    ('start_at_32', M, 'for (uint32_t bit = VK_SAMPLE_COUNT_64_BIT;', 'for (uint32_t bit = VK_SAMPLE_COUNT_32_BIT;'),
    ('common_union', M,
     '    VkSampleCountFlags common = ~VkSampleCountFlags{0u};         // every count, until one of them rules some out\n'
     '    for (const VkSampleCountFlags c : counts)\n        common &= c;',
     '    VkSampleCountFlags common = 0u;\n    for (const VkSampleCountFlags c : counts)\n        common |= c;'),
    ('common_or', M, '        common &= c;', '        common |= c;'),
    ('common_last', M, '        common &= c;', '        common = c;'),
    ('stencil_not_excluded', M,
     '    if ((AspectFromFormat(format) & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)) != 0u)\n        return false;\n',
     ''),
    ('pack_not_cut', M, '    if (pack != std::string_view::npos)\n        name = name.substr(0, pack);\n', ''),
    # Step 13
    ('not_told_apart', M, '    if (result == VK_ERROR_FORMAT_NOT_SUPPORTED)\n', '    if (false)\n'),
    ('colour_always', M,
     'const VkImageUsageFlags usage = depthOrStencil ? VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT : VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;',
     'const VkImageUsageFlags usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;'),
    ('depth_only', M,
     'const bool depthOrStencil = (AspectFromFormat(format) & (VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT)) != 0u;',
     'const bool depthOrStencil = (AspectFromFormat(format) & VK_IMAGE_ASPECT_DEPTH_BIT) != 0u;'),
    ('skip_refused', M, '        if (!counts)\n            return counts.GetError();\n', '        if (!counts)\n            continue;\n'),
    ('wanted_ignored', M, 'return HighestSampleCount(CommonSampleCounts(each), wanted);',
     'return HighestSampleCount(CommonSampleCounts(each), VK_SAMPLE_COUNT_64_BIT);'),
    ('empty_not_refused', M,
     '    if (attachments.empty())\n        return Error(ErrorCode::InvalidArgument, "no attachments to choose a sample count for");\n', ''),
    ('logs_counts', M, '        each.push_back(*counts);\n',
     '        LogInfo() << LogCategoryName{"Rasterizer"} << "counts " << *counts << End();\n        each.push_back(*counts);\n'),
    # Step 14
    ('none_not_exempt', M,
     '    if (desc.mode == VK_RESOLVE_MODE_NONE)\n        return problems;                                         // nothing is resolved, so no rule applies\n',
     ''),
    ('integer_average_allowed', M, '            if (desc.mode != VK_RESOLVE_MODE_SAMPLE_ZERO_BIT)\n', '            if (false)\n'),
    ('stencil_against_depth', M, '(limits.stencilResolveModes & desc.mode) == 0u', '(limits.depthResolveModes & desc.mode) == 0u'),
    ('depth_only_format', M, '(aspect & VK_IMAGE_ASPECT_DEPTH_BIT) != 0u && (limits.depthResolveModes',
     'aspect == VK_IMAGE_ASPECT_DEPTH_BIT && (limits.depthResolveModes'),
    ('min_named_max', M, 'case VK_RESOLVE_MODE_MIN_BIT: return "MIN";', 'case VK_RESOLVE_MODE_MIN_BIT: return "MAX";'),
    # Step 15
    ('views_swapped', M,
     '    attachment.imageView = multisampled;                         // drawn into: every sample\n'
     '    attachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;\n'
     '    attachment.resolveMode = mode;\n'
     '    attachment.resolveImageView = resolved;                      // written once, when the rendering ends\n',
     '    attachment.imageView = resolved;\n'
     '    attachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;\n'
     '    attachment.resolveMode = mode;\n'
     '    attachment.resolveImageView = multisampled;\n'),
    ('store_kept', M, '    attachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;       // after the resolve, nothing reads the samples',
     '    attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;'),
    ('mode_ignored', M,
     '    attachment.resolveMode = mode;\n    attachment.resolveImageView = resolved;                      // written once',
     '    attachment.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT;\n    attachment.resolveImageView = resolved;                      // written once'),
]
