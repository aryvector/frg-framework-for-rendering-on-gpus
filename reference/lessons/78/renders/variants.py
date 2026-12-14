# Lesson 78: the page blocks that are not run, and the wrong versions its By-hand answers describe.
# Read by frgtools/traces.py 78. Each wrong version is one change to the answer's Robustness.cpp.
A = 'answer:src/Descriptors/Robustness.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
    '#version 450': 'GLSL: the shader of the program behind make.out (renders/measure78.cpp, kProbe), copied whole; '
                    'make.out is its run',
}

VARIANTS = [
    # Step 7, By hand
    ('query_not_chained', A, 'features.pNext = support.robustness2 ? &features2 : nullptr;', 'features.pNext = nullptr;'),
    ('image_as_buffer', A, '    support.robustImageAccess2 = features2.robustImageAccess2 == VK_TRUE;',
     '    support.robustImageAccess2 = features2.robustBufferAccess2 == VK_TRUE;'),
    ('alignments_swapped', A,
     '    support.storageAlignment = properties2.robustStorageBufferAccessSizeAlignment;\n'
     '    support.uniformAlignment = properties2.robustUniformBufferAccessSizeAlignment;',
     '    support.storageAlignment = properties2.robustUniformBufferAccessSizeAlignment;\n'
     '    support.uniformAlignment = properties2.robustStorageBufferAccessSizeAlignment;'),
    # Step 8, By hand
    ('two_without_one', A, 'plan.robustBufferAccess = request.bufferAccess || request.bufferAccess2;',
     'plan.robustBufferAccess = request.bufferAccess;'),
    ('first_lacking_only', A,
     '        if (wanted && !supported) lacking += (lacking.empty() ? "" : ", ") + std::string(name);',
     '        if (wanted && !supported && lacking.empty()) lacking = name;'),
    ('local_structure', A, '        builder.AddExtensionStruct(&chain.robustness2);',
     '        auto local = chain.robustness2;   // dies at the end of this block\n'
     '        builder.AddExtensionStruct(&local);'),
    ('request_not_plan', A, 'need(plan.robustBufferAccess, support.robustBufferAccess, "robustBufferAccess");',
     'need(request.bufferAccess, support.robustBufferAccess, "robustBufferAccess");'),
    # Step 9, By hand
    ('whole_not_converted', A, '    const VkDeviceSize bytes = range == VK_WHOLE_SIZE ? bufferBytes - offset : range;',
     '    const VkDeviceSize bytes = range;'),
    ('whole_is_buffer', A, '    const VkDeviceSize bytes = range == VK_WHOLE_SIZE ? bufferBytes - offset : range;',
     '    const VkDeviceSize bytes = range == VK_WHOLE_SIZE ? bufferBytes : range;'),
    # Step 10, By hand
    ('only_element_0', A, 'for (uint32_t e = 0; e < write.descriptorCount; ++e)', 'for (uint32_t e = 0; e < 1u; ++e)'),
]

COMPILES = []
