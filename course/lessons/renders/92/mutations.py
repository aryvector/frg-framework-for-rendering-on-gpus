# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 92's mutations: each one change to the reference engine's Lesson 92 code (refimpl.cpp), a mistake against one
rule of Steps 8 and 9. Test92MeshletStats.cpp must catch every one.
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3, and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the test that needs a GPU.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 92 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt. BASE='FAILED   name|...' gives the unchanged run's failures
to a part that does not run it.
Each search string must occur exactly once in refimpl.cpp.
A mutation is CAUGHT when a test fails or crashes that the unchanged run passed, or the whole run crashes; MISSED when
its failures are only the unchanged run's, or none; WAITS (a function is still to write), NOT BUILT (the mutation itself
is wrong), NO COUNT (no summary line: nothing to count). Under each crash, the run's lines that name it.
Each name starts with the build step whose rule it breaks. "8 counts: no thread guard" divides by 0 in the last test,
the test of zeros. Moved to Windows on 16 December 2026, the list of mutations unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
DUP = '    if (stats.uniqueVertices > 0u) stats.duplication = float(stats.emittedVertices) / float(stats.uniqueVertices);'
M = [
    # Step 8: the counts
    ('8 counts: stored copies as unique', '    stats.uniqueVertices = uint32_t(std::set<uint32_t>(build.vertices.begin(), build.vertices.end()).size());', '    stats.uniqueVertices = uint32_t(build.vertices.size());'),
    ('8 counts: unique as the largest + 1', '    stats.uniqueVertices = uint32_t(std::set<uint32_t>(build.vertices.begin(), build.vertices.end()).size());', '    stats.uniqueVertices = build.vertices.empty() ? 0u : *std::max_element(build.vertices.begin(), build.vertices.end());'),
    ('8 counts: emitted as unique', '        stats.emittedVertices += m.vertexCount;', ''),
    ('8 counts: triangles not summed', '        stats.triangles += m.triangleCount;', '        stats.triangles = m.triangleCount;'),
    ('8 counts: meshlets off by one', '    stats.meshlets = uint32_t(build.meshlets.size());', '    stats.meshlets = uint32_t(build.meshlets.size()) - 1u;'),
    ('8 counts: lanes rounded down', '            lanes += (uint64_t(m.vertexCount) + threadsPerGroup - 1u) / threadsPerGroup * threadsPerGroup;   // 64 bits', '            lanes += uint64_t(m.vertexCount / threadsPerGroup) * threadsPerGroup;'),
    ('8 counts: lanes as vertices', '            lanes += (uint64_t(m.vertexCount) + threadsPerGroup - 1u) / threadsPerGroup * threadsPerGroup;   // 64 bits', '            lanes += m.vertexCount;'),
    ('8 counts: lanes over the whole build', '        if (threadsPerGroup > 0u)   // ceil(n / t) passes, every one of them t lanes\n            lanes += (uint64_t(m.vertexCount) + threadsPerGroup - 1u) / threadsPerGroup * threadsPerGroup;   // 64 bits\n    }', '        lanes += m.vertexCount;\n    }\n    if (threadsPerGroup > 0u) lanes = (lanes + threadsPerGroup - 1u) / threadsPerGroup * threadsPerGroup;'),
    ('8 counts: lanes in 32 bits', '            lanes += (uint64_t(m.vertexCount) + threadsPerGroup - 1u) / threadsPerGroup * threadsPerGroup;   // 64 bits', '            lanes += uint64_t((m.vertexCount + threadsPerGroup - 1u) / threadsPerGroup) * threadsPerGroup;'),
    ('8 counts: meshlets as triangles', '    if (stats.uniqueVertices > 0u) stats.duplication', '    stats.meshlets = stats.triangles;\n    if (stats.uniqueVertices > 0u) stats.duplication'),
    ('8 counts: no thread guard', '        if (threadsPerGroup > 0u)   // ceil(n / t) passes, every one of them t lanes', '        if (true)'),
    ('8 counts: empty not returned early', '    if (stats.meshlets == 0u) return stats;   // an empty build: every field 0', ''),
    # Step 9: the ratios
    ('9 ratios: duplication inverted', '    if (stats.uniqueVertices > 0u) stats.duplication = float(stats.emittedVertices) / float(stats.uniqueVertices);', '    if (stats.emittedVertices > 0u) stats.duplication = float(stats.uniqueVertices) / float(stats.emittedVertices);'),
    ('9 ratios: duplication unguarded', '    if (stats.uniqueVertices > 0u) stats.duplication = float(stats.emittedVertices) / float(stats.uniqueVertices);', '    stats.duplication = float(stats.emittedVertices) / float(stats.uniqueVertices);'),
    ('9 ratios: fill unguarded', '    if (maxTriangles > 0u) stats.triangleFill = float(stats.triangles) / (float(stats.meshlets) * float(maxTriangles));', '    stats.triangleFill = float(stats.triangles) / (float(stats.meshlets) * float(maxTriangles));'),
    ('9 ratios: fill over one meshlet', '    if (maxTriangles > 0u) stats.triangleFill = float(stats.triangles) / (float(stats.meshlets) * float(maxTriangles));', '    if (maxTriangles > 0u) stats.triangleFill = float(stats.triangles) / float(maxTriangles);'),
    ('9 ratios: lane use unguarded', '    if (lanes > 0u) stats.vertexLaneUse = float(stats.emittedVertices) / float(lanes);', '    stats.vertexLaneUse = float(stats.emittedVertices) / float(lanes);'),
    ('9 ratios: lane use of unique', '    if (lanes > 0u) stats.vertexLaneUse = float(stats.emittedVertices) / float(lanes);', '    if (lanes > 0u) stats.vertexLaneUse = float(stats.uniqueVertices) / float(lanes);'),
    ('9 ratios: duplication in whole numbers', DUP, '    if (stats.uniqueVertices > 0u) stats.duplication = float(stats.emittedVertices / stats.uniqueVertices);'),
    ('9 ratios: duplication guarded on meshlets', DUP, '    if (stats.meshlets > 0u) stats.duplication = float(stats.emittedVertices) / float(stats.uniqueVertices);'),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut92-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '92'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
