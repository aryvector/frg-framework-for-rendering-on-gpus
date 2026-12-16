# Lesson 101: the page blocks that are not run, the wrong versions its By-hand answers describe, and what cl says.
# Read by frgtools/traces.py 101. Each wrong version is one change to the answer's ShaderObjects.cpp.
A = 'answer:src/Shaders/ShaderObjects.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 7
    ('objects_never_found', A,
     '        if (std::strcmp(e.extensionName, VK_EXT_SHADER_OBJECT_EXTENSION_NAME) == 0) support.shaderObjectExtension = true;',
     ''),
    ('library_never_read', A, '    support.graphicsPipelineLibrary = library.graphicsPipelineLibrary == VK_TRUE;',
     '    support.graphicsPipelineLibrary = false;'),
    ('always_chained', A, '    if (support.shaderObjectExtension) { *next = &objects; next = &objects.pNext; }',
     '    { *next = &objects; next = &objects.pNext; }'),
    ('fast_from_feature', A, '        support.fastLinking = linking.graphicsPipelineLibraryFastLinking == VK_TRUE;',
     '        support.fastLinking = support.graphicsPipelineLibrary;'),
    # Step 8
    ('input_per_vertex', A,
     '    plan.parts = 1u + vertexShaders + fragmentShaders + outputs;   // one vertex input serves them all',
     '    plan.parts = 2u * vertexShaders + fragmentShaders + outputs;'),
    ('links_summed', A, '    plan.links = vertexShaders * fragmentShaders * outputs;',
     '    plan.links = vertexShaders + fragmentShaders + outputs;'),
    ('zero_not_checked', A, '    if (vertexShaders == 0u || fragmentShaders == 0u || outputs == 0u) return plan;', ''),
    ('missing_not_reported', A, '        if (holders == 0u) problems.push_back', '        if (false) problems.push_back'),
    ('twice_not_reported', A, '        if (holders > 1u)\n', '        if (false)\n'),
    ('one_library_a_part', A,
     '            if ((flags & p.bit) != 0u) ++holders;            // a library may hold more than one part',
     '            if (flags == VkGraphicsPipelineLibraryFlagsEXT(p.bit)) ++holders;'),
    ('lto_not_checked', A, '    if (linkTimeOptimization && !partsRetainLinkInfo)', '    if (false)'),
    ('lto_first', A, '    std::vector<std::string> problems;\n    for (const Part& p : four)',
     '    std::vector<std::string> problems;\n'
     '    if (linkTimeOptimization && !partsRetainLinkInfo) problems.push_back("06609 first");\n'
     '    for (const Part& p : four)'),
    # Step 9
    ('load_no_check', A,
     '    if (!out.create_ || !out.destroy_ || !out.bind_ || !out.polygonMode_ || !out.samples_ || !out.sampleMask_ ||\n'
     '        !out.alphaToCoverage_ || !out.blendEnable_ || !out.blendEquation_ || !out.writeMask_ || !out.vertexInput_ ||\n'
     '        !out.depthClamp_ || !out.alphaToOne_)',
     '    if (false)'),
    ('no_next_stage', A,
     '        info[k].nextStage = k == 0 ? VkShaderStageFlags{VK_SHADER_STAGE_FRAGMENT_BIT} : 0u;   // what may follow it',
     '        info[k].nextStage = 0u;'),
    ('no_push_constants', A, '        info[k].pushConstantRangeCount = uint32_t(pushConstants.size());',
     '        info[k].pushConstantRangeCount = 0u;'),
    # Step 10
    ('swapped', A,
     '    const VkViewport viewport{0.0f, 0.0f, float(extent.width), float(extent.height), 0.0f, 1.0f};\n'
     '    const VkRect2D scissor{{0, 0}, extent};',
     '    const VkViewport viewport{0.0f, 0.0f, float(extent.height), float(extent.width), 0.0f, 1.0f};\n'
     '    const VkRect2D scissor{{0, 0}, {extent.height, extent.width}};'),
    ('nothing_written', A, '    writeMask_(cmd, 0u, 1u, &rgba);',
     '    const VkColorComponentFlags none = 0u;\n    writeMask_(cmd, 0u, 1u, &none);'),
    ('no_vertex_input', A, '    vertexInput_(cmd, 0u, nullptr, 0u, nullptr);', ''),
    ('six_left_out', A, "    RecordDrawState(cmd, draw);                                   // Lesson 100's six", ''),
    ('no_blend_equation', A, '    blendEquation_(cmd, 0u, 1u, &replace);', ''),
    ('no_stencil_op', A,
     '    vkCmdSetStencilOp(cmd, VK_STENCIL_FACE_FRONT_AND_BACK, VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP,\n'
     '                      VK_COMPARE_OP_ALWAYS);', ''),
    ('no_primitive_restart', A, '    vkCmdSetPrimitiveRestartEnable(cmd, VK_FALSE);', ''),
]

COMPILES = [
    # Step 9, Need a reminder: static_cast does not turn one function pointer type into another
    ('static_cast_refused',
     '#include <vulkan/vulkan.h>\n'
     'PFN_vkCreateShadersEXT Find(VkDevice d)\n'
     '{\n    return static_cast<PFN_vkCreateShadersEXT>(vkGetDeviceProcAddr(d, "vkCreateShadersEXT"));\n}\n',
     'error', "error C2440: 'static_cast': cannot convert from 'PFN_vkVoidFunction' to 'PFN_vkCreateShadersEXT'"),
    # Step 8, Also required: PlanLibraries defined without the header's noexcept
    ('noexcept_dropped',
     '#include <Shaders/ShaderObjects.hpp>\nnamespace FRG::Shaders\n{\n'
     'LibraryPlan PlanLibraries(uint32_t vertexShaders, uint32_t fragmentShaders, uint32_t outputs)\n{\n    return {};\n}\n}\n',
     'error', "error C2382: 'FRG::Shaders::PlanLibraries': redefinition; different exception specifications"),
]
