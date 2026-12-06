# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 91's mutations: each one change to the reference implementation's Lesson 91 code; Test91Meshlets.cpp must
catch every one not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test91Meshlets: 4 + 18 = 22 tests) are compiled once, before the loop, at -O0 as before
(the tests' results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces, so a
mutation recompiles only the piece it changed, then everything is linked and run, one mutation at a time.
ONLY='name|name' runs only those (with "unchanged"); KEEP=file keeps the whole test output of the last run in file;
DRYRUN=1 only counts the search strings
(python3 /home/you/frgtools/mutcheck.py 91 does the same without running anything).
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash, a time-out) and took the
tests after it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); twenty-three are the earlier
edition's, renamed. A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only
by reading it", and the run shows that the tests pass."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
V = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test91Meshlets'):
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
        Path(os.environ['KEEP']).write_text(r.stdout + r.stderr + f'\n(exit code {r.returncode})\n')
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
