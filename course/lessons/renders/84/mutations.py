# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 84's mutations: each one change to the reference engine's Lesson 84 code (refimpl.cpp), a mistake against one
rule of Steps 7 to 10. Test84Conditional.cpp must catch every one, except those marked (passes): the ones the page says
no test can see on the course's GPU ("checked only by reading"); and one marked (timing), caught or missed as the GPU's
timing falls (nowait.out holds ten runs of it alone).
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3, and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the tests that need a GPU.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 84 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). REPEAT=n runs each chosen mutation n times (nowait.out: REPEAT=10 with
ONLY='10 copy: no wait (timing)'). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt (with REPEAT, DIR/<name>_<k>.txt). BASE='FAILED   name|...'
gives the unchanged run's failures to a part that does not run it.
Each search string must occur exactly once in refimpl.cpp. Each name starts with the build step whose rule it breaks.
A mutation is CAUGHT when a test fails or crashes that the unchanged run passed, or the whole run crashes; MISSED when
its failures are only the unchanged run's, or none; WAITS (a function is still to write), NOT BUILT (the mutation itself
is wrong), NO COUNT (no summary line: nothing to count).
The FRG edition (13 November 2026) added one for each rule that had none. Moved to Windows on 15 December 2026."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
COPY = '    vkCmdCopyQueryPoolResults(cmd, pool, query, 1u, predicate, offset, 4u, VK_QUERY_RESULT_WAIT_BIT);'
ROOM = '    if (offset > bufferSize || bufferSize - offset < 4u)   // no 32-bit value fits from the offset'
M = [
    ('7 support: extension never found', '        if (std::strcmp(e.extensionName, VK_EXT_CONDITIONAL_RENDERING_EXTENSION_NAME) == 0) support.extension = true;', '        (void)e;'),
    ('7 support: inherited from the other', '    support.inheritedConditionalRendering = conditional.inheritedConditionalRendering == VK_TRUE;', '    support.inheritedConditionalRendering = conditional.conditionalRendering == VK_TRUE;'),
    ('7 support: features never read', '    support.conditionalRendering = conditional.conditionalRendering == VK_TRUE;', ''),
    ('7 executes: inverted ignored', '    return (predicate != 0u) != inverted;   // the flag turns the test round', '    return predicate != 0u;'),
    ('7 executes: low bit only', '    return (predicate != 0u) != inverted;   // the flag turns the test round', '    return ((predicate & 1u) != 0u) != inverted;'),
    ('8 predicate: usage not checked', '    if ((usage & VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT) == 0u)', '    if (false)'),
    ('8 predicate: offset not checked', '    if (offset % 4u != 0u)\n        problems.push_back("an offset of " + std::to_string(offset) + ", not a multiple of 4 "\n                           "(VUID-VkConditionalRenderingBeginInfoEXT-offset-01984)");', '    if (false)\n        problems.push_back("an offset of " + std::to_string(offset) + ", not a multiple of 4 "\n                           "(VUID-VkConditionalRenderingBeginInfoEXT-offset-01984)");'),
    ('8 predicate: end strict', ROOM, '    if (offset > bufferSize || bufferSize - offset <= 4u)'),
    ('8 predicate: end only past', ROOM, '    if (offset >= bufferSize)'),
    ('8 predicate: copy usage not checked', '    if (writtenByCopy && (usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) == 0u)', '    if (false)'),
    ('8 predicate: copy usage always checked', '    if (writtenByCopy && (usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) == 0u)', '    if ((usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) == 0u)'),
    ('7 support: features asked without the extension (passes)', '    if (!support.extension) return support;\n    VkPhysicalDeviceConditionalRenderingFeaturesEXT conditional{};', '    VkPhysicalDeviceConditionalRenderingFeaturesEXT conditional{};'),
    ('9 load: only begin checked (passes)', '    if (out.begin_ == nullptr || out.end_ == nullptr)\n        return Error', '    if (out.begin_ == nullptr)\n        return Error'),
    ('9 begin: no null guard (passes)', '        FRG_ASSERT(begin_ != nullptr, "ConditionalRendering::Begin on an object Load did not make");\n        return;', '        FRG_ASSERT(begin_ != nullptr, "ConditionalRendering::Begin on an object Load did not make");'),
    ('9 end: no null guard (passes)', '        FRG_ASSERT(end_ != nullptr, "ConditionalRendering::End on an object Load did not make");\n        return;', '        FRG_ASSERT(end_ != nullptr, "ConditionalRendering::End on an object Load did not make");'),
    ('9 load: no check', '    if (out.begin_ == nullptr || out.end_ == nullptr)\n        return Error', '    if (false)\n        return Error'),
    ('9 begin: inverted ignored', '    info.flags = inverted ? VkConditionalRenderingFlagsEXT(VK_CONDITIONAL_RENDERING_INVERTED_BIT_EXT) : 0u;', '    info.flags = 0u;'),
    ('9 begin: offset 0', '    info.offset = offset;\n    info.flags', '    info.offset = 0u;\n    info.flags'),
    ('10 copy: no wait (timing)', COPY, COPY.replace('VK_QUERY_RESULT_WAIT_BIT', '0u')),
    ('10 copy: offset 0', COPY, COPY.replace('predicate, offset,', 'predicate, 0u,')),
    ('10 copy: no barrier (passes)', '    barrier.dstAccessMask = VK_ACCESS_2_CONDITIONAL_RENDERING_READ_BIT_EXT;\n    VkDependencyInfo dependency{};\n    dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;\n    dependency.memoryBarrierCount = 1u;\n    dependency.pMemoryBarriers = &barrier;\n    vkCmdPipelineBarrier2(cmd, &dependency);\n}', '    barrier.dstAccessMask = VK_ACCESS_2_CONDITIONAL_RENDERING_READ_BIT_EXT;\n    VkDependencyInfo dependency{};\n    dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;\n    dependency.memoryBarrierCount = 1u;\n    dependency.pMemoryBarriers = &barrier;\n    (void)dependency;\n}'),
    # FRG edition: one for each rule that had none
    ('7 support: feature structure without its sType', '    conditional.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONDITIONAL_RENDERING_FEATURES_EXT;\n', ''),
    ('8 predicate: room without the past-the-end test', ROOM, '    if (bufferSize - offset < 4u)'),
    ('8 predicate: stops at the first problem', '"(VUID-VkConditionalRenderingBeginInfoEXT-buffer-01982)");\n', '"(VUID-VkConditionalRenderingBeginInfoEXT-buffer-01982)");\n    if (!problems.empty()) return problems;\n'),
    ('8 predicate: no numbers in the text (passes)', '"an offset of " + std::to_string(offset) + ", not a multiple of 4 "\n                           "(VUID-VkConditionalRenderingBeginInfoEXT-offset-01984)"', '"an offset that is not a multiple of 4 "\n                           "(VUID-VkConditionalRenderingBeginInfoEXT-offset-01984)"'),
    ('9 end: records nothing', 'Load did not make");\n        return;\n    }\n    end_(cmd);', 'Load did not make");\n        return;\n    }\n    (void)cmd;'),
    ('10 copy: 64-bit', COPY, COPY.replace('VK_QUERY_RESULT_WAIT_BIT', 'VK_QUERY_RESULT_WAIT_BIT | VK_QUERY_RESULT_64_BIT')),
    # phase B: the feature structure without its sType is caught by the comparison, not by the layer; this one by the layer
    ('7 support: features2 without its sType', '    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;\n    features.pNext = &conditional;\n', '    features.pNext = &conditional;\n'),
]

for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut84-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '84'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
JOBS = [(name, a, b, t) for i, (name, a, b) in enumerate(M) for t in range(int(os.environ.get('REPEAT', '1'))) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(REF)
    BASE = set(f)
    print(f'{"unchanged":42s} {p}  {f}', flush=True)
for name, a, b, t in JOBS:
    v, p, f, lines = run(REF.replace(a, b))
    if KEEP:
        (KEEP / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + (f'_{t + 1}' if os.environ.get('REPEAT') else '') + '.txt')).write_text(
            ''.join(l.replace(str(W), '<copy>') + '\n' for l in lines), encoding='utf-8')
    print(f'{name:42s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
