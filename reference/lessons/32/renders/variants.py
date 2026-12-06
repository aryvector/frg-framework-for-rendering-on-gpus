# Lesson 32: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 32. Each wrong version is one change to the lesson's answer (C8); most are mutations.py's mistakes,
# made in the answer.
A = 'answer:src/Descriptors/DescriptorCommands.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 10
    ('only_uniform', A,
     'return type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC || type == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC;',
     'return type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;'),
    ('count_per_binding', A, 'count += b.count;', 'count += 1u;'),
    ('stride_down', A,
     'return (size + alignment - 1u) & ~(alignment - 1u);',
     'return size & ~(alignment - 1u);'),
    ('stride_zero_masked', A,
     '    if (alignment <= 1u)\n        return size;',
     '    if (alignment == 1u)\n        return size;'),
    # Step 11
    ('not_sorted', A,
     '    std::sort(dynamic.begin(), dynamic.end(),\n'
     '              [](const DescriptorBinding* a, const DescriptorBinding* b) { return a->binding < b->binding; });\n',
     ''),
    ('storage_for_both', A,
     'const VkDeviceSize alignment = uniform ? limits.minUniformBufferOffsetAlignment : limits.minStorageBufferOffsetAlignment;',
     'const VkDeviceSize alignment = limits.minStorageBufferOffsetAlignment;'),
    ('index_per_binding', A,
     '++element, ++next)',
     '++element, next += (element == b->count ? 1u : 0u))'),
    # Step 12
    ('bind_index0', A,
     'vkCmdBindDescriptorSets(commandBuffer, bindPoint, layout, setIndex, 1u, &set,',
     'vkCmdBindDescriptorSets(commandBuffer, bindPoint, layout, 0u, 1u, &set,'),
    # Step 13
    ('not_chained', A, '    properties.pNext = &push;\n', ''),
    ('dynamic_accepted', A, 'const char* what = IsDynamicBuffer(b.type)', 'const char* what = false'),
    ('partially_bound_refused', A,
     'VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT;',
     'VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT | VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;'),
    # Step 14
    ('refused_as_feature', A,
     'Error error(ErrorCode::InvalidArgument, "the writer holds',
     'Error error(ErrorCode::FeatureUnsupported, "the writer holds'),
    ('writes_first', A,
     '    if (push == nullptr)\n',
     '    if (push == nullptr && !writer.MakeWrites(VK_NULL_HANDLE).empty())\n'),
    # Step 15
    ('types_not_compared', A, '    if (from->type != to->type)\n', '    if (false)\n'),
    ('stop_at_source', A,
     '    if (to == nullptr)\n        problems.push_back("the destination set layout',
     '    else if (to == nullptr)\n        problems.push_back("the destination set layout'),
    ('immutable_any_type', A,
     'if (to->type == VK_DESCRIPTOR_TYPE_SAMPLER && !to->immutableSamplers.empty())',
     'if (!to->immutableSamplers.empty())'),
    ('overlap_two_sets', A,
     'if (sameSet && copy.srcBinding == copy.dstBinding && copy.srcElement',
     'if (copy.srcBinding == copy.dstBinding && copy.srcElement'),
    ('overlap_any_binding', A,
     'if (sameSet && copy.srcBinding == copy.dstBinding && copy.srcElement',
     'if (sameSet && copy.srcElement'),
    # Step 16
    ('elements_swapped', A,
     '    c.srcArrayElement = copy.srcElement;\n    c.dstSet = dst;\n    c.dstBinding = copy.dstBinding;\n'
     '    c.dstArrayElement = copy.dstElement;\n',
     '    c.srcArrayElement = copy.dstElement;\n    c.dstSet = dst;\n    c.dstBinding = copy.dstBinding;\n'
     '    c.dstArrayElement = copy.srcElement;\n'),
    ('dst_binding_from_src', A, '    c.dstBinding = copy.dstBinding;', '    c.dstBinding = copy.srcBinding;'),
]
