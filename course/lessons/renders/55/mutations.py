# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 55's mutations: each one change to the reference engine's Lesson 55 code; Test55Compute.cpp must catch every one
not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test55Compute) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run.
The flags are the earlier runner's. ONLY='name|name' runs only those (with "unchanged"); DRYRUN=1 only counts the
search strings (python3 /home/you/frgtools/mutcheck.py 55 does the same without running anything).
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); the first forty-nine are the
earlier edition's, renamed.
A name ending "(passes)" breaks a rule no test of this lesson can see on the course's machine: the page says "checked
only by reading it", and the run shows that the tests pass."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    # ---- the earlier edition's forty-nine, renamed with their step
    ('09 dispatch: rounded down', 'a / b + (a % b != 0u ? 1u : 0u); };', 'a / b; };'),
    ('09 dispatch: the textbook rounding', 'a / b + (a % b != 0u ? 1u : 0u); };', '(a + b - 1u) / b; };'),
    ('09 dispatch: zero local is one group', 'return b == 0u ? 0u : a / b', 'return b == 0u ? 1u : a / b'),
    ('09 dispatch: y by x', 'up(p.y,l.y)', 'up(p.y,l.x)'),
    ('09 dispatch: z always 1', 'up(p.z,l.z)}', '1u}'),
    ('10 limits: count from size', 'c.maxWorkGroupCount[i] = p.limits.maxComputeWorkGroupCount[i];', 'c.maxWorkGroupCount[i] = p.limits.maxComputeWorkGroupSize[i];'),
    ('10 limits: size of x for all (passes)', 'c.maxWorkGroupSize[i] = p.limits.maxComputeWorkGroupSize[i];', 'c.maxWorkGroupSize[i] = p.limits.maxComputeWorkGroupSize[0];'),
    ('10 limits: invocations lost', 'c.maxWorkGroupInvocations = p.limits.maxComputeWorkGroupInvocations;', ''),
    ('10 limits: shared memory lost', 'c.maxSharedMemorySize = p.limits.maxComputeSharedMemorySize;', ''),
    ('11 validate: count at the limit refused', 'if (gs[i] > lim.maxWorkGroupCount[i])', 'if (gs[i] >= lim.maxWorkGroupCount[i])'),
    ('11 validate: count against x', 'if (gs[i] > lim.maxWorkGroupCount[i])', 'if (gs[i] > lim.maxWorkGroupCount[0])'),
    ('11 validate: size against x', 'if (ls[i] > lim.maxWorkGroupSize[i])', 'if (ls[i] > lim.maxWorkGroupSize[0])'),
    ('11 validate: sizes not checked', 'if (ls[i] > lim.maxWorkGroupSize[i])', 'if (false)'),
    ('11 validate: product in 32 bits', 'const uint64_t inv = uint64_t(l.x)*l.y*l.z;', 'const uint64_t inv = uint64_t(l.x*l.y*l.z);'),
    ('11 validate: product at the limit refused', 'if (inv > lim.maxWorkGroupInvocations)', 'if (inv >= lim.maxWorkGroupInvocations)'),
    ('11 validate: product not checked', 'if (inv > lim.maxWorkGroupInvocations)', 'if (false)'),
    ('11 validate: the first only', 'const uint64_t inv = uint64_t(l.x)*l.y*l.z;', 'if (!m.empty()) return m;\n    const uint64_t inv = uint64_t(l.x)*l.y*l.z;'),
    ('11 validate: y count VUID', '"groupCountY-00387"', '"groupCountY-00386"'),
    ('11 validate: y size VUID', '"y-06430"', '"y-06429"'),
    ('11 validate: the value as the limit', '"], " + std::to_string(lim.maxWorkGroupCount[i])', '"], " + std::to_string(gs[i])'),
    ('11 validate: product VUID', '" (VUID-RuntimeSpirv-x-06432)"', '" (VUID-RuntimeSpirv-x-06429)"'),
    ('11 shared: at the limit refused', 'return b <= lim.maxSharedMemorySize;', 'return b < lim.maxSharedMemorySize;'),
    ('12 setter: words keep the module', 'desc_.shader = ShaderStageDesc{}; desc_.shader.stage = ShaderStage::Compute; desc_.shader.spirv.assign(w.begin(), w.end());', 'desc_.shader.spirv.assign(w.begin(), w.end());'),
    ('12 setter: code keeps the module', 'desc_.shader = ShaderStageDesc{}; desc_.shader.stage = ShaderStage::Compute; desc_.shader.spirv = c.spirv;', 'desc_.shader.spirv = c.spirv;'),
    ('12 setter: module keeps the file', 'desc_.shader = ShaderStageDesc{}; desc_.shader.stage = ShaderStage::Compute; desc_.shader.module = m;', 'desc_.shader.module = m;'),
    ('12 setter: ShaderModule ignored', 'SetShader(const ShaderModule& module) { return SetShader(module.Handle()); }', 'SetShader(const ShaderModule& module) { (void)module; return *this; }'),
    ('12 setter: set layout lost', 'ComputePipelineBuilder::AddDescriptorSetLayout(VkDescriptorSetLayout l) { desc_.setLayouts.push_back(l); return *this; }', 'ComputePipelineBuilder::AddDescriptorSetLayout(VkDescriptorSetLayout l) { (void)l; return *this; }'),
    ('12 setter: reflection ignored', 'ComputePipelineBuilder::AddLayoutFromReflection(const ReflectionResult& r) { AddReflectedPushConstants(desc_.pushConstants, r); return *this; }', 'ComputePipelineBuilder::AddLayoutFromReflection(const ReflectionResult& r) { (void)r; return *this; }'),
    ('12 setter: layout ignored', 'ComputePipelineBuilder::SetLayout(VkPipelineLayout l) { desc_.layout = l; return *this; }', 'ComputePipelineBuilder::SetLayout(VkPipelineLayout l) { (void)l; return *this; }'),
    ('12 setter: cache handle ignored', 'ComputePipelineBuilder::SetCache(VkPipelineCache c) { desc_.cache = c; return *this; }', 'ComputePipelineBuilder::SetCache(VkPipelineCache c) { (void)c; return *this; }'),
    ('12 setter: cache object ignored', 'ComputePipelineBuilder::SetCache(const PipelineCache& cache) { return SetCache(cache.Handle()); }', 'ComputePipelineBuilder::SetCache(const PipelineCache& cache) { (void)cache; return *this; }'),
    ('12 setter: name ignored', 'ComputePipelineBuilder::SetDebugName(std::string n) { desc_.debugName = std::move(n); return *this; }', 'ComputePipelineBuilder::SetDebugName(std::string n) { (void)n; return *this; }'),
    ('12 setter: Reset does nothing', 'ComputePipelineBuilder::Reset() { desc_ = ComputePipelineDesc{}; return *this; }', 'ComputePipelineBuilder::Reset() { return *this; }'),
    ('12 setter: specialization ignored', 'SetSpecialization(const Specialization& specialization) { desc_.shader.specialization = &specialization; return *this; }', 'SetSpecialization(const Specialization& specialization) { (void)specialization; return *this; }'),
    ('12 setter: stage flags replaced', 'AddStageFlags(VkPipelineShaderStageCreateFlags flags) { desc_.shader.flags |= flags; return *this; }', 'AddStageFlags(VkPipelineShaderStageCreateFlags flags) { desc_.shader.flags = flags; return *this; }'),
    ('12 setter: words keep the specialization', 'desc_.shader = ShaderStageDesc{}; desc_.shader.stage = ShaderStage::Compute; desc_.shader.spirv.assign(w.begin(), w.end());', '{ const Specialization* keep = desc_.shader.specialization; desc_.shader = ShaderStageDesc{}; desc_.shader.specialization = keep; } desc_.shader.stage = ShaderStage::Compute; desc_.shader.spirv.assign(w.begin(), w.end());'),
    ('12 reflection: an empty range added', '    if (!r.pushConstantSize) return;\n    const VkShaderStageFlags stage', '    const VkShaderStageFlags stage'),
    ('13 build: a module logged as words', 'std::string what = "a shader module";', 'std::string what = "SPIR-V, 0 words";'),
    ('13 build: a file logged as words', 'owned.emplace(std::move(*m)); what = s.file.string();', 'owned.emplace(std::move(*m)); what = "SPIR-V, " + std::to_string(code->spirv.size()) + " words";'),
    ('13 build: graphics bind point', 'Pipeline out; out.bindPoint_ = VK_PIPELINE_BIND_POINT_COMPUTE;', 'Pipeline out; out.bindPoint_ = VK_PIPELINE_BIND_POINT_GRAPHICS;'),
    ('13 build: specialization dropped', 'spec = s.specialization->Info(); ci.stage.pSpecializationInfo = &spec;', 'spec = s.specialization->Info();'),
    ('13 build: your layout destroyed', 'Pipeline::LayoutDeleter{VK_NULL_HANDLE});   // the caller', 'Pipeline::LayoutDeleter{device.Handle()});   // the caller'),
    ('13 build: your layout ignored', 'out.bindPoint_ = VK_PIPELINE_BIND_POINT_COMPUTE;\n    VkPipelineLayout layout = desc_.layout;', 'out.bindPoint_ = VK_PIPELINE_BIND_POINT_COMPUTE;\n    VkPipelineLayout layout = VK_NULL_HANDLE;'),
    ('13 build: push ranges lost', 'li.pushConstantRangeCount = uint32_t(desc_.pushConstants.size()); li.pPushConstantRanges = desc_.pushConstants.data();\n        if (const VkResult r = vkCreatePipelineLayout(device.Handle(), &li, nullptr, &layout); r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreatePipelineLayout", r));\n        out.layout_ = UniqueHandle<VkPipelineLayout, Pipeline::LayoutDeleter>(layout, Pipeline::LayoutDeleter{device.Handle()});\n    }\n    VkComputePipelineCreateInfo', 'if (const VkResult r = vkCreatePipelineLayout(device.Handle(), &li, nullptr, &layout); r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreatePipelineLayout", r));\n        out.layout_ = UniqueHandle<VkPipelineLayout, Pipeline::LayoutDeleter>(layout, Pipeline::LayoutDeleter{device.Handle()});\n    }\n    VkComputePipelineCreateInfo'),
    ('13 build: no shader not logged', 'else return fail(Error(ErrorCode::InvalidArgument, "the compute pipeline has no shader', 'else return (Error(ErrorCode::InvalidArgument, "the compute pipeline has no shader'),
    ('13 build: no log line', '<< "Compute pipeline built: " << what << took << End();', '<< "" << End();'),
    ('13 build: bytes, not words', 'what = "SPIR-V, " + std::to_string(s.spirv.size()) + " words";', 'what = "SPIR-V, " + std::to_string(s.spirv.size() * 4u) + " words";'),
    ('13 build: logged at Debug', 'LogInfo() << LogCategoryName{"ComputePipeline"} << "Compute pipeline built: "', 'LogDebug() << LogCategoryName{"ComputePipeline"} << "Compute pipeline built: "'),
    ('13 build: the cache not passed (passes)', 'vkCreateComputePipelines(device.Handle(), desc_.cache, 1, &ci', 'vkCreateComputePipelines(device.Handle(), VK_NULL_HANDLE, 1, &ci'),
    # ---- added for the FRG edition (13 November 2026): one for each rule that had none
    ('10 limits: count of x for all (passes)', 'c.maxWorkGroupCount[i] = p.limits.maxComputeWorkGroupCount[i];', 'c.maxWorkGroupCount[i] = p.limits.maxComputeWorkGroupCount[0];'),
    ('11 validate: the product first', 'm.push_back("local size " + std::to_string(l.x)', 'm.insert(m.begin(), "local size " + std::to_string(l.x)'),
    ('12 setter: words left at stage Vertex', 'desc_.shader.stage = ShaderStage::Compute; desc_.shader.spirv.assign(w.begin(), w.end());', 'desc_.shader.spirv.assign(w.begin(), w.end());'),
    ('12 setter: code, its words not kept', 'desc_.shader.spirv = c.spirv;', ''),
    ('13 build: your module ignored', 'VkShaderModule module = s.module;', 'VkShaderModule module = VK_NULL_HANDLE;'),
    ('13 build: your module destroyed', 'r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateComputePipelines", r));',
     'r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateComputePipelines", r));\n    if (s.module) vkDestroyShaderModule(device.Handle(), s.module, nullptr);'),
    ('13 build: a module made here never destroyed', '        module = owned->Handle();\n    }', '        module = owned->Handle(); (void)new ShaderModule(std::move(*owned));\n    }'),
    ('13 build: a refused vkCreateComputePipelines not logged (passes)', 'r < 0) return fail(Error(ErrorCode::VulkanCallFailed, "vkCreateComputePipelines", r));',
     'r < 0) return Error(ErrorCode::VulkanCallFailed, "vkCreateComputePipelines", r);'),
    ('13 build: a shader that fails logged again (passes)',
     'auto m = ShaderModule::Create(device, s.spirv, ShaderStage::Compute);\n            if (!m) { Error e = m.GetError(); e.Context("Could not build the compute pipeline"); return e; }',
     'auto m = ShaderModule::Create(device, s.spirv, ShaderStage::Compute);\n            if (!m) return fail(m.GetError());'),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O1', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('tests/TestMain.cpp', 'tests/TestCraft.cpp', 'tests/Test55Compute.cpp'):
    o = W / (Path(t).stem + '.o')
    subprocess.run(['g++', *FLAGS, '-c', t, '-o', str(o)], cwd=FRG, check=True)
    TESTS.append(str(o))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src):
    try:
        objs = fastref.objects(src, FLAGS, cwd=FRG)    # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or ''))
    b = subprocess.run(['g++', *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=FRG, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=FRG, capture_output=True, text=True, env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', ['(timed out)']
    if os.environ.get('KEEP'):                        # KEEP=file: the whole test output of the last run, kept
        Path(os.environ['KEEP']).write_text(r.stdout + r.stderr)
    lines = r.stdout.splitlines()
    failed = [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), None)
    if passing is None: return f'CRASHED (exit {r.returncode})', failed or [f'CRASHED (exit {r.returncode})']
    return passing, failed


NOTE = ('("10 limits: size of x for all" and "10 limits: count of x for all" cannot be caught on this GPU: its '
        'maxComputeWorkGroupSize is 1024 and its maxComputeWorkGroupCount 65535 on every axis. "13 build: the cache not '
        'passed" cannot be: a pipeline built through a cache and without one are the same on it, and its cache holds nothing '
        'but its header (Lesson 47, Step 2). No test makes a Vulkan call of Build fail or gives it a shader that fails, so '
        'the two "logged" mutations marked (passes) cannot be caught.)')
print(NOTE)
p, f = run(REF)
print(f'{"unchanged":56s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')   # 'a|b': run only these, for a quick check
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    verdict = 'BUILD FAILED' if p == 'BUILD FAILED' else 'CAUGHT' if f else 'MISSED'   # a crash or a time-out is caught
    print(f'{name:56s} {verdict} {p.split(".")[0] if verdict != "BUILD FAILED" else ""}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(FRG)), ignore_errors=True)   # this run's objects
