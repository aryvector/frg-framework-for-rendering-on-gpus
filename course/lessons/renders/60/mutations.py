# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 60's mutations: each one change to the reference engine's Lesson 60 code; Test60Pools.cpp must catch every one
not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test60Pools) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run,
one mutation at a time. The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation).
ONLY='name|name' runs only those (with "unchanged"); KEEP=dir keeps each run's whole test output in dir; DRYRUN=1 only counts the search strings
(python3 /home/you/frgtools/mutcheck.py 60 does the same without running anything).
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash) and took the tests after
it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
A name ending "(passes)" breaks a rule no test of this lesson can see on the course's machine: the page says "checked
only by reading it", and the run shows that the tests pass. The last four were added for the FRG edition
(13 November 2026), one for each rule that had none."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test60Pools'):
    o = W / f'{t}.o'
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(o)], cwd=FRG, check=True)
    TESTS.append(str(o))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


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
    if os.environ.get('KEEP'):                        # KEEP=dir: each run's whole test output, one file per mutation
        k = Path(os.environ['KEEP']); k.mkdir(parents=True, exist_ok=True)
        (k / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(r.stdout + r.stderr)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s*\d+ of \d+ passing', l)), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith('FAILED')]


def verdict(p, f):
    if p == 'BUILD FAILED': return 'BUILD FAILED'
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2))
    if not whole: return 'CRASHED'
    return 'CAUGHT' if f else 'MISSED'


p, f = run(REF)
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')   # 'a|b': run only these, for a quick check
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b), name)
    v = verdict(p, f)
    print(f'{name:40s} {v} {p.split(".")[0] if v != "BUILD FAILED" else ""}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(FRG)), ignore_errors=True)   # this run's objects
