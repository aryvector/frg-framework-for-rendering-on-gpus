# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 114's mutations: each one change to the reference engine's Lesson 114 code, a mistake against one rule of
Steps 8 to 10. Test114AccelerationInputs.cpp must catch every one.
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3, and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the one test that needs a GPU, with validation layer 1.4.357 and the
tests' messenger, which returns VK_TRUE: the layer stops each call it reports.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 114 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. A mutation whose name starts with 'header:' changes
AlignUp in the reference header RayTracing/AccelerationInputs.hpp instead, for that run only: the tests and
refimpl.cpp, which calls AlignUp too, are compiled with the same header. TestEngine.bat builds every file again on
each run. A run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is
reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt. BASE='FAILED   name|...' gives the unchanged run's failures
to a part that does not run it.
Each search string must occur exactly once in refimpl.cpp (a header mutation's, in the header).
A mutation is CAUGHT when a test fails or crashes that the unchanged run passed, or the whole run crashes; MISSED when
its failures are only the unchanged run's, or none; WAITS (a function is still to write), NOT BUILT (the mutation
does not compile: "header: AlignUp not constexpr (does not build)" breaks a rule the compiler holds, a definition
that differs from the constexpr declaration), NO COUNT (no summary line: nothing to count).
The last three mutations were added for the FRG edition (13 November 2026), one for each rule that had none.
Moved to Windows on 17 December 2026, the list of 38 mutations unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
HDR = (H / 'include' / 'RayTracing' / 'AccelerationInputs.hpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
M = [
    ('maxVertex: the count', '    t.maxVertex = mesh.vertexCount == 0u ? 0u : mesh.vertexCount - 1u;', '    t.maxVertex = mesh.vertexCount;'),
    ('maxVertex: no vertices wraps', '    t.maxVertex = mesh.vertexCount == 0u ? 0u : mesh.vertexCount - 1u;', '    t.maxVertex = mesh.vertexCount - 1u;'),
    ('primitiveCount: the index count', '    g.range.primitiveCount = mesh.indexCount / 3u;', '    g.range.primitiveCount = mesh.indexCount;'),
    ('opaque: never', '    g.geometry.flags = mesh.opaque ? VkGeometryFlagsKHR(VK_GEOMETRY_OPAQUE_BIT_KHR) : VkGeometryFlagsKHR(0u);', '    g.geometry.flags = 0u;'),
    ('opaque: always', '    g.geometry.flags = mesh.opaque ? VkGeometryFlagsKHR(VK_GEOMETRY_OPAQUE_BIT_KHR) : VkGeometryFlagsKHR(0u);', '    g.geometry.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;'),
    ('geometry: no sType', '    g.geometry.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;\n    g.geometry.geometryType', '    g.geometry.geometryType'),
    ('triangles: no sType', '    t.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;\n    t.vertexFormat', '    t.vertexFormat'),
    ('triangles: format fixed', '    t.vertexFormat = mesh.vertexFormat;', '    t.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;'),
    ('triangles: stride fixed', '    t.vertexStride = mesh.vertexStride;', '    t.vertexStride = 12u;'),
    ('triangles: index type fixed', '    t.indexType = mesh.indexType;', '    t.indexType = VK_INDEX_TYPE_UINT32;'),
    ('triangles: addresses swapped', '    t.vertexData.deviceAddress = mesh.vertexAddress;', '    t.vertexData.deviceAddress = mesh.indexAddress;'),
    ('validate: no-vertex rule lost', '    if (mesh.vertexCount == 0u) problems.push_back("the mesh has no vertices");\n', ''),
    ('validate: remainder 1 only', '    if (mesh.indexCount % 3u != 0u)', '    if (mesh.indexCount % 3u == 1u)'),
    ('validate: stride for every format', '    if (mesh.vertexFormat == VK_FORMAT_R32G32B32_SFLOAT && mesh.vertexStride < 12u)', '    if (mesh.vertexStride < 12u)'),
    ('validate: stride <=', '    if (mesh.vertexFormat == VK_FORMAT_R32G32B32_SFLOAT && mesh.vertexStride < 12u)', '    if (mesh.vertexFormat == VK_FORMAT_R32G32B32_SFLOAT && mesh.vertexStride <= 12u)'),
    ('validate: vertex address unchecked', '    if (mesh.vertexAddress == 0u) problems.push_back("the vertex address is zero");\n', ''),
    ('validate: one address message', '    if (mesh.vertexAddress == 0u) problems.push_back("the vertex address is zero");\n    if (mesh.indexAddress == 0u) problems.push_back("the index address is zero");', '    if (mesh.vertexAddress == 0u || mesh.indexAddress == 0u) problems.push_back("a buffer address is zero");'),
    ('validate: index type unchecked', '    if (mesh.indexType != VK_INDEX_TYPE_UINT16 && mesh.indexType != VK_INDEX_TYPE_UINT32)\n        problems.push_back("the index type is neither VK_INDEX_TYPE_UINT16 nor VK_INDEX_TYPE_UINT32");\n', ''),
    ('validate: 16-bit refused', '    if (mesh.indexType != VK_INDEX_TYPE_UINT16 && mesh.indexType != VK_INDEX_TYPE_UINT32)', '    if (mesh.indexType != VK_INDEX_TYPE_UINT32)'),
    ('validate: first problem only', '    if (mesh.indexCount % 3u != 0u)', '    if (problems.empty() && mesh.indexCount % 3u != 0u)'),
    ('transform: twelve copied', '        for (int c = 0; c < 4; ++c) t.matrix[r][c] = columnMajor[c * 4 + r];   // row r, column c', '        for (int c = 0; c < 4; ++c) t.matrix[r][c] = columnMajor[r * 4 + c];   // row r, column c'),
    ('transform: translation lost', '        for (int c = 0; c < 4; ++c) t.matrix[r][c] = columnMajor[c * 4 + r];   // row r, column c', '        for (int c = 0; c < 3; ++c) t.matrix[r][c] = columnMajor[c * 4 + r];   // row r, column c'),
    ('instance: index > 2^24', '    if (desc.blas == 0u || desc.customIndex >= (1u << 24) ||', '    if (desc.blas == 0u || desc.customIndex > (1u << 24) ||'),
    ('instance: offset unchecked', ' || desc.sbtOffset >= (1u << 24) ||', ' ||'),
    ('instance: flags unchecked', ' || desc.flags > 0xFFu)', ')'),
    ('instance: no BLAS accepted', '    if (desc.blas == 0u || desc.customIndex', '    if (desc.customIndex'),
    ('instance: transform raw', '    i.transform = ToTransformMatrix(desc.transform);\n', ''),
    ('instance: mask lost', '    i.mask = desc.mask;\n', ''),
    ('instance: offset lost', '    i.instanceShaderBindingTableRecordOffset = desc.sbtOffset;\n', ''),
    ('instance: flags lost', '    i.flags = desc.flags;\n', ''),
    ('instance: index lost', '    i.instanceCustomIndex = desc.customIndex;\n', ''),
    ('instance: no reference', '    i.accelerationStructureReference = desc.blas;\n', ''),
    ('header: AlignUp rounds down', '    return (value + alignment - 1u) & ~(alignment - 1u);', '    return value & ~(alignment - 1u);'),
    ('header: AlignUp one too far', '    return (value + alignment - 1u) & ~(alignment - 1u);', '    return (value + alignment) & ~(alignment - 1u);'),
    ('header: AlignUp 32-bit mask', '    return (value + alignment - 1u) & ~(alignment - 1u);', '    return (value + alignment - 1u) & ~uint32_t(alignment - 1u);'),
    ('triangles: stray transform address', '    t.indexData.deviceAddress = mesh.indexAddress;\n', '    t.indexData.deviceAddress = mesh.indexAddress;\n    t.transformData.deviceAddress = mesh.vertexAddress;\n'),
    ('range: firstVertex 1', '    g.range.primitiveCount = mesh.indexCount / 3u;', '    g.range.primitiveCount = mesh.indexCount / 3u;\n    g.range.firstVertex = 1u;'),
    ('header: AlignUp not constexpr (does not build)', 'constexpr VkDeviceSize AlignUp(VkDeviceSize value, VkDeviceSize alignment) noexcept\n{', 'VkDeviceSize AlignUp(VkDeviceSize value, VkDeviceSize alignment) noexcept\n{'),
]

for name, a, b in M: assert (HDR if name.startswith('header:') else REF).count(a) == 1, name
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp and the header: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut114-'))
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


def run(ref, hdr=None):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    (W / 'frg' / 'include' / 'RayTracing' / 'AccelerationInputs.hpp').write_text(hdr or HDR, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '114'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
    print(f'{"unchanged":40s} {p}  {f}', flush=True)
for name, a, b in JOBS:
    v, p, f, lines = run(REF, HDR.replace(a, b)) if name.startswith('header:') else run(REF.replace(a, b))
    if KEEP:
        (KEEP / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(
            ''.join(l.replace(str(W), '<copy>') + '\n' for l in lines), encoding='utf-8')
    print(f'{name:40s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
