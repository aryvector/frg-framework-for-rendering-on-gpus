# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 82's mutations: each one change to the reference engine's Lesson 82 code (refimpl.cpp), a mistake against one
rule of Steps 7 to 9. Test82Indirect.cpp must catch every one, except those marked (passes): the ones the page says
no test can see on the course's GPU ("checked only by reading").
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3, and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the tests that need a GPU.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 82 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt. BASE='FAILED   name|...' gives the unchanged run's failures
to a part that does not run it.
Each search string must occur exactly once in refimpl.cpp.
A mutation is CAUGHT when a test fails or crashes that the unchanged run passed, or the whole run crashes; MISSED when
its failures are only the unchanged run's, or none; WAITS (a function is still to write), NOT BUILT (the mutation itself
is wrong), NO COUNT (no summary line: nothing to count). A skipped test is not counted in "N of M passing".
Moved to Windows on 15 December 2026, the list of mutations unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
M = [
    ('7 limits: multi from first (passes)', '    return {features.multiDrawIndirect == VK_TRUE, features.drawIndirectFirstInstance == VK_TRUE,\n            properties.limits.maxDrawIndirectCount};', '    return {features.drawIndirectFirstInstance == VK_TRUE, features.drawIndirectFirstInstance == VK_TRUE,\n            properties.limits.maxDrawIndirectCount};'),
    ('7 limits: max 1', '            properties.limits.maxDrawIndirectCount};', '            1u};'),
    ('8 usage: not checked', '    if ((bufferUsage & VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT) == 0u)', '    if (false)'),
    ('8 offset: not checked', '    if (offset % 4u != 0u)\n        problems.push_back("an offset of " + std::to_string(offset) + ", not a multiple of 4" + vuid', '    if (false)\n        problems.push_back("an offset of " + std::to_string(offset) + ", not a multiple of 4" + vuid'),
    ('8 multi: one counted', '    if (drawCount > 1u && !limits.multiDrawIndirect)', '    if (drawCount > 0u && !limits.multiDrawIndirect)'),
    ('8 multi: not checked', '    if (drawCount > 1u && !limits.multiDrawIndirect)', '    if (false)'),
    ('8 max: not checked', '    if (drawCount > limits.maxDrawIndirectCount)', '    if (false)'),
    ('8 stride: for one draw too', '    if (drawCount > 1u && (stride % 4u != 0u || stride < commandSize))', '    if (stride % 4u != 0u || stride < commandSize)'),
    ('8 stride: size not checked', '    if (drawCount > 1u && (stride % 4u != 0u || stride < commandSize))', '    if (drawCount > 1u && stride % 4u != 0u)'),
    ('8 stride: four not checked', '    if (drawCount > 1u && (stride % 4u != 0u || stride < commandSize))', '    if (drawCount > 1u && stride < commandSize)'),
    ('8 size: strict', '    if (drawCount > 0u && bufferSize < needed)', '    if (drawCount > 0u && bufferSize <= needed)'),
    ('8 size: not checked', '    if (drawCount > 0u && bufferSize < needed)', '    if (false)'),
    ('8 size: no draws checked', '    if (drawCount > 0u && bufferSize < needed)', '    if (bufferSize < needed)'),
    ('8 size: 00488 always', '                           (drawCount > 1u ? (indexed ? "drawCount-00540)" : "drawCount-00488)")\n                                           : (indexed ? "drawCount-00539)" : "drawCount-00487)")));', '                           (indexed ? "drawCount-00540)" : "drawCount-00488)"));'),
    ('8 size: indexed as plain', '                           (drawCount > 1u ? (indexed ? "drawCount-00540)" : "drawCount-00488)")\n                                           : (indexed ? "drawCount-00539)" : "drawCount-00487)")));', '                           (drawCount > 1u ? "drawCount-00488)" : "drawCount-00487)"));'),
    ('8 stride: indexed as plain', '                           std::to_string(commandSize) + " bytes" + vuid + (indexed ? "drawCount-00528)" : "drawCount-00476)"));', '                           std::to_string(commandSize) + " bytes" + vuid + "drawCount-00476)");'),
    ('8 names: always vkCmdDrawIndirect', '    const bool indexed = commandSize == sizeof(VkDrawIndexedIndirectCommand);', '    const bool indexed = false;'),
    ('8 names: always indexed', '    const std::string vuid = indexed ? " (VUID-vkCmdDrawIndexedIndirect-" : " (VUID-vkCmdDrawIndirect-";', '    const std::string vuid = " (VUID-vkCmdDrawIndexedIndirect-";'),
    ('8 max: no VUID', '                           std::to_string(limits.maxDrawIndirectCount) + vuid + "drawCount-02719)");', '                           std::to_string(limits.maxDrawIndirectCount));'),
    ('9 first: feature ignored', '    if (limits.drawIndirectFirstInstance) return violations;   // any firstInstance is allowed', ''),
    ('9 first: zero reported', '        if (commands[i].firstInstance != 0u) violations.push_back(i);', '        if (commands[i].firstInstance != 1u) violations.push_back(i);'),
    ('9 build: firstInstance 0', '    for (uint32_t i = 0; i < count; ++i) commands[i] = {vertexCount, 1u, 0u, i};   // gl_InstanceIndex is i', '    for (uint32_t i = 0; i < count; ++i) commands[i] = {vertexCount, 1u, 0u, 0u};'),
    ('9 build: firstVertex i', '    for (uint32_t i = 0; i < count; ++i) commands[i] = {vertexCount, 1u, 0u, i};   // gl_InstanceIndex is i', '    for (uint32_t i = 0; i < count; ++i) commands[i] = {vertexCount, 1u, i, i};'),
    ('9 build: two instances', '    for (uint32_t i = 0; i < count; ++i) commands[i] = {vertexCount, 1u, 0u, i};   // gl_InstanceIndex is i', '    for (uint32_t i = 0; i < count; ++i) commands[i] = {vertexCount, 2u, 0u, i};'),
    # FRG edition (13 November 2026): one for each rule, or each part of a rule, that had none.
    ('7 limits: first negated', 'features.drawIndirectFirstInstance == VK_TRUE,\n            properties.limits.maxDrawIndirectCount};',
     'features.drawIndirectFirstInstance != VK_TRUE,\n            properties.limits.maxDrawIndirectCount};'),
    ('8 max: before 02718',
     '    if (drawCount > 1u && !limits.multiDrawIndirect)\n        problems.push_back(std::to_string(drawCount) + " draws without the multiDrawIndirect feature" + vuid + "drawCount-02718)");\n    if (drawCount > limits.maxDrawIndirectCount)\n        problems.push_back(std::to_string(drawCount) + " draws, above maxDrawIndirectCount, " +\n                           std::to_string(limits.maxDrawIndirectCount) + vuid + "drawCount-02719)");\n',
     '    if (drawCount > limits.maxDrawIndirectCount)\n        problems.push_back(std::to_string(drawCount) + " draws, above maxDrawIndirectCount, " +\n                           std::to_string(limits.maxDrawIndirectCount) + vuid + "drawCount-02719)");\n    if (drawCount > 1u && !limits.multiDrawIndirect)\n        problems.push_back(std::to_string(drawCount) + " draws without the multiDrawIndirect feature" + vuid + "drawCount-02718)");\n'),
    ('8 all: stop at the first', '        problems.push_back("the buffer was made without VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT" + vuid + "buffer-02709)");',
     '        return {"the buffer was made without VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT" + vuid + "buffer-02709)"};'),
    ('8 correct: stride against 20 always', '    if (drawCount > 1u && (stride % 4u != 0u || stride < commandSize))',
     '    if (drawCount > 1u && (stride % 4u != 0u || stride < sizeof(VkDrawIndexedIndirectCommand)))'),
    ('9 build: one more', '    std::vector<VkDrawIndirectCommand> commands(count);', '    std::vector<VkDrawIndirectCommand> commands(count + 1u);'),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut82-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '82'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
    print(f'{"unchanged":42s} {p}  {f}', flush=True)
for name, a, b in JOBS:
    v, p, f, lines = run(REF.replace(a, b))
    if KEEP:
        (KEEP / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(
            ''.join(l.replace(str(W), '<copy>') + '\n' for l in lines), encoding='utf-8')
    print(f'{name:42s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
