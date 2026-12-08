# Lesson 51: the page blocks that are not run, and the wrong versions its By-hand answers describe.
# Read by frgtools/traces.py 51. Each wrong version is one change to the lesson's answer,
# answer/src/Formats/Compressed.cpp, which traces.py links before the reference engine.
F = 'answer:src/Formats/Compressed.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8
    ('round_down', F,
     'return (texels + block - 1u) / block; };',
     'return texels / block; };'),
    ('product_32', F,
     'return VkDeviceSize{b.width} * b.height * b.depth * format.blockBytes;',
     'return VkDeviceSize(b.width * b.height * b.depth * format.blockBytes);'),
    ('level0_only', F,
     'total += LevelBytes(*f, MipExtent(ExtentOf(desc), level)) * desc.arrayLayers;',
     'total += LevelBytes(*f, ExtentOf(desc)) * desc.arrayLayers;'),
    ('depth_or_stencil', F,
     'if (depth && stencil)',
     'if (depth || stencil)'),
    # Step 9
    ('return_early', F,
     '    extent("width", region.imageOffset.x,',
     '    if (!problems.empty()) return problems;\n    extent("width", region.imageOffset.x,'),
    ('edge_from_0', F,
     'if (static_cast<uint32_t>(start) + value != edge && value % size != 0u)',
     'if (value != edge && value % size != 0u)'),
    ('level0_edge', F,
     'const VkExtent3D level = MipExtent(ExtentOf(image), region.imageSubresource.mipLevel);',
     'const VkExtent3D level = ExtentOf(image);'),
    ('y_by_width', F,
     'offset("y", region.imageOffset.y, block.height, "07275");',
     'offset("y", region.imageOffset.y, block.width, "07275");'),
    ('no_depth_exception', F,
     'if (!depthOrStencil && region.bufferOffset % f->blockBytes != 0u)',
     'if (region.bufferOffset % f->blockBytes != 0u)'),
    # Step 10
    ('astc_all', F,
     'return name.starts_with("VK_FORMAT_ASTC_") && (name.ends_with("_UNORM_BLOCK") || name.ends_with("_SRGB_BLOCK"));',
     'return name.starts_with("VK_FORMAT_ASTC_");'),
    ('any_format', F,
     '        if ((QueryFormatFeatures(physical, format).optimal & need) != need)\n'
     '            return false;                        // the rule is all of the family, or the family is not there\n'
     '    return true;',
     '        if ((QueryFormatFeatures(physical, format).optimal & need) == need)\n'
     '            return true;\n'
     '    return false;'),
    ('any_feature', F,
     '(QueryFormatFeatures(physical, format).optimal & need) != need',
     '(QueryFormatFeatures(physical, format).optimal & need) == 0u'),
    ('linear', F,
     '(QueryFormatFeatures(physical, format).optimal & need) != need',
     '(QueryFormatFeatures(physical, format).linear & need) != need'),
    # Step 11
    ('unmasked', F,
     'bits |= static_cast<uint32_t>(codes[i] & 3u) << (2u * i);',
     'bits |= static_cast<uint32_t>(codes[i]) << (2u * i);'),
    ('mode_ge', F,
     ': c0 > c1   ? (code == 2u',
     ': c0 >= c1  ? (code == 2u'),
    ('alpha_always', F,
     't.rgba[3] = (alpha && c0 <= c1 && code == 3u) ? 0.0 : 1.0;',
     't.rgba[3] = (c0 <= c1 && code == 3u) ? 0.0 : 1.0;'),
    ('rounded', F,
     ': (code == 2u ? (a + b) / 2.0 : 0.0);   // 3 with color0 <= color1: black',
     ': (code == 2u ? (a + b) / 2.0 : 0.0);   // 3 with color0 <= color1: black\n'
     '            t.rgba[k] = std::round(t.rgba[k] * 255.0) / 255.0;'),
]
