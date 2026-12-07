# Lesson 48: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 48. Each wrong version is one change to the lesson's answer (C8).
A = 'answer:src/Resources/ImageView.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
    "the image view 'faces' breaks 2 rules:": "text, not code: the error detail of Step 12's `broken`, checked whole by "
                                              "the step12 trace's second CHECK",
}

VARIANTS = [
    # Step 9
    ('mip_no_floor', A,
     'level >= 32u ? 1u : std::max(1u, v >> level)',
     'level >= 32u ? 1u : (v >> level)'),
    ('mip_low_bits', A,
     'level >= 32u ? 1u : std::max(1u, v >> level)',
     'std::max(1u, v >> (level & 31u))'),
    ('extent_depth_1', A,
     'return VkExtent3D{image.extent.width, image.extent.height, image.depth};',
     'return VkExtent3D{image.extent.width, image.extent.height, 1u};'),
    # Step 10
    ('feature_else_if', A,
     '    if (view.type == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && !enabled.imageCubeArray)',
     '    else if (view.type == VK_IMAGE_VIEW_TYPE_CUBE_ARRAY && !enabled.imageCubeArray)'),
    ('levels_rest_worked_out', A,
     'if (ofSlices && r.levelCount != 1u)',
     'if (ofSlices && (r.levelCount == VK_REMAINING_MIP_LEVELS ? image.mipLevels - r.baseMipLevel : r.levelCount) != 1u)'),
    ('levels_rest_as_count', A,
     'if (r.levelCount != VK_REMAINING_MIP_LEVELS && r.levelCount != 0u && ',
     'if (r.levelCount != 0u && '),
    ('slices_at_level0', A,
     'MipExtent(ExtentOf(image), r.baseMipLevel).depth : image.arrayLayers',
     'image.depth : image.arrayLayers'),
    ('rest_as_one', A,
     'const uint32_t layers = !remaining ? r.layerCount : r.baseArrayLayer < have ? have - r.baseArrayLayer : 0u;',
     'const uint32_t layers = !remaining ? r.layerCount : 1u;'),
    ('range_last_plus_one', A,
     'std::to_string(first + count - 1u)',
     'std::to_string(first + count)'),
    # Step 11
    ('format_from_view', A,
     'info.format = view.format == VK_FORMAT_UNDEFINED ? imageDesc.format : view.format;',
     'info.format = view.format;'),
    ('extent_level0', A,
     'copy.imageExtent = MipExtent(ExtentOf(image), mipLevel);',
     'copy.imageExtent = ExtentOf(image);'),
    ('extent_flat', A,
     'copy.imageExtent = MipExtent(ExtentOf(image), mipLevel);',
     'copy.imageExtent = MipExtent({image.extent.width, image.extent.height, 1u}, mipLevel);'),
    # Step 12
    ('rules_not_asked', A,
     'const std::vector<std::string> problems = ImageViewProblems(imageDesc, view, device.EnabledFeatures());',
     'const std::vector<std::string> problems;'),
    ('features_off', A,
     'ImageViewProblems(imageDesc, view, device.EnabledFeatures())',
     'ImageViewProblems(imageDesc, view, DeviceFeatures{})'),
    ('deleter_noop', A,
     'vkDestroyImageView(owner, handle, nullptr);',
     '(void)handle;'),
    # Step 13
    ('one_layer', A,
     'MakeBufferImageCopy(desc, 0u, 0u, desc.arrayLayers);',
     'MakeBufferImageCopy(desc, 0u, 0u, 1u);'),
    # Step 14
    ('blit_nearest', A,
     '1u, &blit, VK_FILTER_LINEAR);',
     '1u, &blit, VK_FILTER_NEAREST);'),
    ('whole_image_barrier', A,
     '        TransitionImage(commandBuffer, image, level(i - 1u), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,\n'
     '                        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);',
     '        TransitionImage(commandBuffer, image, desc.aspect, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,\n'
     '                        VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);'),
    ('no_last_move', A,
     '    if (finalLayout != VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL)\n'
     '        TransitionImage(commandBuffer, image, level(desc.mipLevels - 1u), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,\n'
     '                        finalLayout);\n',
     ''),
]
