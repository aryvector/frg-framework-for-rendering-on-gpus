# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 89's mutations: each one change to the reference engine's Lesson 89 code (refimpl.cpp), a mistake against one
rule of Steps 7 to 10. Test89MeshPipeline.cpp must catch every one, except those marked (passes) and the two the
course's GPU cannot show, as its mesh and task limits and features are the same: "7 support: task from mesh" and
"7 support: mesh x from task". The page calls those "checked only by reading".
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3, and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the tests that need a GPU.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 89 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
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
Each name starts with the build step whose rule it breaks. Moved to Windows on 15 December 2026, the list of mutations
unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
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
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut89-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '89'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
