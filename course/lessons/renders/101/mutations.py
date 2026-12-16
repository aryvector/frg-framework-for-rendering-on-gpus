# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 101's mutations: each one change to the reference engine's Lesson 101 code (refimpl.cpp), a mistake against
one rule of Steps 7 to 10. Test101ShaderObjects.cpp must catch every one not marked "(passes)": a name ending "(passes)"
breaks a rule no test of this lesson can see on the course's GPU, and the page says "checked only by reading".
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3, and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the four tests that need a GPU.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 101 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt. BASE='FAILED   name|...' gives the unchanged run's failures
to a part that does not run it.
Each search string must occur exactly once in refimpl.cpp.
A mutation is CAUGHT when a test fails or crashes that the unchanged run passed, or the whole run crashes; MISSED when
its failures are only the unchanged run's, or none; WAITS (a function is still to write), NOT BUILT (the mutation itself
is wrong), NO COUNT (no summary line: nothing to count).
"state: no vertex input" and "state: no blend equation" carry no "(passes)": layer 1.4.357 decides them (the vertex
input left out is reported, 04914, and caught; the blend equation left out with blending off is not, and passes).
Moved to Windows on 16 December 2026, the list of mutations unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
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
    ('create: next stage not given', '        info[k].nextStage = k == 0 ? VkShaderStageFlags{VK_SHADER_STAGE_FRAGMENT_BIT} : 0u;   // what may follow it', '        info[k].nextStage = 0u;'),
    ('create: no push constants', '        info[k].pushConstantRangeCount = uint32_t(pushConstants.size());', '        info[k].pushConstantRangeCount = 0u;'),
    ('bind: fragment left out', '    const VkShaderEXT shaders[5] = {pair.vertex, pair.fragment, VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE};', '    const VkShaderEXT shaders[5] = {pair.vertex, VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE, VK_NULL_HANDLE};'),
    ('state: no viewport', '    vkCmdSetViewportWithCount(cmd, 1u, &viewport);', ''),
    ('state: rasterizer discard not set', '    vkCmdSetRasterizerDiscardEnable(cmd, VK_FALSE);\n    RecordDrawState', '    RecordDrawState'),
    ('state: Lesson 100 six left out', '    RecordDrawState(cmd, draw);                                   // Lesson 100\'s six', ''),
    ('state: no blend equation', '    blendEquation_(cmd, 0u, 1u, &replace);', ''),
    ('state: nothing written', '    writeMask_(cmd, 0u, 1u, &rgba);', '    const VkColorComponentFlags none = 0u;\n    writeMask_(cmd, 0u, 1u, &none);'),
    ('state: polygon mode not set', '    polygonMode_(cmd, VK_POLYGON_MODE_FILL);', ''),
    ('create: never linked (passes)', '        info[k].flags = linked ? VkShaderCreateFlagsEXT{VK_SHADER_CREATE_LINK_STAGE_BIT_EXT} : 0u;', '        info[k].flags = 0u;'),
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

for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut101-'))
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
KEEP = Path(os.environ['KEEP']) if os.environ.get('KEEP') else None
if KEEP: KEEP.mkdir(parents=True, exist_ok=True)
CRASH = re.compile(r'(?i)crash|exception|violation|divide|0xc0')


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '101'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
    verdict = 'CAUGHT' if set(failed) - BASE else 'WAITS' if any('waiting for functions' in l for l in lines) else \
              'MISSED' if passing != 'no summary' else 'NO COUNT'
    return verdict, passing.split('.')[0], failed, lines


BASE = {x for x in os.environ.get('BASE', '').split('|') if x}   # the unchanged run's failures
ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
JOBS = [(name, a, b) for i, (name, a, b) in enumerate(M) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(REF)
    BASE = set(f)
    print(f'{"unchanged":52s} {p}  {f}', flush=True)
for name, a, b in JOBS:
    v, p, f, lines = run(REF.replace(a, b))
    if KEEP:
        (KEEP / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(
            ''.join(l.replace(str(W), '<copy>') + '\n' for l in lines), encoding='utf-8')
    print(f'{name:52s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
