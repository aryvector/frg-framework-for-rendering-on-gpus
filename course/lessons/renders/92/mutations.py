# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 92's mutations: each one change to the reference implementation's Lesson 92 code; Test92MeshletStats.cpp must
catch every one.
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test92MeshletStats: 4 + 8 = 12 tests) are compiled once, before the loop, at -O0 as
before (the tests' results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces,
so a mutation recompiles only the piece it changed, then everything is linked and run, one mutation at a time.
ONLY='name|name' runs only those (with "unchanged"); KEEP=file keeps the whole
test output of the last run (with ONLY, that mutation's); DRYRUN=1 only counts the search strings
(python3 /home/you/frgtools/mutcheck.py 92 does the same without running anything).
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash, a time-out) and took the
tests after it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); eighteen are the earlier
edition's, renamed. "8 counts: no thread guard" divides by 0 in the last test, the test of zeros: expected CRASHED."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
V = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test92MeshletStats'):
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
    if os.environ.get('KEEP'):                        # KEEP=file: the whole test output of the last run, kept
        Path(os.environ['KEEP']).write_text(r.stdout + r.stderr)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if 'passing' in l), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith('FAILED')]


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
