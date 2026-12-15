# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 88's mutations: each one change to the reference engine's Lesson 88 code (refimpl.cpp), a mistake against one
rule of Steps 7 to 9. Test88Scene.cpp must catch every one.
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3, and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the two tests that need a GPU.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 88 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt.
Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
A crash's own lines (the exception, the access violation) are printed under its verdict, each after "    |".
Each name starts with the build step whose rule it breaks. The last four were added for the FRG edition (13 November
2026), one for each rule that had none; "8 records: no zero guard" removes the size-0 check, and divides by 0."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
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
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut88-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '88'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
    verdict = 'CAUGHT' if failed else 'WAITS' if any('waiting for functions' in l for l in lines) else \
              'MISSED' if passing != 'no summary' else 'NO COUNT'
    return verdict, passing.split('.')[0], failed, lines


ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
JOBS = [(name, a, b) for i, (name, a, b) in enumerate(M) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(REF)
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
