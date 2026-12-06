# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 88's mutations: each one change to the reference engine's Lesson 88 code; Test88Scene.cpp must catch every one.
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test88Scene: 4 + 16 = 20 tests) are compiled once, before the loop, at -O0 as before
(the tests' results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces, so a
mutation recompiles only the piece it changed, then everything is linked and run, one mutation at a time.
ONLY='name|name' runs only those (with "unchanged"); KEEP=file keeps the whole test output of the last run in file.
python3 /home/you/frgtools/mutcheck.py 88 counts the search
strings without running anything.
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash such as a division by 0, a
time-out) and took the tests after it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); the first twenty-three are
the earlier edition's, renamed ("8 records: no zero guard" of the earlier edition, which returned 1 for a size of 0, is
now "8 records: 1 for size 0"; the new "8 records: no zero guard" removes the check, and divides by 0)."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    ('7 layout: vec3 aligned to 4', '    case GlslType::Vec3: size = 12u; alignment = 16u; return;   // 12 bytes, aligned as a vec4', '    case GlslType::Vec3: size = 12u; alignment = 4u; return;'),
    ('7 layout: vec3 16 bytes', '    case GlslType::Vec3: size = 12u; alignment = 16u; return;   // 12 bytes, aligned as a vec4', '    case GlslType::Vec3: size = 16u; alignment = 16u; return;'),
    ('7 layout: vec2 aligned to 4', '    case GlslType::Vec2: size = 8u; alignment = 8u; return;', '    case GlslType::Vec2: size = 8u; alignment = 4u; return;'),
    ('7 layout: mat4 aligned to 4', '    case GlslType::Mat4: size = 64u; alignment = 16u; return;   // four vec4 columns', '    case GlslType::Mat4: size = 64u; alignment = 4u; return;'),
    ('7 layout: scalars 8', '    case GlslType::Float: case GlslType::Int: case GlslType::Uint: size = 4u; alignment = 4u; return;', '    case GlslType::Float: case GlslType::Int: case GlslType::Uint: size = 8u; alignment = 4u; return;'),
    ('7 layout: std140 ignored', "    layout.alignment = rules == BlockRules::Std140 ? 16u : 4u;   // std140 rounds a struct up to a vec4's alignment", '    layout.alignment = 4u;'),
    ('7 layout: std140 always', "    layout.alignment = rules == BlockRules::Std140 ? 16u : 4u;   // std140 rounds a struct up to a vec4's alignment", '    layout.alignment = 16u;'),
    ('7 layout: offsets not aligned', '        offset = RoundUp(offset, alignment);\n        layout.members', '        layout.members'),
    ('7 layout: size not rounded', '    layout.size = RoundUp(offset, layout.alignment);   // the stride of an array of the struct', '    layout.size = offset;'),
    ('7 layout: alignment not raised', '        if (alignment > layout.alignment) layout.alignment = alignment;', ''),
    ('8 records: rounded up', '    return layout.size == 0u ? 0u : bufferBytes / ArrayStride(layout);   // whole records only', '    return layout.size == 0u ? 0u : (bufferBytes + ArrayStride(layout) - 1u) / ArrayStride(layout);'),
    ('8 records: 1 for size 0', '    return layout.size == 0u ? 0u : bufferBytes / ArrayStride(layout);   // whole records only', '    return layout.size == 0u ? 1u : bufferBytes / ArrayStride(layout);'),
    ('9 compare: count never', '    if (cppOffsets.size() != glsl.members.size())\n        problems.push_back("C++ has "', '    if (false)\n        problems.push_back("C++ has "'),
    ('9 compare: offsets never', '        if (cppOffsets[k] != glsl.members[k].offset)', '        if (false)'),
    ('9 compare: size never', '    if (cppSize != glsl.size)\n    {', '    if (false)\n    {'),
    ('9 compare: off as size', '                           ": " + first + "element 1 from " + std::to_string(off) +', '                           ": " + first + "element 1 from " + std::to_string(glsl.size) +'),
    ('9 compare: names swapped', '            problems.push_back("member " + std::to_string(k) + ": C++ puts it at " + std::to_string(cppOffsets[k]) +\n                               ", the shader at " + std::to_string(glsl.members[k].offset));', '            problems.push_back("member " + std::to_string(k) + ": C++ puts it at " + std::to_string(glsl.members[k].offset) +\n                               ", the shader at " + std::to_string(cppOffsets[k]));'),
    ('9 compare: stops at first', '    for (size_t k = 0; k < cppOffsets.size() && k < glsl.members.size(); ++k)', '    for (size_t k = 0; k < 1u && k < cppOffsets.size() && k < glsl.members.size(); ++k)'),
    ('7 layout: vec4 aligned to 4', '    case GlslType::Vec4: size = 16u; alignment = 16u; return;', '    case GlslType::Vec4: size = 16u; alignment = 4u; return;'),
    ('7 layout: vec4 12 bytes', '    case GlslType::Vec4: size = 16u; alignment = 16u; return;', '    case GlslType::Vec4: size = 12u; alignment = 16u; return;'),
    ('7 layout: std430 starts at 1', "    layout.alignment = rules == BlockRules::Std140 ? 16u : 4u;   // std140 rounds a struct up to a vec4's alignment", '    layout.alignment = rules == BlockRules::Std140 ? 16u : 1u;'),
    ('7 layout: members not kept', '        layout.members.push_back({offset, size, alignment});', ''),
    ('9 compare: element 0 always right', '        const std::string first = problems.empty() ? "element 0 is read right, " : "";', '        const std::string first = "element 0 is read right, ";'),
    # FRG edition (13 November 2026): one for each rule that had none.
    ('8 records: by the members\' end', '    return layout.size == 0u ? 0u : bufferBytes / ArrayStride(layout);   // whole records only', '    return layout.size == 0u ? 0u : bufferBytes / (layout.members.back().offset + layout.members.back().size);'),
    ('8 records: no zero guard', '    return layout.size == 0u ? 0u : bufferBytes / ArrayStride(layout);   // whole records only', '    return bufferBytes / ArrayStride(layout);'),
    ('9 compare: difference one way', '        const uint32_t off = cppSize > glsl.size ? cppSize - glsl.size : glsl.size - cppSize;', '        const uint32_t off = glsl.size - cppSize;'),
    ('9 compare: size only when alone', '    if (cppSize != glsl.size)\n    {', '    if (cppSize != glsl.size && problems.empty())\n    {'),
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
for t in ('TestMain', 'TestCraft', 'Test88Scene'):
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
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(V)), ignore_errors=True)   # this run's objects
