# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 119's mutations: each one change to the reference implementation's Lesson 119 code; Test119RtPipelineBuilder.cpp
must catch every one, except those marked "(passes)", which are predicted to pass: what they break is checked only by
reading it.
    python3 mutations.py COURSE > mutations.out
The tests are compiled once; each mutation recompiles only the piece of refimpl.cpp it changed (lessonkit/fastref.py),
at -O0 (the tests' results do not depend on the optimisation), one mutation at a time. Names start with the step of
the rule they break."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    ('8 stage: callable not ray tracing', ' ||\n           stage == ShaderStage::AnyHit || stage == ShaderStage::Intersection || stage == ShaderStage::Callable;', ' ||\n           stage == ShaderStage::AnyHit || stage == ShaderStage::Intersection;'),
    ('8 stage: any stage accepted', '    if (!IsRayTracingStage(stage.stage))\n    {', '    if (false)\n    {'),
    ('8 stage: index off by one', '    desc_.stages.push_back(std::move(stage));\n    return uint32_t(desc_.stages.size() - 1u);', '    desc_.stages.push_back(std::move(stage));\n    return uint32_t(desc_.stages.size());'),
    ('8 stage: entry point not kept', '    s.entryPoint = std::move(entryPoint);                          // copied: the builder owns the name\n', ''),
    ('8 stage: file not kept', '    s.file = file;\n    s.defines = std::move(defines);', '    s.defines = std::move(defines);'),
    ('9 group: closest hit left 0', '    g.closestHitShader = VK_SHADER_UNUSED_KHR;\n    g.anyHitShader = VK_SHADER_UNUSED_KHR;', '    g.anyHitShader = VK_SHADER_UNUSED_KHR;'),
    ('9 group: intersection left 0', '    g.intersectionShader = VK_SHADER_UNUSED_KHR;\n    return g;', '    return g;'),
    ('9 group: no sType', '    g.sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR;\n    g.type = type;', '    g.type = type;'),
    ('9 group: general stage lost', '    g.generalShader = stage;\n', ''),
    ('9 group: triangle any hit lost', 'TRIANGLES_HIT_GROUP_KHR);\n    g.closestHitShader = closestHit;\n    g.anyHitShader = anyHit;', 'TRIANGLES_HIT_GROUP_KHR);\n    g.closestHitShader = closestHit;'),
    ('9 group: procedural intersection lost', '    g.intersectionShader = intersection;\n', ''),
    ('9 group: index off by one', '    g.generalShader = stage;\n    desc_.groups.push_back(g);\n    return uint32_t(desc_.groups.size() - 1u);', '    g.generalShader = stage;\n    desc_.groups.push_back(g);\n    return uint32_t(desc_.groups.size());'),
    ('10 setter: dynamic state twice', '    if (std::find(desc_.dynamicStates.begin(), desc_.dynamicStates.end(), state) == desc_.dynamicStates.end())\n', ''),
    ('10 setter: flags replaced', '    desc_.flags |= flags;', '    desc_.flags = flags;'),
    ('10 setter: recursion ignored', '    desc_.maxRecursionDepth = depth;\n', ''),
    ('11 assemble: given module ignored', '        s.module = i < modules.size() && modules[i] != VK_NULL_HANDLE ? modules[i] : desc.stages[i].module;', '        s.module = desc.stages[i].module;'),
    ('11 assemble: no dynamic when given', '    out.info.pDynamicState = desc.dynamicStates.empty() ? nullptr : &out.dynamic;', '    out.info.pDynamicState = nullptr;'),
    ('11 assemble: no pNext', '    out.info.pNext = LinkExtensionStructs(desc.extensionStructs);\n', ''),
    ('11 assemble: recursion 1', '    out.info.maxPipelineRayRecursionDepth = desc.maxRecursionDepth;', '    out.info.maxPipelineRayRecursionDepth = 1u;'),
    ('11 assemble: no layout', '    out.info.layout = layout;\n    out.info.basePipelineIndex = -1;', '    out.info.basePipelineIndex = -1;'),
    ('12 validate: index past not said', '            problems.push_back(at + "stage " + std::to_string(index) + " does not exist; there are " + std::to_string(count));\n', ''),
    ('12 validate: index <=', '            if (index < count) return true;', '            if (index <= count) return true;'),
    ('12 validate: hit kinds unchecked', '            if (desc_.stages[index].stage != kind)', '            if (false)'),
    ('12 validate: any hit unchecked', '        wantKind(g.anyHitShader, ShaderStage::AnyHit, "any hit");\n', ''),
    ('12 validate: callable refused', '            else if (kind != ShaderStage::Miss && kind != ShaderStage::Callable)', '            else if (kind != ShaderStage::Miss)'),
    ('12 validate: general kind unchecked', '            else if (kind != ShaderStage::Miss && kind != ShaderStage::Callable)', '            else if (false)'),
    ('12 validate: procedural needs nothing', '            if (g.intersectionShader == VK_SHADER_UNUSED_KHR) problems.push_back(at + "a procedural hit group needs an intersection stage");\n            else wantKind', '            wantKind'),
    ('12 validate: any raygen stage counts', '            if (kind == ShaderStage::RayGeneration) rayGeneration = true;', '            if (kind == ShaderStage::RayGeneration || kind == ShaderStage::Miss) rayGeneration = true;'),
    ('12 validate: recursion >=', '    if (desc_.maxRecursionDepth > deviceMaxRecursion)', '    if (desc_.maxRecursionDepth >= deviceMaxRecursion)'),
    ('12 validate: first problem only', '        const VkRayTracingShaderGroupCreateInfoKHR& g = desc_.groups[n];', '        if (!problems.empty()) break;\n        const VkRayTracingShaderGroupCreateInfoKHR& g = desc_.groups[n];'),
    ('13 build: validation skipped', '    if (const std::vector<std::string> problems = Validate(rt.maxRayRecursionDepth); !problems.empty())', '    if (const std::vector<std::string> problems = Validate(rt.maxRayRecursionDepth); false)'),
    ('13 build: wrong bind point', '    out.bindPoint_ = VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR;', '    out.bindPoint_ = VK_PIPELINE_BIND_POINT_COMPUTE;'),
    ('8 stage: code SPIR-V not kept', '    s.spirv = code.spirv;\n', ''),
    ('8 stage: code stage not kept', '    s.stage = code.stage;\n', ''),
    ('8 stage: defines not kept', '    s.defines = std::move(defines);', ''),
    ('13 build: modules not kept', '        owned.push_back(std::move(m).Value());', ''),
    ('13 build: SPIR-V ignored', '            if (!s.spirv.empty()) return ShaderModule::Create(device, s.spirv, s.stage);\n', ''),
    ('13 build: your layout destroyed', '(layout, Pipeline::LayoutDeleter{VK_NULL_HANDLE});\n    else\n    {\n        VkPipelineLayoutCreateInfo li{};\n        li.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;\n        li.setLayoutCount = uint32_t(desc_.setLayouts.size());',
     '(layout, Pipeline::LayoutDeleter{device.Handle()});\n    else\n    {\n        VkPipelineLayoutCreateInfo li{};\n        li.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;\n        li.setLayoutCount = uint32_t(desc_.setLayouts.size());'),
    # FRG edition (13 November 2026): one for each rule that had none
    # Step 8, "AddShader(file): the stage from the file's extension"
    ('8 stage: the extension ignored', ': give the stage");\n        return VK_SHADER_UNUSED_KHR;\n    }\n    return AddShader(file, *stage);', ': give the stage");\n        return VK_SHADER_UNUSED_KHR;\n    }\n    return AddShader(file, ShaderStage::RayGeneration);'),
    # Step 9, "nothing is checked here: a group is kept as asked"
    ('9 group: a general hit stage dropped', '    VkRayTracingShaderGroupCreateInfoKHR g = RtUnusedGroup(VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR);\n    g.generalShader = stage;\n', '    if (stage < desc_.stages.size() && desc_.stages[stage].stage == ShaderStage::ClosestHit) return VK_SHADER_UNUSED_KHR;\n    VkRayTracingShaderGroupCreateInfoKHR g = RtUnusedGroup(VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR);\n    g.generalShader = stage;\n'),
    # Step 10, "AddDescriptorSetLayout appends"
    ('10 setter: set layouts not kept', '    desc_.setLayouts.push_back(layout);\n', ''),
    # Step 10, "AddPushConstantRange keeps the stages, the offset and the size": the tests use offset 0
    ('10 setter: push offset lost (passes)', '    r.offset = offset;\n', ''),
    # Step 10, "AddExtensionStruct is AppendExtensionStruct"
    ('10 setter: your structure not kept', '    AppendExtensionStruct(desc_.extensionStructs, structure);\n', ''),
    # Step 11, "one stage create-info for each stage, with its sType"
    ('11 assemble: no stage sType', '        s.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;\n        s.stage = ToVulkan(desc.stages[i].stage);', '        s.stage = ToVulkan(desc.stages[i].stage);'),
    # Step 11, "pName points at the description's entry point"
    ('11 assemble: pName a literal', '        s.pName = desc.stages[i].entryPoint.c_str();', '        s.pName = "main";'),
    # Step 11, "the assembly's groups are a copy of the description's"
    ('11 assemble: groups not copied', '    out.groups = desc.groups;\n', ''),
    # Step 11, "stageCount, pStages, groupCount and pGroups describe the assembly's arrays"
    ('11 assemble: no stage count', '    out.info.stageCount = uint32_t(out.stages.size());', '    out.info.stageCount = 0u;'),
    # Step 11, "one stage for each stage of the description": the assembly emptied first; no test fills one twice
    ('11 assemble: not cleared (passes)', '    out.stages.clear();\n    for (size_t i = 0; i < desc.stages.size(); ++i)', '    for (size_t i = 0; i < desc.stages.size(); ++i)'),
    # Step 12, "the kind in a sentence: an before a vowel"
    ('12 validate: one article for all', '    return (vowel ? "an " : "a ") + name + " stage";', '    return "a " + name + " stage";'),
    # Step 12, "no ray generation group is said"
    ('12 validate: no ray generation not said', '    if (!rayGeneration) problems.push_back("no ray generation group: nothing can start a ray");\n', ''),
    # Step 13, "without the extension, ExtensionMissing": the course's GPU has it
    ('13 build: no extension check (passes)', '    if (!create) return fail(Error(ErrorCode::ExtensionMissing, "vkCreateRayTracingPipelinesKHR is not available: enable VK_KHR_ray_tracing_pipeline"));\n', ''),
    # Step 13, "the limit is the device's own maxRayRecursionDepth": 31 on the course's GPU
    ('13 build: the limit taken as 31 (passes)', 'Validate(rt.maxRayRecursionDepth); !problems.empty())', 'Validate(31u); !problems.empty())'),
    # Step 13, "Build's own failures are logged at Error, once": no test reads the log
    ('13 build: own failure not logged (passes)', '        e.Context("Could not build the ray tracing pipeline");\n        LogError() << LogCategory() << e << End();\n        return e;', '        e.Context("Could not build the ray tracing pipeline");\n        return e;'),
    # Step 13, "a stage whose module cannot be made: not logged again": no test makes one fail
    ('13 build: module failure logged twice (passes)', '            e.Context("Could not build the ray tracing pipeline");\n            return e;', '            e.Context("Could not build the ray tracing pipeline");\n            LogError() << LogCategory() << e << End();\n            return e;'),
    # Step 13, "through the description's cache": no test gives Build a cache
    ('13 build: the cache ignored (passes)', '    if (const VkResult r = create(device.Handle(), VK_NULL_HANDLE, desc_.cache, 1u, &a.info, nullptr, &pipe); r < 0)', '    if (const VkResult r = create(device.Handle(), VK_NULL_HANDLE, VK_NULL_HANDLE, 1u, &a.info, nullptr, &pipe); r < 0)'),
    # Step 13, "the success is logged at Info": no test reads the log
    ('13 build: success not logged (passes)', '    LogInfo() << LogCategory() << "Ray tracing pipeline built: " << uint64_t(a.stages.size()) << " stages, " << uint64_t(desc_.groups.size())\n              << " groups" << End();\n', ''),
]
for name, a, b in M: assert REF.count(a) == 1, name

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
V = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test119RtPipelineBuilder'):
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(W / f'{t}.o')], cwd=V, check=True)
    TESTS.append(str(W / f'{t}.o'))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src):
    try:
        objs = fastref.objects(src, FLAGS, cwd=V)      # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or ''))
    b = subprocess.run(['g++', *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=V, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=V, capture_output=True, text=True, env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', ['(timed out)']
    failed = [l.strip() for l in r.stdout.splitlines() if l.strip().startswith('FAILED')]
    passing = next((l.strip() for l in r.stdout.splitlines() if 'passing' in l), '?')
    return passing, failed


p, f = run(REF)
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    if p == 'BUILD FAILED':
        print(f'{name:40s} BUILD FAILED  {f}', flush=True); continue
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2))
    print(f'{name:40s} {("CAUGHT" if whole else "CRASHED") if f or not whole else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(V)), ignore_errors=True)   # this run's objects
