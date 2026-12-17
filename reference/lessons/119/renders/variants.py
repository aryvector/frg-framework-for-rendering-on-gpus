# Lesson 119: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 119. Each wrong version is one text change to the lesson's own answer file.
A = 'answer:src/RayTracing/RtPipelineBuilder.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8, By hand 1: AddStage returns the count after the append
    ('index_off_by_one', A, '    desc_.stages.push_back(std::move(stage));\n    return uint32_t(desc_.stages.size() - 1u);',
     '    desc_.stages.push_back(std::move(stage));\n    return uint32_t(desc_.stages.size());'),
    # Step 8, By hand 2: Callable left out of IsRayTracingStage
    ('no_callable', A, ' ||\n           stage == ShaderStage::AnyHit || stage == ShaderStage::Intersection || stage == ShaderStage::Callable;',
     ' ||\n           stage == ShaderStage::AnyHit || stage == ShaderStage::Intersection;'),
    # Step 9, By hand 1: each group from {} with only its sType, type and used fields set
    ('group_zeroed', A, '    g.generalShader = VK_SHADER_UNUSED_KHR;\n    g.closestHitShader = VK_SHADER_UNUSED_KHR;\n'
     '    g.anyHitShader = VK_SHADER_UNUSED_KHR;\n    g.intersectionShader = VK_SHADER_UNUSED_KHR;\n', ''),
    # Step 11, By hand 2: modules[i] taken whenever there is an entry, null or not
    ('module_null_taken', A, '        s.module = i < modules.size() && modules[i] != VK_NULL_HANDLE ? modules[i] : desc.stages[i].module;',
     '        s.module = i < modules.size() ? modules[i] : desc.stages[i].module;'),
    # Step 12, By hand 1: the walk stops at the first fault
    ('first_only', A, '        const VkRayTracingShaderGroupCreateInfoKHR& g = desc_.groups[n];',
     '        if (!problems.empty()) break;\n        const VkRayTracingShaderGroupCreateInfoKHR& g = desc_.groups[n];'),
    # Step 12, By hand 2: "a " before every kind
    ('one_article', A, '    return (vowel ? "an " : "a ") + name + " stage";', '    (void)vowel;\n    return "a " + name + " stage";'),
    # Step 13, By hand 1: Build lets the driver decide
    ('no_validate', A, 'Validate(rt.maxRayRecursionDepth); !problems.empty())', 'Validate(rt.maxRayRecursionDepth); problems.empty() && false)'),
]

COMPILES = []
