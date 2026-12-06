# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 101's mutations: each one change to the reference engine's Lesson 101 code; Test101ShaderObjects.cpp must catch
every one not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test101ShaderObjects) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run,
one mutation at a time. The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation).
ONLY='name|name' runs only those (with "unchanged"); KEEP=dir keeps each run's whole test output there; python3 /home/you/frgtools/mutcheck.py 101 counts the search
strings without running anything.
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash) and took the tests after
it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading it", and
the run shows that the tests pass. Six earlier ones that passed on the 1.3.275 layers were renamed so (13 November
2026); the last eight were added for the FRG edition, one for each rule that had none. "state: no vertex input" and
"state: no blend equation" are left unmarked: the 1.4.357 layers decided them (21 November 2026: the vertex input left
out is reported, 04914, and caught; the blend equation left out with blending off is not, 10864, and passes)."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
# Step 8's order: the optimisation's problem moved before the four parts' (a block cut from REF, so it matches exactly)
_a = REF.index('    std::vector<std::string> problems;\n    for (const Part& p : four)\n')
_m = REF.index('    if (linkTimeOptimization && !partsRetainLinkInfo)\n', _a)
_e = REF.index('(VUID-VkGraphicsPipelineCreateInfo-flags-06609)");\n', _m) + len('(VUID-VkGraphicsPipelineCreateInfo-flags-06609)");\n')
LTO_LAST = REF[_a:_e]
_decl = '    std::vector<std::string> problems;\n'
LTO_FIRST = _decl + REF[_m:_e] + REF[_a + len(_decl):_m]
M = [
    ('support: objects never found', '        if (std::strcmp(e.extensionName, VK_EXT_SHADER_OBJECT_EXTENSION_NAME) == 0) support.shaderObjectExtension = true;', ''),
    ('support: structures always chained (passes)', '    if (support.shaderObjectExtension) { *next = &objects; next = &objects.pNext; }', '    { *next = &objects; next = &objects.pNext; }'),
    ('support: fast linking from the feature (passes)', '        support.fastLinking = linking.graphicsPipelineLibraryFastLinking == VK_TRUE;', '        support.fastLinking = support.graphicsPipelineLibrary;'),
    ('plan: a vertex input per vertex shader', '    plan.parts = 1u + vertexShaders + fragmentShaders + outputs;   // one vertex input serves them all', '    plan.parts = 2u * vertexShaders + fragmentShaders + outputs;'),
    ('plan: zero not checked', '    if (vertexShaders == 0u || fragmentShaders == 0u || outputs == 0u) return plan;', ''),
    ('plan: links summed', '    plan.links = vertexShaders * fragmentShaders * outputs;', '    plan.links = vertexShaders + fragmentShaders + outputs;'),
    ('link: missing not reported', '        if (holders == 0u) problems.push_back', '        if (false) problems.push_back'),
    ('link: twice not reported', '        if (holders > 1u)\n', '        if (false)\n'),
    ('link: one library a part', '            if ((flags & p.bit) != 0u) ++holders;            // a library may hold more than one part', '            if (flags == VkGraphicsPipelineLibraryFlagsEXT(p.bit)) ++holders;'),
    ('link: LTO not checked', '    if (linkTimeOptimization && !partsRetainLinkInfo)', '    if (false)'),
    ('load: no check', '    if (!out.create_ || !out.destroy_ || !out.bind_ || !out.polygonMode_ || !out.samples_ || !out.sampleMask_ ||\n        !out.alphaToCoverage_ || !out.blendEnable_ || !out.blendEquation_ || !out.writeMask_ || !out.vertexInput_ ||\n        !out.depthClamp_ || !out.alphaToOne_)', '    if (false)'),
    ('create: next stage not given', '        info[k].nextStage = k == 0 ? VK_SHADER_STAGE_FRAGMENT_BIT : 0u;   // what may follow it', '        info[k].nextStage = 0u;'),
    ('create: no push constants', '        info[k].pushConstantRangeCount = uint32_t(pushConstants.size());', '        info[k].pushConstantRangeCount = 0u;'),
    ('bind: fragment left out', '    const VkShaderEXT shaders[5] = {pair.vertex, pair.fragment, VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE};', '    const VkShaderEXT shaders[5] = {pair.vertex, VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE};'),
    ('state: no viewport', '    vkCmdSetViewportWithCount(cmd, 1u, &viewport);', ''),
    ('state: rasterizer discard not set', '    vkCmdSetRasterizerDiscardEnable(cmd, VK_FALSE);\n    RecordDrawState', '    RecordDrawState'),
    ('state: Lesson 100 six left out', '    RecordDrawState(cmd, draw);                                   // Lesson 100\'s six', ''),
    ('state: no blend equation', '    blendEquation_(cmd, 0u, 1u, &replace);', ''),
    ('state: nothing written', '    writeMask_(cmd, 0u, 1u, &rgba);', '    const VkColorComponentFlags none = 0u;\n    writeMask_(cmd, 0u, 1u, &none);'),
    ('state: polygon mode not set', '    polygonMode_(cmd, VK_POLYGON_MODE_FILL);', ''),
    ('create: never linked (passes)', '        info[k].flags = linked ? VK_SHADER_CREATE_LINK_STAGE_BIT_EXT : 0u;', '        info[k].flags = 0u;'),
    ('create: set layouts ignored (passes)', '        info[k].setLayoutCount = uint32_t(setLayouts.size());', '        info[k].setLayoutCount = 0u;'),
    ('bind: two stages, not five', '    bind_(cmd, 5u, stages, shaders);', '    bind_(cmd, 2u, stages, shaders);'),
    ('state: no vertex input', '    vertexInput_(cmd, 0u, nullptr, 0u, nullptr);', ''),
    ('state: no depth bounds test (passes)', '    vkCmdSetDepthBoundsTestEnable(cmd, VK_FALSE);', ''),
    ('state: no stencil op (passes)', '    vkCmdSetStencilOp(cmd, VK_STENCIL_FACE_FRONT_AND_BACK, VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP, VK_STENCIL_OP_KEEP,\n                      VK_COMPARE_OP_ALWAYS);', ''),
    ('state: width and height swapped', '    const VkViewport viewport{0.0f, 0.0f, float(extent.width), float(extent.height), 0.0f, 1.0f};\n    const VkRect2D scissor{{0, 0}, extent};', '    const VkViewport viewport{0.0f, 0.0f, float(extent.height), float(extent.width), 0.0f, 1.0f};\n    const VkRect2D scissor{{0, 0}, {extent.height, extent.width}};'),
    ('state: depth clamp never set', '    if (depthClampFeature_) depthClamp_(cmd, VK_FALSE);          // asked for only on a device made with the feature', ''),
    ('state: alpha to one never set', '    if (alphaToOneFeature_) alphaToOne_(cmd, VK_FALSE);', ''),
    ('load: features not kept', '    out.depthClampFeature_ = device.EnabledFeatures().depthClamp;   // each adds a state a draw needs', ''),
    # added for the FRG edition (13 November 2026), one for each rule that had none
    ('support: library feature never read', '    support.graphicsPipelineLibrary = library.graphicsPipelineLibrary == VK_TRUE;', '    support.graphicsPipelineLibrary = false;'),
    ('support: features asked for with neither (passes)', '    if (!support.shaderObjectExtension && !support.libraryExtension) return support;\n', ''),
    ('link: a VUID in the missing part\'s words (passes)', '        if (holders == 0u) problems.push_back(std::string("no library holds the ") + p.name + " part");', '        if (holders == 0u) problems.push_back(std::string("no library holds the ") + p.name + " part (VUID-VkGraphicsPipelineCreateInfo-flags-08909)");'),
    ('link: the optimisation first (passes)', LTO_LAST, LTO_FIRST),
    ('create: code size in words', '        info[k].codeSize = code.size_bytes();', '        info[k].codeSize = code.size();'),
    ('create: nothing destroyed after a failure (passes)', '        for (const VkShaderEXT s : made)\n            if (s != VK_NULL_HANDLE) destroy_(device, s, nullptr);\n', ''),
    ('destroy: a null one destroyed too (passes)', '    if (pair.vertex != VK_NULL_HANDLE) destroy_(device, pair.vertex, nullptr);', '    destroy_(device, pair.vertex, nullptr);'),
    ('state: no primitive restart', '    vkCmdSetPrimitiveRestartEnable(cmd, VK_FALSE);', ''),
    # added after the independent review (22 November 2026): the rule names both features, and only depth clamp's had one
    ('load: alpha to one not kept', '    out.alphaToOneFeature_ = device.EnabledFeatures().alphaToOne;', ''),
]
for name, a, b in M: assert REF.count(a) == 1, name

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test101ShaderObjects'):
    o = W / f'{t}.o'
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(o)], cwd=FRG, check=True)
    TESTS.append(str(o))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


KEEP = os.environ.get('KEEP', '')   # KEEP=dir: each run's whole test output kept there, as <mutation>.txt


def run(src, name='unchanged'):
    try:
        objs = fastref.objects(src, FLAGS, cwd=FRG)    # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or ''))
    b = subprocess.run(['g++', *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=FRG, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=FRG, capture_output=True, text=True, env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', []
    if KEEP:
        Path(KEEP).mkdir(parents=True, exist_ok=True)
        (Path(KEEP) / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(r.stdout + r.stderr)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s*\d+ of \d+ passing', l)), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith('FAILED')]


def verdict(p, f):
    if p == 'BUILD FAILED': return 'BUILD FAILED'
    if p.startswith('TIMED OUT'): return p
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2))
    if not whole: return 'CRASHED'
    return 'CAUGHT' if f else 'MISSED'


p, f = run(REF)
print(f'{"unchanged":52s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')   # 'a|b': run only these, for a quick check
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b), name)
    v = verdict(p, f)
    shown = p.split(".")[0] if v in ('CAUGHT', 'MISSED', 'CRASHED') else ''
    print(f'{name:52s} {v} {shown}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(FRG)), ignore_errors=True)   # this run's objects
