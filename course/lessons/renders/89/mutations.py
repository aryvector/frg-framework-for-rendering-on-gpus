# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 89's mutations: each one change to the reference engine's Lesson 89 code; Test89MeshPipeline.cpp must catch
every one not marked "(passes)", except the two the course's GPU cannot show (its mesh and task limits and features are
the same): "7 support: task from mesh" and "7 support: mesh x from task", which the page calls checked only by reading.
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test89MeshPipeline: 4 + 13 = 17 tests) are compiled once, before the loop, at -O0 as
before (the tests' results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces,
so a mutation recompiles only the piece it changed, then everything is linked and run, one mutation at a time.
ONLY='name|name' runs only those (with "unchanged"); KEEP=file keeps the whole test output of the last run. python3 /home/you/frgtools/mutcheck.py 89 counts the search
strings without running anything.
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash such as a division by 0, a
time-out) and took the tests after it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); the first twenty-seven are
the earlier edition's, renamed. A name ending "(passes)" breaks a rule no test can see on the course's GPU: the page
says "checked only by reading it", and the run shows that the tests pass."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    ('7 support: extension never found', '        if (std::strcmp(e.extensionName, VK_EXT_MESH_SHADER_EXTENSION_NAME) == 0) support.extension = true;', '        (void)e;'),
    ('7 support: task from mesh', '    support.taskShader = features.taskShader == VK_TRUE;', '    support.taskShader = features.meshShader == VK_TRUE;'),
    ('7 support: mesh x from task', '        l.maxMeshWorkGroupCount[k] = properties.maxMeshWorkGroupCount[k];', '        l.maxMeshWorkGroupCount[k] = properties.maxTaskWorkGroupCount[k];'),
    ('7 support: total not read', '    l.maxMeshWorkGroupTotalCount = properties.maxMeshWorkGroupTotalCount;', ''),
    ('7 support: vertices not read', '    l.maxMeshOutputVertices = properties.maxMeshOutputVertices;', ''),
    ('8 stages: vertex beside never', '    if (stages.vertex && (stages.task || stages.mesh))', '    if (false)'),
    ('8 stages: vertex beside mesh only', '    if (stages.vertex && (stages.task || stages.mesh))', '    if (stages.vertex && stages.mesh)'),
    ('8 stages: task counts as mesh', '    if (!stages.mesh && !stages.vertex)', '    if (!stages.mesh && !stages.task && !stages.vertex)'),
    ('8 stages: no mesh never', '    if (!stages.mesh && !stages.vertex)', '    if (false)'),
    ('8 push: task left out', '    if (stages.task) flags |= VK_SHADER_STAGE_TASK_BIT_EXT;', ''),
    ('8 push: vertex added', '    return flags;   // never VERTEX: there is no vertex stage to read it', '    return flags | VK_SHADER_STAGE_VERTEX_BIT;'),
    ('8 push: fragment left out', '    if (stages.fragment) flags |= VK_SHADER_STAGE_FRAGMENT_BIT;', ''),
    ('9 split: no-limits guard', '    if (count[0] == 0u) return {};   // no limits read: no mesh shaders', ''),
    ('9 split: zero not empty', '    if (groups == 0u) return {};', '    if (groups == 0u) return {0u, 1u, 1u};'),
    ('9 split: mesh limits always', '    const uint32_t* count = taskShader ? limits.maxTaskWorkGroupCount : limits.maxMeshWorkGroupCount;', '    const uint32_t* count = limits.maxMeshWorkGroupCount;'),
    ('9 split: columns the limit', '    const uint64_t columns = (uint64_t(groups) + rows - 1u) / rows;   // as few as cover groups in that many rows', '    const uint64_t columns = count[0];'),
    ('9 split: rows not rounded', '    const uint64_t rows = (uint64_t(groups) + count[0] - 1u) / count[0];   // 64 bits: the sum can pass 2^32', '    const uint64_t rows = groups / count[0];'),
    ('9 split: rows in 32 bits', '    const uint64_t rows = (uint64_t(groups) + count[0] - 1u) / count[0];   // 64 bits: the sum can pass 2^32', '    const uint64_t rows = uint32_t(groups + count[0] - 1u) / count[0];'),
    ('9 split: y unchecked', '    if (rows > count[1] || columns * rows > total) return {};', '    if (columns * rows > total) return {};'),
    ('9 split: y limit or equal', '    if (rows > count[1] || columns * rows > total) return {};', '    if (rows >= count[1] || columns * rows > total) return {};'),
    ('9 split: total unchecked', '    if (rows > count[1] || columns * rows > total) return {};', '    if (rows > count[1]) return {};'),
    ('9 split: total or equal', '    if (rows > count[1] || columns * rows > total) return {};', '    if (rows > count[1] || columns * rows >= total) return {};'),
    ('10 m4: mode not checked', '        if (opcode == 331u && words >= 3u && spirv[i + 2u] == 38u) return true;   // OpExecutionModeId LocalSizeId', '        if (opcode == 331u && words >= 3u) return true;'),
    ('10 m4: LocalSize too', '        if (opcode == 331u && words >= 3u && spirv[i + 2u] == 38u) return true;   // OpExecutionModeId LocalSizeId', '        if ((opcode == 331u && words >= 3u && spirv[i + 2u] == 38u) || opcode == 16u) return true;'),
    ('10 m4: no length guard', '        if (opcode == 331u && words >= 3u && spirv[i + 2u] == 38u) return true;   // OpExecutionModeId LocalSizeId', '        if (opcode == 331u && spirv[i + 2u] == 38u) return true;'),
    ('10 m4: zero not stopped', '        if (words == 0u || i + words > spirv.size()) return false;   // malformed: stop rather than loop or overrun', '        if (i + words > spirv.size()) return false;'),
    ('10 m4: overrun not checked', '        if (words == 0u || i + words > spirv.size()) return false;   // malformed: stop rather than loop or overrun', '        if (words == 0u) return false;'),
    # FRG edition (13 November 2026): one for each rule that had none.
    ('7 support: asked without it (passes)', "    if (!support.extension) return support;   // the structures below are the extension's\n", ''),
    ('7 support: features sType left out', '    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT;\n', ''),
    ('8 stages: fragment required', '    if (!stages.mesh && !stages.vertex)', '    if (!stages.fragment)\n        problems.push_back("no fragment shader");\n    if (!stages.mesh && !stages.vertex)'),
    ('9 split: one row on y', '    if (groups <= count[0]) return {groups, 1u, 1u};', '    if (groups <= count[0]) return {1u, groups, 1u};'),
    ('9 split: rows on x', '    return {uint32_t(columns), uint32_t(rows), 1u};', '    return {uint32_t(rows), uint32_t(columns), 1u};'),
    ('10 m4: walk from word 0', '    size_t i = 5u;   // past the header', '    size_t i = 0u;'),
    ('10 m4: length and opcode swapped', '        const uint32_t words = spirv[i] >> 16u, opcode = spirv[i] & 0xFFFFu;', '        const uint32_t words = spirv[i] & 0xFFFFu, opcode = spirv[i] >> 16u;'),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
V = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test89MeshPipeline'):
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
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(V)), ignore_errors=True)   # this run's objects
