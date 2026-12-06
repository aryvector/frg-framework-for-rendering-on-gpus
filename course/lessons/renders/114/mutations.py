# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 114's mutations: each one change to the reference implementation's Lesson 114 code; Test114AccelerationInputs.cpp
must catch every one.
    python3 mutations.py COURSE > mutations.out
A mutation whose name starts with 'header:' changes AlignUp in the reference header RayTracing/AccelerationInputs.hpp.
The tests (TestMain, TestCraft, Test114AccelerationInputs) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation of refimpl.cpp recompiles only the piece it changed, then everything is
linked and run, one mutation at a time. A header mutation gets an include tree of its own, the lesson's tests compiled
again against it, and every piece compiled again with it: refimpl.cpp calls AlignUp too (AsBuild, Lesson 118), and two
different inline bodies of one function in one program would let the linker keep either. The flags are the earlier
runner's (-O0: the tests' results do not depend on the optimisation).
ONLY='name|name' runs only those (with "unchanged"); KEEP=file keeps the whole test output of the last run; python3 /home/you/frgtools/mutcheck.py 114 counts the refimpl.cpp
search strings without running anything (the header's are asserted below).
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count; MISSED when nothing failed; BUILD FAILED when it does not compile. A name
ending "(does not build)" breaks a rule the compiler holds: the run shows BUILD FAILED (here C++ refuses a definition
that differs from the constexpr declaration).
The last three mutations were added for the FRG edition (13 November 2026), one for each rule that had none."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
HDR = (H / 'include' / 'RayTracing' / 'AccelerationInputs.hpp').read_text()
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

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'


def flags(inc):
    return ['-std=c++20', '-O0', '-I', str(inc), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']


FLAGS = flags(W / 'include')
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation of refimpl.cpp touches them
for t in ('TestMain', 'TestCraft', 'Test114AccelerationInputs'):
    o = W / f'{t}.o'
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(o)], cwd=FRG, check=True)
    TESTS.append(str(o))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src, fl=FLAGS, tests=TESTS):
    try:
        objs = fastref.objects(src, fl, cwd=FRG)       # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or ''))
    b = subprocess.run(['g++', *tests, *objs, '-o', str(W / 't'), *LIBS], cwd=FRG, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=FRG, capture_output=True, text=True, env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', []
    if os.environ.get('KEEP'):                        # KEEP=file: the whole test output of the last run, kept
        Path(os.environ['KEEP']).write_text(r.stdout + r.stderr)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s*\d+ of \d+ passing', l)), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]   # a crash is said as one


def run_header(header, name):
    inc = W / ('include_' + re.sub(r'[^A-Za-z0-9]+', '_', name))   # a tree of its own: its flags, its fastref objects
    shutil.copytree(W / 'include', inc)
    (inc / 'RayTracing' / 'AccelerationInputs.hpp').write_text(header)
    fl = flags(inc)
    o = W / f'{inc.name}_T114.o'
    b = subprocess.run(['g++', *fl, '-c', 'tests/Test114AccelerationInputs.cpp', '-o', str(o)], cwd=FRG,
                       capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    return run(REF, fl, [TESTS[0], TESTS[1], str(o)])


def verdict(p, f):
    if p == 'BUILD FAILED': return 'BUILD FAILED'
    if p.startswith('TIMED OUT'): return p
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len([x for x in f if x.startswith('FAILED')]) == int(m.group(2))
    if not whole: return 'CRASHED'
    return 'CAUGHT' if f else 'MISSED'


p, f = run(REF)
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')   # 'a|b': run only these, for a quick check
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run_header(HDR.replace(a, b), name) if name.startswith('header:') else run(REF.replace(a, b))
    v = verdict(p, f)
    shown = p.split(".")[0] if v in ('CAUGHT', 'MISSED', 'CRASHED') else ''
    print(f'{name:40s} {v} {shown}  {f}', flush=True)
shutil.rmtree(W)
