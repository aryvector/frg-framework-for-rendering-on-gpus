# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 21's mutations: each one change to the reference engine's Lesson 21 code; Test21Pipeline.cpp must catch every one
not marked "(passes)". Under a mutation's line, indented, any crash lines it printed.
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy).
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its shaderc linked) and
Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 21 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). TestEngine.bat
builds every file again on each run. A run still going after LIMIT seconds is ended with taskkill /T /F, and what it
printed up to then is reported. ONLY='name|name' runs only those (a name that matches none runs only "unchanged").
PART=k/n runs every n-th mutation from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string
and stops before any compile. Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
The mutations are grouped by the build step whose rules they break (FRG edition, 13 November 2026), each name starting
with the step's number; the first eighteen are the earlier edition's (7 November: thirteen that REVIEW1 found missed,
then the gaps found while fixing them). Moved to Windows on 4 December, on the pattern of Lessons 15 and 16.
A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading it", and
the run shows that the tests pass."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
SRC = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
CRASH = r'(?i)crash|exception|violation|divide|0xc0'   # lines shown under a crash


def pad(a, b):
    """b, with blank lines added so it has as many lines as a: the lines after it keep their numbers."""
    return b + '\n' * max(0, a.count('\n') - b.count('\n'))


M = [
    # ---- the earlier edition's eighteen
    ('13 assembly: specializations pushed back', [
        ('    o.specializations.assign(d.stages.size(), VkSpecializationInfo{});          // sized first: the stages point into it',
         '    o.specializations.clear(); o.specializations.shrink_to_fit();'),
        ('o.specializations[i] = d.stages[i].specialization->Info(); s.pSpecializationInfo = &o.specializations[i]; }',
         'o.specializations.push_back(d.stages[i].specialization->Info()); s.pSpecializationInfo = &o.specializations.back(); }')]),
    ('21 validate: no source-count rule', [
        ('        if (sources != 1) p.push_back(std::string("the ") + std::string(NameOf(s.stage)) + " shader has "',
         '        if (false) p.push_back(std::string("the ") + std::string(NameOf(s.stage)) + " shader has "')]),
    ('20 reflection: push ranges never merged', [
        ('    for (VkPushConstantRange& x : ranges) if (x.offset == 0u && x.size == r.pushConstantSize) { x.stageFlags |= stage; return; }\n', '')]),
    ('24 build: your layout destroyed too', [
        ('Pipeline::LayoutDeleter{VK_NULL_HANDLE});   // yours: never destroyed here', 'Pipeline::LayoutDeleter{device.Handle()});')]),
    ('22 hash: topology not mixed', [
        ('    for (uint64_t x : {uint64_t(d.topology), uint64_t(d.primitiveRestart),', '    for (uint64_t x : {uint64_t(d.primitiveRestart),')]),
    ('22 hash: bindings not sorted', [
        ('    std::sort(bs.begin(), bs.end()); for (const auto& [x, y, z] : bs)', '    for (const auto& [x, y, z] : bs)')]),
    ('22 hash: dynamic states not sorted', [
        ('std::sort(v.begin(), v.end()); for (uint64_t x : v) MixHash(h, x);', 'for (uint64_t x : v) MixHash(h, x);')]),
    ('22 hash: depth test not mixed', [
        ('    for (uint64_t x : {uint64_t(z.depthTestEnable), uint64_t(z.depthWriteEnable),', '    for (uint64_t x : {uint64_t(z.depthWriteEnable),')]),
    ('11 module: no 5-word header check', [
        ('    if (spirv.size() < 5u || spirv[0] != 0x07230203u) {', '    if (spirv.empty() || spirv[0] != 0x07230203u) {')]),
    ('21 validate: push sum in 32 bits', [
        ('        if (uint64_t(r.offset) + r.size > 128u) p.push_back("a push-constant range ends at byte "',
         '        if (uint32_t(r.offset + r.size) > 128u) p.push_back("a push-constant range ends at byte "')]),
    ('24 build: defines dropped for files', [
        ('auto code = LoadShaderCode(s.file, s.stage, s.defines); if (!code) return code.GetError(); return ShaderModule::Create(device, *code); }();',
         'auto code = LoadShaderCode(s.file, s.stage); if (!code) return code.GetError(); return ShaderModule::Create(device, *code); }();')]),
    ('14 specialization: no assert for an absent stage', [
        ('    AssertionFailed("a stage of this kind was added", "SetSpecialization for a stage the pipeline does not have");\n', '')]),
    ('14 last stage: no assert before any shader', [
        ('    if (desc_.stages.empty()) { AssertionFailed("!stages.empty()", std::string(what) + " called before any shader was added"); return nullptr; }',
         '    if (desc_.stages.empty()) { return nullptr; }')]),
    ('15 colour: write mask out of range not asserted', [
        ('    if (a >= desc_.colorAttachments.size()) { AssertionFailed("attachment < count", "SetColorWriteMask for attachment " + std::to_string(a) + ", which was not added"); return *this; }',
         '    if (a >= desc_.colorAttachments.size()) { return *this; }')]),
    ('15 colour: blend equation out of range not asserted', [
        ('    if (a >= desc_.colorAttachments.size()) { AssertionFailed("attachment < count", "SetBlendEquation for attachment " + std::to_string(a) + ", which was not added"); return *this; }',
         '    if (a >= desc_.colorAttachments.size()) { return *this; }')]),
    ("13 multisample: your state's mask kept", [
        ('o.multisample = d.multisample; o.multisample.pSampleMask = &d.sampleMask;',
         'o.multisample = d.multisample; if (!o.multisample.pSampleMask) o.multisample.pSampleMask = &d.sampleMask;')]),
    ('21 validate: no absent-binding rule', [
        ('            p.push_back("vertex attribute at location " + std::to_string(a.location)', '            if (false) p.push_back("vertex attribute at location " + std::to_string(a.location)')]),
    ('21 validate: no shared-location rule', [
        ('                p.push_back("two vertex attributes share location "', '                if (false) p.push_back("two vertex attributes share location "')]),

    # ---- Step 8: stages and their names
    ('8 stages: the log category is not Shader', [
        ('const LogCategoryName kShaderCategory{"Shader"};', 'const LogCategoryName kShaderCategory{"Shaders"};')]),
    ('8 stages: closest-hit given the any-hit bit', [
        ('case ShaderStage::ClosestHit: return VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR;', 'case ShaderStage::ClosestHit: return VK_SHADER_STAGE_ANY_HIT_BIT_KHR;')]),
    ('8 stages: a name in other words', [
        ('case ShaderStage::TessControl: return "Tessellation control";', 'case ShaderStage::TessControl: return "Tessellation Control";')]),
    ('8 extensions: .miss for a miss shader', [
        ('{".rmiss", ShaderStage::Miss}', '{".miss", ShaderStage::Miss}')]),
    ('8 extensions: a final .spv not looked past', [
        ('    if (p.extension() == ".spv") p = p.stem();\n', '')]),
    ('8 extensions: an unknown name taken as a vertex shader', [
        ('    for (const auto& [e, s] : table) if (ext == e) return s;\n    return std::nullopt;\n}\nbool ShaderCompilerAvailable',
         '    for (const auto& [e, s] : table) if (ext == e) return s;\n    return ShaderStage::Vertex;\n}\nbool ShaderCompilerAvailable')]),

    # ---- Step 9: compiling GLSL
    ('9 compile: a vertex shader compiled as a fragment shader', [
        ('    case ShaderStage::Vertex: return shaderc_vertex_shader;', '    case ShaderStage::Vertex: return shaderc_fragment_shader;')]),
    ('9 compile: SPIR-V for Vulkan 1.0 (passes)', [
        ('options.SetTargetEnvironment(shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_3);',
         'options.SetTargetEnvironment(shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_0);')]),
    ('9 compile: no debug information (passes)', [
        ('    options.SetGenerateDebugInfo();\n    for (const auto& d : defines)', '    for (const auto& d : defines)')]),
    ('9 compile: the defines not given', [
        ('    for (const auto& d : defines) options.AddMacroDefinition(d.name, d.value);\n', '')]),
    ('9 compile: no includer', [
        ('    options.SetIncluder(std::make_unique<FileIncluder>());\n', '')]),
    ('9 compile: #include "x" looked for from the current folder', [
        ('            ? std::filesystem::path(requesting).parent_path() / requested : std::filesystem::path(requested);',
         '            ? std::filesystem::path(requested) : std::filesystem::path(requested);')]),
    ('9 compile: the label is the file name alone', [
        ('    const std::string label = name.generic_string();', '    const std::string label = name.filename().generic_string();')]),
    ('9 compile: trailing newlines kept (passes)', [
        ("        while (!messages.empty() && messages.back() == '\\n') messages.pop_back();\n", '')]),
    ('9 compile: a failure not logged', [
        ('        LogError() << kShaderCategory << NameOf(stage) << " shader failed to compile: " << label << "\\n" << messages << End();\n', '')]),
    ('9 compile: the success line in other words', [
        ('NameOf(stage) << " shader compiled: " << label', 'NameOf(stage) << " shader built: " << label')]),
    ('9 compile: the code not marked compiled', [
        ('code.source = name; code.compiled = true;', 'code.source = name; code.compiled = false;')]),

    # ---- Step 10: loading a shader's code
    ('10 load: the path not made absolute', [
        ('    const std::filesystem::path full = Absolute(path);\n    const auto fail', '    const std::filesystem::path full = path;\n    const auto fail')]),
    ('10 load: a missing file is InvalidArgument', [
        ('return fail(ErrorCode::FileNotFound, full.generic_string() + " (no such file)");', 'return fail(ErrorCode::InvalidArgument, full.generic_string() + " (no such file)");')]),
    ('10 load: a compile failure logged a second time', [
        ('        if (!compiled) return std::move(compiled).GetError().Context("loading " + full.generic_string());',
         '        if (!compiled) { LogError() << kShaderCategory << compiled.GetError() << End(); return std::move(compiled).GetError(); }')]),
    ('10 load: a size that is not whole words not refused', [
        ('    if (bytes.size() % 4u != 0u || bytes.empty())\n', '    if (bytes.empty())\n')]),
    ('10 load: the magic number not checked', [
        ('    if (code.spirv[0] != 0x07230203u) {\n        char b[16];', '    if (false) {\n        char b[16];')]),
    ('10 load: a .spv marked compiled', [
        ('code.stage = stage; code.source = full; code.compiled = false;', 'code.stage = stage; code.source = full; code.compiled = true;')]),
    ('10 load: no stage named, refused with the wrong code', [
        ('        Error e{ErrorCode::InvalidArgument, Absolute(path).generic_string() + ": the extension names no shader stage (.vert',
         '        Error e{ErrorCode::FileNotFound, Absolute(path).generic_string() + ": the extension names no shader stage (.vert')]),

    # ---- Step 11: the shader module
    ('11 module: the magic number not checked', [
        ('    if (spirv.size() < 5u || spirv[0] != 0x07230203u) {', '    if (spirv.size() < 5u) {')]),
    ('11 module: codeSize in words, not bytes', [
        ('ci.codeSize = spirv.size() * 4u; ci.pCode = spirv.data();', 'ci.codeSize = spirv.size(); ci.pCode = spirv.data();')]),
    ('11 module: the words not kept', [
        ('    out.stage_ = stage; out.spirv_.assign(spirv.begin(), spirv.end());', '    out.stage_ = stage;')]),
    ('11 module: the deleter ignores its owner (passes)', [
        ('void ShaderModule::ModuleDeleter::operator()(VkShaderModule h) const noexcept { if (h && owner) vkDestroyShaderModule',
         'void ShaderModule::ModuleDeleter::operator()(VkShaderModule h) const noexcept { if (h) vkDestroyShaderModule')]),

    # ---- Step 12: the description
    ('12 specialization: dataSize counts values, not bytes', [
        ('    return {uint32_t(entries.size()), entries.data(), data.size() * sizeof(VkBool32), data.data()};',
         '    return {uint32_t(entries.size()), entries.data(), data.size(), data.data()};')]),
    ('12 blend: alpha blending multiplies by ONE', [
        ('case BlendMode::AlphaBlend: b.blendEnable = VK_TRUE; b.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;',
         'case BlendMode::AlphaBlend: b.blendEnable = VK_TRUE; b.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;')]),
    ('12 blend: opaque blends', [
        ('case BlendMode::Opaque: b.srcColorBlendFactor', 'case BlendMode::Opaque: b.blendEnable = VK_TRUE; b.srcColorBlendFactor')]),
    ('12 blend: alpha not written (passes)', [
        ('    b.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;\n    b.colorBlendOp = b.alphaBlendOp = VK_BLEND_OP_ADD;',
         '    b.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT;\n    b.colorBlendOp = b.alphaBlendOp = VK_BLEND_OP_ADD;')]),
    ('12 defaults: a line width of 0', [
        ('rasterization.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE; rasterization.lineWidth = 1.0f;',
         'rasterization.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE; rasterization.lineWidth = 0.0f;')]),
    ('12 defaults: no culling', [
        ('rasterization.polygonMode = VK_POLYGON_MODE_FILL; rasterization.cullMode = VK_CULL_MODE_BACK_BIT;',
         'rasterization.polygonMode = VK_POLYGON_MODE_FILL; rasterization.cullMode = VK_CULL_MODE_NONE;')]),
    ('12 defaults: depth writes off', [
        ('depthStencil.depthWriteEnable = VK_TRUE; depthStencil.depthCompareOp = VK_COMPARE_OP_LESS; depthStencil.maxDepthBounds = 1.0f;',
         'depthStencil.depthWriteEnable = VK_FALSE; depthStencil.depthCompareOp = VK_COMPARE_OP_LESS; depthStencil.maxDepthBounds = 1.0f;')]),
    ('12 reset: only the stages cleared', [
        ('GraphicsPipelineBuilder& GraphicsPipelineBuilder::Reset() { desc_ = GraphicsPipelineDesc{}; return *this; }',
         'GraphicsPipelineBuilder& GraphicsPipelineBuilder::Reset() { desc_.stages.clear(); return *this; }')]),

    # ---- Step 13: the assembly
    ('13 assembly: earlier stages not cleared (passes)', [
        ('    o.stages.clear();\n    o.specializations.assign', '    o.specializations.assign')]),
    ('13 assembly: the entry point not passed', [
        ('s.pName = d.stages[i].entryPoint.c_str();', 's.pName = "main";')]),
    ('13 assembly: one scissor whatever the viewports', [
        ('o.viewport.viewportCount = o.viewport.scissorCount = d.viewportCount;', 'o.viewport.viewportCount = d.viewportCount; o.viewport.scissorCount = 1u;')]),
    ('13 assembly: a tessellation state always', [
        ('o.info.pTessellationState = d.patchControlPoints ? &o.tessellation : nullptr;', 'o.info.pTessellationState = &o.tessellation;')]),
    ('13 assembly: a dynamic state with no states (passes)', [
        ('o.info.pDynamicState = d.dynamicStates.empty() ? nullptr : &o.dynamic;', 'o.info.pDynamicState = &o.dynamic;')]),
    ('13 assembly: your structures not chained', [
        ('    o.rendering.pNext = LinkExtensionStructs(d.extensionStructs);\n', '    o.rendering.pNext = nullptr;\n')]),
    ('13 assembly: no DERIVATIVE flag with a base', [
        ('o.info.flags = d.flags | (d.basePipeline != VK_NULL_HANDLE ? VkPipelineCreateFlags(VK_PIPELINE_CREATE_DERIVATIVE_BIT) : 0u);', 'o.info.flags = d.flags;')]),
    ('13 assembly: base pipeline index 0', [
        ('o.info.basePipelineHandle = d.basePipeline; o.info.basePipelineIndex = -1;', 'o.info.basePipelineHandle = d.basePipeline; o.info.basePipelineIndex = 0;')]),

    # ---- Step 14: shaders into the description
    ('14 stages: a stage added twice is kept', [
        ('        if (s.stage == stage.stage) { AssertionFailed("one shader per stage", std::string("a ") + std::string(NameOf(stage.stage)) + " shader was added twice"); return *this; }',
         '        (void)s;')]),
    ('14 stages: a path naming no stage not asserted', [
        ('    if (!stage) { AssertionFailed("StageFromExtension(file)", file.generic_string() + ": the extension names no shader stage: give the stage"); return *this; }\n    return AddShader(file, *stage);',
         '    if (!stage) { return *this; }\n    return AddShader(file, *stage);')]),
    ("14 stages: a file's defines dropped", [
        ('    ShaderStageDesc s; s.stage = stage; s.file = file; s.defines = std::move(defines); return AddStage(std::move(s));',
         '    ShaderStageDesc s; s.stage = stage; s.file = file; (void)defines; return AddStage(std::move(s));')]),
    ('14 stages: SetEntryPoint names the first stage', [
        ('if (auto* s = LastStage("SetEntryPoint")) s->entryPoint = std::move(name);',
         'if (LastStage("SetEntryPoint")) desc_.stages.front().entryPoint = std::move(name);')]),
    ('14 stages: patch control points not stored', [
        ('GraphicsPipelineBuilder::SetPatchControlPoints(uint32_t n) { desc_.patchControlPoints = n; return *this; }',
         'GraphicsPipelineBuilder::SetPatchControlPoints(uint32_t n) { (void)n; return *this; }')]),

    # ---- Step 15: colour
    ('15 colour: a mode ignored', [
        ('GraphicsPipelineBuilder::AddColorAttachment(VkFormat f, BlendMode m) { desc_.colorAttachments.push_back({f, BlendStateFor(m)}); return *this; }',
         'GraphicsPipelineBuilder::AddColorAttachment(VkFormat f, BlendMode m) { (void)m; desc_.colorAttachments.push_back({f, BlendStateFor(BlendMode::Opaque)}); return *this; }')]),
    ('15 colour: SetColorFormat adds rather than replaces', [
        ('{ desc_.colorAttachments.assign(1, ColorAttachmentDesc{f, BlendStateFor(BlendMode::Opaque)}); return *this; }',
         '{ desc_.colorAttachments.push_back(ColorAttachmentDesc{f, BlendStateFor(BlendMode::Opaque)}); return *this; }')]),
    ('15 colour: the write mask not stored', [
        ('    desc_.colorAttachments[a].blend.colorWriteMask = m; return *this;', '    (void)m; return *this;')]),
    ('15 colour: an equation leaves blending off (passes)', [
        ('auto& b = desc_.colorAttachments[a].blend; b.blendEnable = VK_TRUE;', 'auto& b = desc_.colorAttachments[a].blend;')]),
    ('15 colour: the logic op stays off', [
        ('GraphicsPipelineBuilder::SetLogicOp(bool e, VkLogicOp op) { desc_.logicOpEnable = e; desc_.logicOp = op; return *this; }',
         'GraphicsPipelineBuilder::SetLogicOp(bool e, VkLogicOp op) { (void)e; desc_.logicOp = op; return *this; }')]),

    # ---- Step 16: vertex input, assembly and viewports
    ('16 vertex input: the rate ignored', [
        ('d.binding = b; d.stride = stride; d.inputRate = rate;', 'd.binding = b; d.stride = stride; (void)rate;')]),
    ('16 vertex layout: every offset 0', [
        ('        offset += 4u * n;\n', '')]),
    ('16 vertex layout: offsets in components, not bytes', [
        ('        offset += 4u * n;\n', '        offset += n;\n')]),
    ('16 vertex layout: the count not kept in range (passes)', [
        ('const uint32_t n = std::min(std::max(in.componentCount, 1u), 4u);', 'const uint32_t n = in.componentCount;')]),
    ('16 input assembly: primitive restart not stored', [
        ('GraphicsPipelineBuilder::SetPrimitiveRestart(bool e) { desc_.primitiveRestart = e; return *this; }',
         'GraphicsPipelineBuilder::SetPrimitiveRestart(bool e) { (void)e; return *this; }')]),

    # ---- Step 17: rasterisation
    ('17 raster: Line drawn as points', [
        ('m == PolygonMode::Line ? VK_POLYGON_MODE_LINE', 'm == PolygonMode::Line ? VK_POLYGON_MODE_POINT')]),
    ('17 raster: Front culls the back faces', [
        ('m == CullMode::Front ? VK_CULL_MODE_FRONT_BIT', 'm == CullMode::Front ? VK_CULL_MODE_BACK_BIT')]),
    ('17 raster: the front face reversed', [
        ('f == FrontFace::Clockwise ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE; return *this; }',
         'f == FrontFace::Clockwise ? VK_FRONT_FACE_COUNTER_CLOCKWISE : VK_FRONT_FACE_CLOCKWISE; return *this; }')]),
    ('17 raster: the factors do not turn the bias on', [
        ('auto& r = desc_.rasterization; r.depthBiasEnable = VK_TRUE; r.depthBiasConstantFactor = c;', 'auto& r = desc_.rasterization; r.depthBiasConstantFactor = c;')]),
    ('17 raster: your state taken in part', [
        ('GraphicsPipelineBuilder::SetRasterizationState(const VkPipelineRasterizationStateCreateInfo& s) { desc_.rasterization = s; return *this; }',
         'GraphicsPipelineBuilder::SetRasterizationState(const VkPipelineRasterizationStateCreateInfo& s) { desc_.rasterization.cullMode = s.cullMode; return *this; }')]),

    # ---- Step 18: multisampling
    ('18 multisample: the mask not stored', [
        ('GraphicsPipelineBuilder::SetSampleMask(uint32_t m) { desc_.sampleMask = m; return *this; }',
         'GraphicsPipelineBuilder::SetSampleMask(uint32_t m) { (void)m; return *this; }')]),
    ('18 multisample: alpha to one sets alpha to coverage', [
        ('GraphicsPipelineBuilder::SetAlphaToOne(bool e) { desc_.multisample.alphaToOneEnable = e ? VK_TRUE : VK_FALSE; return *this; }',
         'GraphicsPipelineBuilder::SetAlphaToOne(bool e) { desc_.multisample.alphaToCoverageEnable = e ? VK_TRUE : VK_FALSE; return *this; }')]),
    ('18 multisample: your state ignored', [
        ('GraphicsPipelineBuilder::SetMultisampleState(const VkPipelineMultisampleStateCreateInfo& s) { desc_.multisample = s; return *this; }',
         'GraphicsPipelineBuilder::SetMultisampleState(const VkPipelineMultisampleStateCreateInfo& s) { (void)s; return *this; }')]),
    ("18 multisample: your state's mask copied into the description (passes)", [
        ('GraphicsPipelineBuilder::SetMultisampleState(const VkPipelineMultisampleStateCreateInfo& s) { desc_.multisample = s; return *this; }',
         'GraphicsPipelineBuilder::SetMultisampleState(const VkPipelineMultisampleStateCreateInfo& s) { desc_.multisample = s; if (s.pSampleMask) desc_.sampleMask = *s.pSampleMask; return *this; }')]),

    # ---- Step 19: depth and stencil
    ('19 depth: the comparison ignored', [
        ('desc_.depthStencil.depthTestEnable = e ? VK_TRUE : VK_FALSE; desc_.depthStencil.depthCompareOp = op;', 'desc_.depthStencil.depthTestEnable = e ? VK_TRUE : VK_FALSE; (void)op;')]),
    ('19 depth: the depth format not stored', [
        ('GraphicsPipelineBuilder::SetDepthFormat(VkFormat f) { desc_.depthFormat = f; return *this; }', 'GraphicsPipelineBuilder::SetDepthFormat(VkFormat f) { (void)f; return *this; }')]),
    ('19 stencil: SetStencilOps copies whole faces', [
        ('desc_.depthStencil.front = keep(f, desc_.depthStencil.front); desc_.depthStencil.back = keep(b, desc_.depthStencil.back);',
         '(void)keep; desc_.depthStencil.front = f; desc_.depthStencil.back = b;')]),
    ('19 stencil: the masks on the front face only', [
        ('for (VkStencilOpState* s : {&desc_.depthStencil.front, &desc_.depthStencil.back}) { s->compareMask = c;',
         'for (VkStencilOpState* s : {&desc_.depthStencil.front}) { s->compareMask = c;')]),
    ('19 depth and stencil: your state ignored', [
        ('GraphicsPipelineBuilder::SetDepthStencilState(const VkPipelineDepthStencilStateCreateInfo& s) { desc_.depthStencil = s; return *this; }',
         'GraphicsPipelineBuilder::SetDepthStencilState(const VkPipelineDepthStencilStateCreateInfo& s) { (void)s; return *this; }')]),

    # ---- Step 20: the layout, and the rest
    ('20 reflection: a stage with no push block adds a range', [
        ('    if (!r.pushConstantSize) return;\n    const VkShaderStageFlags stage = ToVulkan(r.stage);', '    const VkShaderStageFlags stage = ToVulkan(r.stage);')]),
    ('20 dynamic state: listed twice', [
        ('    if (std::find(desc_.dynamicStates.begin(), desc_.dynamicStates.end(), s) == desc_.dynamicStates.end()) {\n        desc_.dynamicStates.push_back(s);\n    }',
         '    desc_.dynamicStates.push_back(s);')]),
    ('20 flags: replaced, not added to (passes)', [
        ('GraphicsPipelineBuilder::AddFlags(VkPipelineCreateFlags f) { desc_.flags |= f; return *this; }', 'GraphicsPipelineBuilder::AddFlags(VkPipelineCreateFlags f) { desc_.flags = f; return *this; }')]),
    ('20 base pipeline: not stored', [
        ('GraphicsPipelineBuilder::SetBasePipeline(VkPipeline p) { desc_.basePipeline = p; return *this; }', 'GraphicsPipelineBuilder::SetBasePipeline(VkPipeline p) { (void)p; return *this; }')]),
    ('20 your structures: not added', [
        ('GraphicsPipelineBuilder::AddExtensionStruct(void* s) { AppendExtensionStruct(desc_.extensionStructs, s); return *this; }',
         'GraphicsPipelineBuilder::AddExtensionStruct(void* s) { (void)s; return *this; }')]),
    ('20 layout: SetLayout not stored', [
        ('GraphicsPipelineBuilder::SetLayout(VkPipelineLayout l) { desc_.layout = l; return *this; }', 'GraphicsPipelineBuilder::SetLayout(VkPipelineLayout l) { (void)l; return *this; }')]),

    # ---- Step 21: the checks
    ('21 validate: a mesh stage not taken for a vertex stage', [
        ('if (!has(ShaderStage::Vertex) && !has(ShaderStage::Mesh)) p.push_back("no vertex shader stage was set");',
         'if (!has(ShaderStage::Vertex)) p.push_back("no vertex shader stage was set");')]),
    ('21 validate: no fragment-stage rule', [
        ('if (!has(ShaderStage::Fragment) && !desc_.colorAttachments.empty()) p.push_back("no fragment shader stage was set");', 'if (false) p.push_back("no fragment shader stage was set");')]),
    ('21 validate: no tessellation rules', [
        ('if (tess && desc_.patchControlPoints == 0u) p.push_back', 'if (false) p.push_back'),
        ('if (!tess && desc_.patchControlPoints != 0u) p.push_back', 'if (false) p.push_back')]),
    ('21 validate: no DERIVATIVE rule', [
        ('if ((desc_.flags & VK_PIPELINE_CREATE_DERIVATIVE_BIT) && desc_.basePipeline == VK_NULL_HANDLE)\n        p.push_back("the DERIVATIVE flag',
         'if (false)\n        p.push_back("the DERIVATIVE flag')]),
    ('21 validate: no colour rule', [
        ('if (desc_.colorAttachments.empty() && desc_.depthFormat == VK_FORMAT_UNDEFINED && desc_.stencilFormat == VK_FORMAT_UNDEFINED)\n        p.push_back("no colour attachment was added',
         'if (false)\n        p.push_back("no colour attachment was added')]),
    ('21 validate: no depth-format rule', [
        ('if (desc_.depthStencil.depthTestEnable && desc_.depthFormat == VK_FORMAT_UNDEFINED) p.push_back', 'if (false) p.push_back')]),
    ('21 validate: no stencil-format rule', [
        ('if (desc_.depthStencil.stencilTestEnable && desc_.stencilFormat == VK_FORMAT_UNDEFINED) p.push_back', 'if (false) p.push_back')]),
    ('21 validate: exactly 128 refused', [
        ('        if (uint64_t(r.offset) + r.size > 128u) p.push_back', '        if (uint64_t(r.offset) + r.size >= 128u) p.push_back')]),
    ('21 validate: no rule for your layout beside ranges', [
        ('        p.push_back("SetLayout was given, so the descriptor set layouts and push-constant ranges added would be ignored");',
         '        (void)0;')]),

    # ---- Step 22: the log line and the hash
    ('22 describe: one stage called stages', [
        ('return std::to_string(n) + " " + (n == 1 ? one : many); };', '(void)one; return std::to_string(n) + " " + many; };')]),
    ('22 describe: no stencil test', [
        ('if (d.depthStencil.stencilTestEnable) s += ", stencil test";', 'if (false) s += ", stencil test";')]),
    ('22 describe: no sample count', [
        ('if (d.multisample.rasterizationSamples > VK_SAMPLE_COUNT_1_BIT) s +=', 'if (false) s +=')]),
    ('22 hash: stages not sorted', [
        ('    std::sort(stages.begin(), stages.end(), [](const ShaderStageDesc* a, const ShaderStageDesc* b) { return a->stage < b->stage; });', '')]),
    ('22 hash: the entry point not mixed', [
        ('MixHash(h, BytesHash(s->entryPoint.data(), s->entryPoint.size())); ', '')]),
    ('22 hash: specialization data not mixed', [
        ('            MixHash(h, BytesHash(s->specialization->data.data(), s->specialization->data.size() * sizeof(VkBool32)));\n', '')]),
    ('22 hash: culling not mixed', [
        ('uint64_t(r.polygonMode), uint64_t(r.cullMode), uint64_t(r.frontFace),', 'uint64_t(r.polygonMode), uint64_t(r.frontFace),')]),
    ('22 hash: floats truncated to integers (passes)', [
        ('uint64_t Bits(float f) noexcept { return std::bit_cast<uint32_t>(f); }', 'uint64_t Bits(float f) noexcept { return uint64_t(int64_t(f)); }')]),

    # ---- Step 23: the pipeline object
    ('23 pipeline: Layout() gives nothing back', [
        ('VkPipelineLayout Pipeline::Layout() const noexcept { return layout_.Get(); }', 'VkPipelineLayout Pipeline::Layout() const noexcept { return VK_NULL_HANDLE; }')]),
    ('23 pipeline: the layout deleter ignores its owner', [
        ('void Pipeline::LayoutDeleter::operator()(VkPipelineLayout h) const noexcept { if (h && owner) vkDestroyPipelineLayout',
         'void Pipeline::LayoutDeleter::operator()(VkPipelineLayout h) const noexcept { if (h) vkDestroyPipelineLayout')]),
    ('23 pipeline: the pipeline deleter ignores its owner (passes)', [
        ('void Pipeline::PipelineDeleter::operator()(VkPipeline h) const noexcept { if (h && owner) vkDestroyPipeline',
         'void Pipeline::PipelineDeleter::operator()(VkPipeline h) const noexcept { if (h) vkDestroyPipeline')]),
    ('23 pipeline: Bind always binds for graphics (passes)', [
        ('void Pipeline::Bind(VkCommandBuffer cb) const noexcept { vkCmdBindPipeline(cb, bindPoint_, pipeline_.Get()); }',
         'void Pipeline::Bind(VkCommandBuffer cb) const noexcept { vkCmdBindPipeline(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline_.Get()); }')]),

    # ---- Step 24: Build
    ('24 build: Validate not asked', [
        ('    if (const auto problems = Validate(); !problems.empty()) {\n        std::string all; for (const auto& p : problems) all += "\\n  " + p;\n        return fail(Error(ErrorCode::InvalidArgument, "the pipeline description is not valid:" + all));',
         '    if (const auto problems = std::vector<std::string>{}; !problems.empty()) {\n        std::string all; for (const auto& p : problems) all += "\\n  " + p;\n        return fail(Error(ErrorCode::InvalidArgument, "the pipeline description is not valid:" + all));')]),
    ("24 build: a stage's failure logged again", [
        ('if (!m) { Error e = m.GetError(); e.Context("Could not build the pipeline"); return e; }   // logged where it happened',
         'if (!m) return fail(m.GetError());')]),
    ('24 build: the modules made are never destroyed', [
        ('modules.push_back(m->Handle()); owned.push_back(std::move(*m));', 'modules.push_back(m->Handle()); (void)new ShaderModule(std::move(*m));')]),
    ('24 build: the layout made without the push ranges', [
        ('li.pushConstantRangeCount = uint32_t(desc_.pushConstants.size()); li.pPushConstantRanges = desc_.pushConstants.data();\n        if (const VkResult r = vkCreatePipelineLayout(device.Handle(), &li, nullptr, &layout); r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreatePipelineLayout", r));\n        out.layout_ = UniqueHandle<VkPipelineLayout, Pipeline::LayoutDeleter>(layout, Pipeline::LayoutDeleter{device.Handle()});\n    }\n    GraphicsPipelineAssembly assembly;',
         'li.pushConstantRangeCount = 0u;\n        if (const VkResult r = vkCreatePipelineLayout(device.Handle(), &li, nullptr, &layout); r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreatePipelineLayout", r));\n        out.layout_ = UniqueHandle<VkPipelineLayout, Pipeline::LayoutDeleter>(layout, Pipeline::LayoutDeleter{device.Handle()});\n    }\n    GraphicsPipelineAssembly assembly;')]),
    ('24 build: the bind point compute', [
        ('Pipeline out; out.bindPoint_ = VK_PIPELINE_BIND_POINT_GRAPHICS;', 'Pipeline out; out.bindPoint_ = VK_PIPELINE_BIND_POINT_COMPUTE;')]),
    ('24 build: the pipeline not named (passes)', [
        ('"vkCreateGraphicsPipelines", r));\n    out.pipeline_ = UniqueHandle<VkPipeline, Pipeline::PipelineDeleter>(pipe, Pipeline::PipelineDeleter{device.Handle()});\n    NameObject(device.Handle(), VK_OBJECT_TYPE_PIPELINE, uint64_t(pipe), desc_.debugName);\n',
         '"vkCreateGraphicsPipelines", r));\n    out.pipeline_ = UniqueHandle<VkPipeline, Pipeline::PipelineDeleter>(pipe, Pipeline::PipelineDeleter{device.Handle()});\n')]),

    # ---- Step 25: the compute description
    ('25 compute: the stage given the vertex bit', [
        ('info.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;\n    info.stage.module = module;', 'info.stage.stage = VK_SHADER_STAGE_VERTEX_BIT;\n    info.stage.module = module;')]),
    ('25 compute: the entry point not passed', [
        ('info.stage.module = module; info.stage.pName = d.shader.entryPoint.c_str();', 'info.stage.module = module; info.stage.pName = "main";')]),
    ('25 compute: your structures not chained', [
        ('info.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;\n    info.pNext = LinkExtensionStructs(d.extensionStructs); info.flags = d.flags;',
         'info.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;\n    info.pNext = nullptr; info.flags = d.flags;')]),
    ('25 compute: the flags not passed', [
        ('info.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;\n    info.pNext = LinkExtensionStructs(d.extensionStructs); info.flags = d.flags;',
         'info.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;\n    info.pNext = LinkExtensionStructs(d.extensionStructs); info.flags = 0u;')]),
    ('25 compute: base pipeline index 0 (passes)', [
        ('    info.layout = layout; info.basePipelineIndex = -1;\n    return info;', '    info.layout = layout; info.basePipelineIndex = 0;\n    return info;')]),
    ('25 compute: SetShader keeps no file', [
        ('desc_.shader = ShaderStageDesc{}; desc_.shader.stage = ShaderStage::Compute; desc_.shader.file = f;', 'desc_.shader = ShaderStageDesc{}; desc_.shader.stage = ShaderStage::Compute; (void)f;')]),
    ('25 compute: the push range not stored (passes)', [
        ('ComputePipelineBuilder& ComputePipelineBuilder::AddPushConstantRange(VkShaderStageFlags st, uint32_t off, uint32_t size) {\n    VkPushConstantRange r{}; r.stageFlags = st; r.offset = off; r.size = size; desc_.pushConstants.push_back(r); return *this;',
         'ComputePipelineBuilder& ComputePipelineBuilder::AddPushConstantRange(VkShaderStageFlags st, uint32_t off, uint32_t size) {\n    (void)st; (void)off; (void)size; return *this;')]),

    # ---- Step 26: a buffer binds itself
    ("26 bind: a vertex buffer's usage not checked", [
        ('    if ((usage_ & VK_BUFFER_USAGE_VERTEX_BUFFER_BIT) == 0u) { AssertionFailed("vertex buffer usage", "a buffer made without VK_BUFFER_USAGE_VERTEX_BUFFER_BIT bound as a vertex buffer"); return; }\n', '')]),
    ("26 bind: an index buffer's usage not checked", [
        ('    if ((usage_ & VK_BUFFER_USAGE_INDEX_BUFFER_BIT) == 0u) { AssertionFailed("index buffer usage", "a buffer made without VK_BUFFER_USAGE_INDEX_BUFFER_BIT bound as an index buffer"); return; }\n', '')]),
    ('26 bind: a vertex buffer checked for index usage', [
        ('    if ((usage_ & VK_BUFFER_USAGE_VERTEX_BUFFER_BIT) == 0u) { AssertionFailed("vertex buffer usage"', '    if ((usage_ & VK_BUFFER_USAGE_INDEX_BUFFER_BIT) == 0u) { AssertionFailed("vertex buffer usage"')]),
    ('26 bind: the assertion names another condition', [
        ('AssertionFailed("index buffer usage", "a buffer made', 'AssertionFailed("usage", "a buffer made')]),
    ('26 bind: recorded after the assertion', [
        ('bound as a vertex buffer"); return; }', 'bound as a vertex buffer"); }')]),
    ('26 bind: the index offset ignored', [
        ('vkCmdBindIndexBuffer(commandBuffer, buffer_.Get(), offset, type);', '(void)offset; vkCmdBindIndexBuffer(commandBuffer, buffer_.Get(), 0u, type);')]),
    ('26 bind: the index type ignored', [
        ('vkCmdBindIndexBuffer(commandBuffer, buffer_.Get(), offset, type);', '(void)type; vkCmdBindIndexBuffer(commandBuffer, buffer_.Get(), offset, VK_INDEX_TYPE_UINT32);')]),
    ('26 bind: always vertex binding 0 (passes)', [
        ('vkCmdBindVertexBuffers(commandBuffer, binding, 1u, &handle, &offset);', '(void)binding; vkCmdBindVertexBuffers(commandBuffer, 0u, 1u, &handle, &offset);')]),
    ('26 bind: the vertex offset ignored (passes)', [
        ('vkCmdBindVertexBuffers(commandBuffer, binding, 1u, &handle, &offset);', '(void)offset; const VkDeviceSize zero = 0u; vkCmdBindVertexBuffers(commandBuffer, binding, 1u, &handle, &zero);')]),
]
for name, pairs in M:
    for a, b in pairs: assert SRC.count(a) == 1, (name, a[:60], SRC.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)
W = Path(tempfile.mkdtemp(prefix='mut21-'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
for d in ('lessons', 'apps', 'progress'): (W / d).mkdir()
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')
for f in (C / 'lessons').glob('*.html'): (W / 'lessons' / f.name).touch()
for f in (W / 'frg' / 'src').rglob('*.cpp'): f.unlink()
for f in (H / 'include').rglob('*.hpp'):                       # the reference's headers, its templates written in
    (W / 'frg' / 'include' / f.relative_to(H / 'include')).parent.mkdir(parents=True, exist_ok=True)
    shutil.copy(f, W / 'frg' / 'include' / f.relative_to(H / 'include'))
# As from a Windows prompt: Git's Unix folders off PATH, or `find` and `sort` in the .bat resolve to the Unix tools.
PATH = [p for p in os.environ['PATH'].split(os.pathsep)
        if not any(s in p.lower().replace('\\', '/') + '/' for s in ('/git/usr/', '/git/mingw64/', '/git/bin/'))]
env = {**os.environ, 'PATH': os.pathsep.join(PATH), 'FRG_NO_RECORD': '1'}
# A temporary folder of its own: the tests write fixed names there (frg_test21.vert, ...), and two runs at once sharing
# one would overwrite and delete each other's files.
(W / 'tmp').mkdir()
env['TEMP'] = env['TMP'] = str(W / 'tmp')


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '21'], cwd=W / 'frg', stdout=subprocess.PIPE,
                         stderr=subprocess.STDOUT, text=True, errors='replace', env=env)
    stopped = False
    try:
        out, _ = p.communicate(timeout=LIMIT)
    except subprocess.TimeoutExpired:
        subprocess.run(['taskkill', '/T', '/F', '/PID', str(p.pid)], capture_output=True)   # the run and every process it started
        stopped = True
        out, _ = p.communicate()
    lines = out.splitlines()
    failed = [l.strip() for l in lines if l.startswith('  FAILED') or l.startswith('  CRASHED')]
    if 'BUILD FAILED' in lines:      # cl's first error, without its folder: "file(line): error Cnnnn: ..."
        err = next((re.sub(r'^.*\\frg\\', '', l.strip()) for l in lines if re.search(r'error C\d', l)), 'see build.log')
        return 'NOT BUILT', 'BUILD FAILED', [err[:200]], lines
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), 'no summary')
    if passing == 'no summary' and any('they crashed' in l for l in lines):   # the whole run died: TestEngine.bat says so
        return 'CAUGHT', 'the run crashed, no summary', failed, lines
    if stopped: passing = f'stopped with taskkill after {LIMIT} s; {passing}'
    verdict = 'CAUGHT' if failed else 'WAITS' if any('waiting for functions' in l for l in lines) else \
              'MISSED' if passing != 'no summary' else 'NO COUNT'
    return verdict, passing.split('.')[0], failed, lines


ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
JOBS = [(name, pairs) for i, (name, pairs) in enumerate(M) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(SRC)
    print(f'{"unchanged":48s} {p}  {f}', flush=True)
for name, pairs in JOBS:
    text = SRC
    for a, b in pairs: text = text.replace(a, pad(a, b))
    v, p, f, lines = run(text)
    print(f'{name:48s} {v} {p}  {f}', flush=True)
    show = '.' if os.environ.get('SHOWALL') or v == 'NO COUNT' else \
           r'they crashed' if p.startswith('the run crashed') else CRASH if any(x.startswith('CRASHED') for x in f) else ''
    if show:
        for l in lines:
            if re.search(show, l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
