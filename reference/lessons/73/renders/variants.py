# Lesson 73: the page blocks that are not run, and the wrong versions its By-hand answers and further notes describe.
# Read by frgtools/traces.py 73. Each wrong version is one change to the lesson's answer file (answer/src), which is
# linked before the reference engine, so the answer's definitions are the ones that run.
A = 'answer:src/GpuMemory/Sparse.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 9
    ('rounded_down', A, '    return {(texels.width + layout.tile.width - 1u) / layout.tile.width,                         // a part tile is a tile\n'
     '            (texels.height + layout.tile.height - 1u) / layout.tile.height};',
     '    return {texels.width / layout.tile.width, texels.height / layout.tile.height};'),
    ('tail_first_level_not_counted', A, '    return level >= layout.mipTailFirstLevel && level < layout.mipLevels;',
     '    return level > layout.mipTailFirstLevel && level < layout.mipLevels;'),
    ('tail_past_last_counted', A, '    return level >= layout.mipTailFirstLevel && level < layout.mipLevels;',
     '    return level >= layout.mipTailFirstLevel;'),
    ('tail_levels_counted', A, '    if (level >= layout.mipLevels || IsInMipTail(layout, level) || layout.tile.width == 0u',
     '    if (level >= layout.mipLevels || layout.tile.width == 0u'),
    ('no_floor', A,
     '    const VkExtent3D texels = MipExtent({layout.extent.width, layout.extent.height, 1u}, level);   // halved, never below 1',
     '    const VkExtent3D texels{layout.extent.width >> level, layout.extent.height >> level, 1u};'),
    # Step 10
    ('offset_in_tiles', A, '    const uint32_t x = tile.x * layout.tile.width;\n    const uint32_t y = tile.y * layout.tile.height;',
     '    const uint32_t x = tile.x;\n    const uint32_t y = tile.y;'),
    ('edge_not_cut', A,
     '    bind.extent = {x < level.width ? std::min(layout.tile.width, level.width - x) : layout.tile.width,\n'
     '                   y < level.height ? std::min(layout.tile.height, level.height - y) : layout.tile.height, 1u};',
     '    bind.extent = {layout.tile.width, layout.tile.height, 1u};'),
    ('offset_kept_when_unbinding', A, '    bind.memoryOffset = memory == VK_NULL_HANDLE ? 0u : memoryOffset;',
     '    bind.memoryOffset = memoryOffset;'),
    ('y_from_width', A, '    const uint32_t y = tile.y * layout.tile.height;', '    const uint32_t y = tile.y * layout.tile.width;'),
    ('edge_cut_by_level0', A,
     '    const VkExtent3D level = MipExtent({layout.extent.width, layout.extent.height, 1u}, tile.level);',
     '    const VkExtent3D level = MipExtent({layout.extent.width, layout.extent.height, 1u}, 0u);'),
    ('past_edge_no_extent', A,
     '    bind.extent = {x < level.width ? std::min(layout.tile.width, level.width - x) : layout.tile.width,\n'
     '                   y < level.height ? std::min(layout.tile.height, level.height - y) : layout.tile.height, 1u};',
     '    bind.extent = {x < level.width ? std::min(layout.tile.width, level.width - x) : 0u,\n'
     '                   y < level.height ? std::min(layout.tile.height, level.height - y) : 0u, 1u};'),
    ('tail_offset_0', A, '    bind.resourceOffset = layout.mipTailOffset;', '    bind.resourceOffset = 0u;'),
    # Step 11
    ('unbinding_as_page0', A, '        if (!b.memoryOffset) continue;   // an unbinding takes no memory\n'
     '        const VkDeviceSize at = *b.memoryOffset;', '        const VkDeviceSize at = b.memoryOffset.value_or(0u);'),
    ('aliasing_later_too', A, '        for (size_t j = 0; j < i; ++j)\n        {\n            const TileBinding& earlier = bindings[j];',
     '        for (size_t j = 0; j < bindings.size(); ++j)\n        {\n            if (j == i) continue;\n'
     '            const TileBinding& earlier = bindings[j];'),
    ('sum_wraps', A, '        if (at > memoryBytes || memoryBytes - at < layout.pageBytes)',
     '        if (at + layout.pageBytes > memoryBytes)'),
    ('tile_twice_as_aliasing', A, '            if (SameTile(earlier.tile, b.tile) || !earlier.memoryOffset',
     '            if (!earlier.memoryOffset'),
    # Step 12
    ('any_aspect', A, '        if (!(r.formatProperties.aspectMask & VK_IMAGE_ASPECT_COLOR_BIT)) continue;\n', ''),
    ('no_colour_other_code', A,
     '    return Error(ErrorCode::FeatureUnsupported, "the device reports no sparse memory requirements for the image\'s colour aspect");',
     '    return Error(ErrorCode::InvalidArgument, "the device reports no sparse memory requirements for the image\'s colour aspect");'),
    # Step 13
    ('family_not_asked', A, '    if (family >= count || !(families[family].queueFlags & VK_QUEUE_SPARSE_BINDING_BIT))',
     '    if (false)'),
    ('nothing_still_binds', A, '    if (tiles.empty() && mipTail.empty()) return {};\n', ''),
]

COMPILES = [
    # Step 9: a definition without the noexcept its declaration has
    ('noexcept_dropped', 'int f() noexcept;\nint f() { return 0; }\n', 'error',
     "error C2382: 'f': redefinition; different exception specifications"),
]
