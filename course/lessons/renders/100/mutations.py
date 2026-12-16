# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 100's mutations: each one change to the reference engine's Lesson 100 code (refimpl.cpp), a mistake against
one rule of Steps 9 to 12. Test100DynamicState.cpp must catch every one not marked "(passes)": a name ending "(passes)"
breaks a rule no test of this lesson can see, and the page says "checked only by reading".
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3, and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the four tests that need a GPU.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 100 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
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
The last six were added for the FRG edition (13 November 2026), one for each rule that had none."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
M = [
    ('support: core always false', '    support.core13 = properties.apiVersion >= VK_API_VERSION_1_3;', '    support.core13 = false;'),
    ('support: extension never found', '        if (std::strcmp(e.extensionName, VK_EXT_EXTENDED_DYNAMIC_STATE_3_EXTENSION_NAME) == 0) support.extension3 = true;', '        (void)e;'),
    ('support: unrestricted never read', '    support.topologyUnrestricted = limits.dynamicPrimitiveTopologyUnrestricted == VK_TRUE;', '    support.topologyUnrestricted = false;'),
    ('mirrors: one column wrong', '    const float a = m[0], b = m[4], c = m[8];', '    const float a = m[0], b = m[1], c = m[2];'),
    ('mirrors: translation read', '    const float g = m[2], h = m[6], i = m[10];', '    const float g = m[12], h = m[13], i = m[14];'),
    ('mirrors: at or below 0', '    return determinant < 0.0f;', '    return determinant <= 0.0f;'),
    ('mirrors: sign of x only', '    return determinant < 0.0f;', '    return a < 0.0f;'),
    ('front face: never turned', '    if (!mirrors) return modelFront;\n    return modelFront == VK_FRONT_FACE_COUNTER_CLOCKWISE ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE;', '    (void)mirrors;\n    return modelFront;'),
    ('front face: always clockwise when mirrored', '    return modelFront == VK_FRONT_FACE_COUNTER_CLOCKWISE ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE;', '    return VK_FRONT_FACE_CLOCKWISE;'),
    ('bind: static never invalidates', '    std::erase_if(valid_, [&](VkDynamicState s) { return !Has(dynamic_, s); });', ''),
    ('bind: everything invalidated', '    std::erase_if(valid_, [&](VkDynamicState s) { return !Has(dynamic_, s); });', '    valid_.clear();'),
    ('bind: since-bind kept', '    sinceBind_.clear();\n}', '}'),
    ('set: not valid', '    if (!Has(valid_, state)) valid_.push_back(state);', ''),
    ('check: no pipeline allowed', '        problems.push_back("no pipeline is bound");\n        return problems;', '        return problems;'),
    ('check: missing not reported', '        if (!Has(valid_, s))\n', '        if (false)\n'),
    ('check: 08608 not reported', '        if (!Has(dynamic_, s))\n            problems.push_back(Named(s) + " was set', '        if (false)\n            problems.push_back(Named(s) + " was set'),
    ('check: wrong VUID for the front face', '        case VK_DYNAMIC_STATE_FRONT_FACE: return " (VUID-vkCmdDraw-None-07841)";', '        case VK_DYNAMIC_STATE_FRONT_FACE: return " (VUID-vkCmdDraw-None-07840)";'),
    ('dynamics: line width for the topology', '    return {VK_DYNAMIC_STATE_CULL_MODE,         VK_DYNAMIC_STATE_FRONT_FACE,         VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY,', '    return {VK_DYNAMIC_STATE_CULL_MODE,         VK_DYNAMIC_STATE_FRONT_FACE,         VK_DYNAMIC_STATE_LINE_WIDTH,'),
    ('record: cull mode fixed', '    vkCmdSetCullMode(cmd, state.cullMode);', '    vkCmdSetCullMode(cmd, VK_CULL_MODE_BACK_BIT);'),
    ('record: front face fixed', '    vkCmdSetFrontFace(cmd, state.frontFace);', '    vkCmdSetFrontFace(cmd, VK_FRONT_FACE_COUNTER_CLOCKWISE);'),
    ('record: depth test always on', '    vkCmdSetDepthTestEnable(cmd, state.depthTest ? VK_TRUE : VK_FALSE);', '    vkCmdSetDepthTestEnable(cmd, VK_TRUE);'),
    ('record: tracker not told', '        for (const VkDynamicState s : DrawStateDynamics()) tracker->Set(s);', '        (void)tracker;'),
    ('record: depth write from the test', '    vkCmdSetDepthWriteEnable(cmd, state.depthWrite ? VK_TRUE : VK_FALSE);', '    vkCmdSetDepthWriteEnable(cmd, state.depthTest ? VK_TRUE : VK_FALSE);'),
    ('record: depth write always on', '    vkCmdSetDepthWriteEnable(cmd, state.depthWrite ? VK_TRUE : VK_FALSE);', '    vkCmdSetDepthWriteEnable(cmd, VK_TRUE);'),
    ('record: compare op always LESS', '    vkCmdSetDepthCompareOp(cmd, state.depthCompare);', '    vkCmdSetDepthCompareOp(cmd, VK_COMPARE_OP_LESS);'),
    ('record: topology always a list', '    vkCmdSetPrimitiveTopology(cmd, state.topology);', '    vkCmdSetPrimitiveTopology(cmd, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);'),
    ('set: since the bind not each once', '    if (!Has(sinceBind_, state)) sinceBind_.push_back(state);', '    sinceBind_.push_back(state);'),
    ('name: front face missing', '        case VK_DYNAMIC_STATE_FRONT_FACE: return "VK_DYNAMIC_STATE_FRONT_FACE";\n', ''),
    ('name: depth compare missing', '        case VK_DYNAMIC_STATE_DEPTH_COMPARE_OP: return "VK_DYNAMIC_STATE_DEPTH_COMPARE_OP";\n', ''),
    ('record: stencil never recorded', '    if (state.stencil)\n        RecordStencilState(cmd, *state.stencil, tracker);', '    (void)0;'),
    # added for the FRG edition (13 November 2026), one for each rule that had none
    ('support: polygon mode never read', '    support.polygonMode = features.extendedDynamicState3PolygonMode == VK_TRUE;', '    support.polygonMode = false;'),
    ('support: structures chained without it (passes)', '    if (!support.extension3) return support;\n', ''),
    ('check: no pipeline, then the rest too (passes)', '        problems.push_back("no pipeline is bound");\n        return problems;', '        problems.push_back("no pipeline is bound");'),
    ('name: another state without its number (passes)', '        default: return "dynamic state " + std::to_string(int(s));', '        default: return "dynamic state";'),
    ('check: the 08608 lines first (passes)',
     '    for (const VkDynamicState s : dynamic_)\n        if (!Has(valid_, s))\n            problems.push_back(Named(s) + " is dynamic in the bound pipeline and has no value set" + MissingVuid(s));\n    for (const VkDynamicState s : sinceBind_)\n        if (!Has(dynamic_, s))\n            problems.push_back(Named(s) + " was set, but the bound pipeline has it static (VUID-vkCmdDraw-None-08608)");',
     '    for (const VkDynamicState s : sinceBind_)\n        if (!Has(dynamic_, s))\n            problems.push_back(Named(s) + " was set, but the bound pipeline has it static (VUID-vkCmdDraw-None-08608)");\n    for (const VkDynamicState s : dynamic_)\n        if (!Has(valid_, s))\n            problems.push_back(Named(s) + " is dynamic in the bound pipeline and has no value set" + MissingVuid(s));'),
    ('dynamics: another order (passes)', '    return {VK_DYNAMIC_STATE_CULL_MODE,         VK_DYNAMIC_STATE_FRONT_FACE,', '    return {VK_DYNAMIC_STATE_FRONT_FACE,         VK_DYNAMIC_STATE_CULL_MODE,'),
]

for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut100-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '100'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
