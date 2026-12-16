# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 91's mutations: each one change to the reference engine's Lesson 91 code (refimpl.cpp), a mistake against one
rule of Steps 7 to 9. Test91Meshlets.cpp must catch every one not marked "(passes)"; the page says "checked only by
reading" for that one.
    python mutations.py <your course folder> <reference folder> > mutations.out   (TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3, and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the test that needs a GPU.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 91 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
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
Each name starts with the build step whose rule it breaks."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path(sys.argv[2])
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
M = [
    # Step 7: BuildMeshlets
    ('7 build: 256 allowed past', '    if (maxVertices < 3u || maxVertices > 256u || maxTriangles == 0u) return build;   // a triangle needs 3; an index is a byte', '    if (maxVertices < 3u || maxTriangles == 0u) return build;'),
    ('7 build: under 3 allowed', '    if (maxVertices < 3u || maxVertices > 256u || maxTriangles == 0u) return build;   // a triangle needs 3; an index is a byte', '    if (maxVertices == 0u || maxVertices > 256u || maxTriangles == 0u) return build;'),
    ('7 build: offset in bytes', '            current = Meshlet{uint32_t(build.vertices.size()), 0u, uint32_t(build.triangles.size() / 3u), 0u};', '            current = Meshlet{uint32_t(build.vertices.size()), 0u, uint32_t(build.triangles.size()), 0u};'),
    ('7 build: map kept', '            local.clear();                       // the map belongs to one meshlet', ''),
    ('7 build: vertex limit ignored', '        if (current.vertexCount + fresh > maxVertices || current.triangleCount + 1u > maxTriangles)', '        if (current.triangleCount + 1u > maxTriangles)'),
    ('7 build: triangle limit off by one', '        if (current.vertexCount + fresh > maxVertices || current.triangleCount + 1u > maxTriangles)', '        if (current.vertexCount + fresh > maxVertices || current.triangleCount > maxTriangles)'),
    ('7 build: repeat counted twice', '            for (int j = 0; j < k; ++j) held = held || indices[t + j] == indices[t + k];', ''),
    ('7 build: shared not looked up', '            if (found != local.end())\n                index = found->second;\n            else', '            if (false)\n                index = found->second;\n            else'),
    ('7 build: last not closed', '    if (current.triangleCount > 0u) build.meshlets.push_back(current);\n    return build;', '    return build;'),
    ('7 build: triangles walked last first', '    for (size_t t = 0; t + 2 < indices.size(); t += 3)\n    {\n        uint32_t fresh', '    for (size_t r = indices.size() / 3u; r-- > 0u;)\n    {\n        const size_t t = r * 3u;\n        uint32_t fresh'),
    ('7 build: local indices from 1', '                index = current.vertexCount++;', '                index = ++current.vertexCount;'),
    ('7 build: corner number for local index', '            build.triangles.push_back(uint8_t(index));', '            build.triangles.push_back(uint8_t(k));'),
    # Step 8: ValidateMeshlets
    ('8 validate: vertex limit', '        if (m.vertexCount > maxVertices)', '        if (false)'),
    ('8 validate: triangle limit', '        if (m.triangleCount > maxTriangles)', '        if (false)'),
    ('8 validate: local index', '                if (index >= m.vertexCount)\n                {', '                if (false)\n                {'),
    ('8 validate: mesh vertex', '                if (vertex >= vertexCount)', '                if (false)'),
    ('8 validate: ranges unchecked', '        if (verticesPast || trianglesPast) continue;   // nothing of it can be read', '        (void)verticesPast; (void)trianglesPast;'),
    ('8 validate: count', '    if (back.size() != indices.size())', '    if (false)'),
    ('8 validate: order', '            if (back[k] != indices[k])', '            if (false)'),
    ('8 validate: only the first line kept', '    return problems;\n}\n\nNormalCone ComputeCone', '    if (problems.size() > 1u) problems.resize(1u);\n    return problems;\n}\n\nNormalCone ComputeCone'),
    ('8 validate: triangle numbered in the build', '", triangle " + std::to_string(t) + ": local index "', '", triangle " + std::to_string(m.triangleOffset + t) + ": local index "'),
    ('8 validate: vertex range without its count', 'const bool verticesPast = uint64_t(m.vertexOffset) + m.vertexCount > build.vertices.size();', 'const bool verticesPast = uint64_t(m.vertexOffset) > build.vertices.size();'),
    ('8 validate: triangle range against bytes', 'const bool trianglesPast = (uint64_t(m.triangleOffset) + m.triangleCount) * 3u > build.triangles.size();', 'const bool trianglesPast = uint64_t(m.triangleOffset) + m.triangleCount > build.triangles.size();'),
    ('8 validate: no entry for a bad local index (passes)', '                    back.push_back(~0u);\n', ''),
    ('8 validate: a right build reports its last index', '            if (back[k] != indices[k])', '            if (back[k] != indices[k] || k + 1u == back.size())'),
    # Step 9: ComputeCone and ConeCulled
    ('9 cone: sine past 90', '    cone.cutoff = smallest > 0.0f ? std::sqrt(1.0f - smallest * smallest) : 1.0f;', '    cone.cutoff = std::sqrt(std::max(0.0f, 1.0f - smallest * smallest));'),
    ('9 cone: cosine as cutoff', '    cone.cutoff = smallest > 0.0f ? std::sqrt(1.0f - smallest * smallest) : 1.0f;', '    cone.cutoff = smallest > 0.0f ? smallest : 1.0f;'),
    ('9 cone: smallest from the largest float', '    float smallest = 1.0f;   // the cosine of the half-angle; from 1, never past it, so the root below is of 0 or more', '    float smallest = 3.4e38f;'),
    ('9 cone: no-axis guard', '    if (normals.empty() || length < 1e-6f) return cone;   // no axis: nothing to test against', '    if (normals.empty()) return cone;'),
    ('9 cone: largest not smallest', '        smallest = std::min(smallest, cone.axis[0] * n[0] + cone.axis[1] * n[1] + cone.axis[2] * n[2]);', '        smallest = std::max(-1.0f, cone.axis[0] * n[0] + cone.axis[1] * n[1] + cone.axis[2] * n[2]);'),
    ('9 culled: or equal', '    return cone.axis[0] * viewDir[0] + cone.axis[1] * viewDir[1] + cone.axis[2] * viewDir[2] > cone.cutoff;   // edge-on kept', '    return cone.axis[0] * viewDir[0] + cone.axis[1] * viewDir[1] + cone.axis[2] * viewDir[2] >= cone.cutoff;'),
    ('9 culled: sign', '    return cone.axis[0] * viewDir[0] + cone.axis[1] * viewDir[1] + cone.axis[2] * viewDir[2] > cone.cutoff;   // edge-on kept', '    return -(cone.axis[0] * viewDir[0] + cone.axis[1] * viewDir[1] + cone.axis[2] * viewDir[2]) > cone.cutoff;'),
    ('9 cone: axis not normalised', '    cone.axis = {sum[0] / length, sum[1] / length, sum[2] / length};', '    cone.axis = {sum[0], sum[1], sum[2]};'),
]

for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut91-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '91'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
