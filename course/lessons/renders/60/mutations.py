# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 60's mutations: each one change to the reference engine's Lesson 60 code (refimpl.cpp), a mistake against one
of the page's rules, named with the part of the lesson whose rule it breaks (plan: Step 8, create: Step 9, reset:
Step 10). Test60Pools.cpp must catch every one, except those marked (passes): the ones the page says no test can see
("checked only by reading").
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357)
and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 60 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt, to read what the tests (and the layer, through them) said.
Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
Moved to Windows on 8 December 2026, the list of mutations unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
M = [
    ('plan: two threads not reported', '            if (plan[i].thread != plan[j].thread)\n                out.push_back', '            if (false)\n                out.push_back'),
    ('plan: two frames not reported', '            else if (plan[i].frame != plan[j].frame)', '            else if (false)'),
    ('plan: neighbours only', 'for (size_t j = i + 1; j < plan.size(); ++j) {', 'for (size_t j = i + 1; j < plan.size() && j == i + 1; ++j) {'),
    ('plan: one thread, one slot reported', '            else if (plan[i].frame != plan[j].frame)', '            else'),
    ('create: a pool for each thread only', '    pools.reserve(set.Count());\n    for (uint32_t i = 0; i < set.Count(); ++i) {', '    pools.reserve(set.Count());\n    for (uint32_t i = 0; i < set.Threads(); ++i) {'),
    ('create: not transient (passes)', '.SetQueueFamily(queueFamily).SetTransient(true).SetResettable(false)', '.SetQueueFamily(queueFamily).SetResettable(false)'),
    ('create: family ignored (passes)', '.SetQueueFamily(queueFamily).SetTransient(true).SetResettable(false)', '.SetTransient(true).SetResettable(false)'),
    ('create: pools left resettable', '.SetTransient(true).SetResettable(false).Build(device);', '.SetTransient(true).Build(device);'),
    ('reset: nothing reset', '        if (auto reset = pools[set.IndexFor(thread, frame)].Reset(); !reset) return reset;', '        (void)thread;'),
    ('reset: both frames reset', '    for (uint32_t thread = 0; thread < set.Threads(); ++thread)\n        if (auto reset', '    for (uint32_t thread = 0; thread < set.Threads(); ++thread)\n        for (uint32_t f = 0; f < set.Frames(); ++f) (void)pools[set.IndexFor(thread, f)].Reset();\n    for (uint32_t thread = 0; thread < set.Threads(); ++thread)\n        if (auto reset'),
    ('reset: thread 0 only', '    for (uint32_t thread = 0; thread < set.Threads(); ++thread)\n        if (auto reset', '    for (uint32_t thread = 0; thread < 1u; ++thread)\n        if (auto reset'),
    ('reset: no size check', '    if (pools.size() != set.Count())\n        return Error(ErrorCode::InvalidArgument, std::to_string(pools.size()) + " pools', '    if (false)\n        return Error(ErrorCode::InvalidArgument, std::to_string(pools.size()) + " pools'),
    # ---- added for the FRG edition (13 November 2026): one for each rule that had none
    ('plan: pools not compared', '            if (plan[i].pool != plan[j].pool) continue;\n', ''),
    ('plan: both rules for one pair (passes)', '            else if (plan[i].frame != plan[j].frame)', '            if (plan[i].frame != plan[j].frame)'),
    ('create: a failure skipped (passes)', '        if (!pool) return pool.GetError();\n        pools.push_back(std::move(pool).Value());', '        if (!pool) continue;\n        pools.push_back(std::move(pool).Value());'),
    ('reset: a failure skipped (passes)', '        if (auto reset = pools[set.IndexFor(thread, frame)].Reset(); !reset) return reset;', '        if (auto reset = pools[set.IndexFor(thread, frame)].Reset(); !reset) continue;'),
]
for name, a, b in M: assert REF.count(a) == 1, (name, REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut60-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '60'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
JOBS = [(name, a, b) for i, (name, a, b) in enumerate(M) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(REF)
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
