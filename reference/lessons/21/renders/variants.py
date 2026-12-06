# Lesson 21: the page blocks that are not run, and the wrong versions its By-hand answers describe. Read by
# frgtools/traces.py 21. Each wrong version is one text change to a file of the lesson's own answer (C8).
S = 'answer:src/Shaders/ShaderModule.cpp'
V = 'answer:src/Shaders/PipelineVariants.cpp'
G = 'answer:src/Pipelines/GraphicsPipelineBuilder.cpp'
B = 'answer:src/Resources/Buffer.cpp'

NOT_CODE = {
    'cd frg': 'commands for the terminal',
}

VARIANTS = [
    # Step 8, By hand 2: only the last extension read
    ('no_spv_lookpast', S, 'path.extension() == ".spv" ? path.stem() : path;', 'path;'),
    # Step 9, By hand 2 and 3
    ('defines_ignored', S, '        options.AddMacroDefinition(define.name, define.value);', '        (void)define;'),
    ('include_from_cwd', S, '? std::filesystem::path(requesting).parent_path() / requested', '? std::filesystem::path(requested)'),
    # Step 10, By hand 4: a compile failure logged a second time
    ('glsl_logged_twice', S, '        return CompileGlsl(bytes, stage, full, defines);',
     '    {\n        Result<ShaderCode> r = CompileGlsl(bytes, stage, full, defines);\n'
     '        if (!r) LogError() << LogCategory() << r.GetError() << End();\n        return r;\n    }'),
    # Step 12, By hand 1 and 2
    ('datasize_values', V, 'info.dataSize = data.size() * sizeof(VkBool32);', 'info.dataSize = data.size();'),
    ('reset_by_hand', G, '    desc_ = GraphicsPipelineDesc{};                             // a fresh description: every container and every field',
     '    desc_.stages.clear(); desc_.vertexBindings.clear(); desc_.vertexAttributes.clear();\n'
     '    desc_.colorAttachments.clear(); desc_.pushConstants.clear();'),
    # Step 13, By hand 1 and 2
    ('tess_always', G, 'out.info.pTessellationState = desc.patchControlPoints != 0u ? &out.tessellation : nullptr;',
     'out.info.pTessellationState = &out.tessellation;'),
    ('spec_pushed_back', G, '    out.specializations.assign(desc.stages.size(), VkSpecializationInfo{});\n    for (size_t i = 0; i < desc.stages.size(); ++i)\n    {\n        const ShaderStageDesc& from = desc.stages[i];\n        VkPipelineShaderStageCreateInfo stage{};\n        stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;\n        stage.flags = from.flags;\n        stage.stage = ToVulkan(from.stage);\n        stage.module = i < modules.size() ? modules[i] : VK_NULL_HANDLE;\n        stage.pName = from.entryPoint.c_str();                  // points into desc\n        if (from.specialization != nullptr)\n        {\n            out.specializations[i] = from.specialization->Info();\n            stage.pSpecializationInfo = &out.specializations[i];',
     '    out.specializations.clear(); out.specializations.shrink_to_fit();\n    for (size_t i = 0; i < desc.stages.size(); ++i)\n    {\n        const ShaderStageDesc& from = desc.stages[i];\n        VkPipelineShaderStageCreateInfo stage{};\n        stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;\n        stage.flags = from.flags;\n        stage.stage = ToVulkan(from.stage);\n        stage.module = i < modules.size() ? modules[i] : VK_NULL_HANDLE;\n        stage.pName = from.entryPoint.c_str();                  // points into desc\n        if (from.specialization != nullptr)\n        {\n            out.specializations.push_back(from.specialization->Info());\n            stage.pSpecializationInfo = &out.specializations.back();'),
    # Step 14, By hand 2: AddStage asserts and carries on
    ('addstage_carries_on', G, '                       "a " + std::string(NameOf(stage.stage)) + " shader was added twice");\n            return *this;',
     '                       "a " + std::string(NameOf(stage.stage)) + " shader was added twice");'),
    # Step 14: SetEntryPoint names the first stage
    ('entry_first_stage', G, '        last->entryPoint = std::move(name);', '        desc_.stages.front().entryPoint = std::move(name);'),
    # Step 15, By hand 1 and 2
    ('colorformat_adds', G, 'desc_.colorAttachments.assign(1u, ColorAttachmentDesc{format, BlendStateFor(BlendMode::Opaque)});',
     'desc_.colorAttachments.push_back(ColorAttachmentDesc{format, BlendStateFor(BlendMode::Opaque)});'),
    ('equation_leaves_blending', G, '    blend.blendEnable = VK_TRUE;                                // an equation is only used with blending on\n', ''),
    # Step 16, By hand 2
    ('offset_components', G, '        offset += 4u * components;', '        offset += components;'),
    # Step 19, By hand 1 and 2
    ('stencilops_whole', G, '        ops.compareMask = was.compareMask;\n        ops.writeMask = was.writeMask;\n        ops.reference = was.reference;\n',
     '        (void)was;\n'),
    ('masks_front_only', G, '    for (VkStencilOpState* face : {&desc_.depthStencil.front, &desc_.depthStencil.back})\n    {\n        face->compareMask = compareMask;',
     '    for (VkStencilOpState* face : {&desc_.depthStencil.front})\n    {\n        face->compareMask = compareMask;'),
    # Step 20, By hand 1
    ('push_never_merged', G, '        if (range.offset == 0u && range.size == reflection.pushConstantSize)',
     '        if (false && range.offset == 0u && range.size == reflection.pushConstantSize)'),
    # Step 21, By hand 1 and 3
    ('push_sum_32', G, '        if (uint64_t(range.offset) + range.size > 128u)', '        if (uint32_t(range.offset + range.size) > 128u)'),
    ('sources_words_only', G, 'const int sources = int(!s.file.empty()) + int(!s.spirv.empty()) + int(s.module != VK_NULL_HANDLE);',
     'const int sources = int(!s.spirv.empty());'),
    # Step 22: the three states' flags left out of the hash (the answer before 29 November)
    ('flags_not_mixed', G, '                       uint64_t(z.stencilTestEnable), uint64_t(z.flags)})',
     '                       uint64_t(z.stencilTestEnable)})'),
    # Step 22, By hand 1
    ('floats_truncated', G, '    return std::bit_cast<uint32_t>(value);', '    return static_cast<uint64_t>(value);'),
    # Step 24, By hand 1 and 3
    ('modules_kept', G, '        made.push_back(std::move(*module));', '        (void)new ShaderModule(std::move(*module));'),
    ('stage_error_logged_again', G, '            e.Context("Could not build the pipeline");\n            return e;',
     '            e.Context("Could not build the pipeline");\n            LogError() << LogCategory() << e << End();\n            return e;'),
    # Step 26, By hand 2
    ('recorded_after_assert', B,
     '        return;                                           // nothing recorded: Vulkan would refuse it\n', ''),
]

COMPILES = [
    # Step 8, By hand 3: a switch with a stage left out. At TestEngine.bat's /W3 cl says nothing (C4062 is off unless
    # turned on); renders/switch.py shows cl's C4062 words with /w34062, and nothing once a default is added.
    ('switch_missing_case',
     '#include <Shaders/ShaderModule.hpp>\nusing namespace FRG::Shaders;\n'
     'int f(ShaderStage s) {\n    switch (s) {\n    case ShaderStage::Vertex: return 0;\n    case ShaderStage::Fragment: return 1;\n'
     '    case ShaderStage::Geometry: return 3;\n    case ShaderStage::TessControl: return 4;\n    case ShaderStage::TessEval: return 5;\n'
     '    case ShaderStage::Task: return 6;\n    case ShaderStage::Mesh: return 7;\n    case ShaderStage::RayGeneration: return 8;\n'
     '    case ShaderStage::AnyHit: return 9;\n    case ShaderStage::ClosestHit: return 10;\n    case ShaderStage::Miss: return 11;\n'
     '    case ShaderStage::Intersection: return 12;\n    case ShaderStage::Callable: return 13;\n    }\n    return -1;\n}\n',
     'ok', ''),
]
