# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 22's mutations: each one a change to the reference engine's Lesson 22 code (refimpl.cpp: `namespace
FRG::Rasterizer`'s primitive assembly, and the restart rule in Lesson 21's Validate, which the reference writes out
inline), a mistake a learner could make or a rule on the page is about. Test22Topology.cpp catches the ones the page
calls wrong; the ones marked (passes) are changes no test here can see, and the page says of each rule they touch that it
is checked only by reading it.
    python mutations.py <course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 22 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). TestEngine.bat
builds every file again on each run. A run still going after LIMIT seconds is ended with taskkill /T /F, and what it
printed up to then is reported. ONLY='name|name' runs only those (a name that matches none runs only "unchanged").
PART=k/n runs every n-th mutation from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string
and stops before any compile. Each search string must occur exactly once in refimpl.cpp. The first three are the ones
the course's first review ran (7 November 2026); two of them it found missed.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count). Under a
mutation's line, indented, any crash lines it printed. Written 13 November (FRG); moved to Windows on 4 December, on
the pattern of Lesson 16's."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first, and three tests draw on lavapipe
T = 'VK_PRIMITIVE_TOPOLOGY_'
# (name, [(search, replacement), ...])
M = [
    ('split: index 0 cuts a type with no restart',
     [('if (k == indices.size() || (restart != 0u && indices[k] == restart)) {', 'if (k == indices.size() || (indices[k] == restart)) {')]),
    ("provoking: a point's last vertex is i + 1",
     [(f'    case {T}POINT_LIST: return i;\n    case {T}LINE_LIST: return first ? 2u * i : 2u * i + 1u;',
       f'    case {T}POINT_LIST: return first ? i : i + 1u;\n    case {T}LINE_LIST: return first ? 2u * i : 2u * i + 1u;')]),
    ('count: a patch list of 0 points divides',
     [(f'    case {T}PATCH_LIST: return patch ? n / patch : 0u;', f'    case {T}PATCH_LIST: return patch ? n / patch : n;')]),
    # Step 8, VerticesPerPrimitive and PrimitiveCount
    ('vertices: a line counted as 1',
     [(f'case {T}LINE_LIST: case {T}LINE_STRIP: return 2u;', f'case {T}LINE_LIST: case {T}LINE_STRIP: return 1u;')]),
    ('vertices: a triangle with adjacency counted as 3',
     [(f'case {T}TRIANGLE_LIST_WITH_ADJACENCY: case {T}TRIANGLE_STRIP_WITH_ADJACENCY: return 6u;',
       f'case {T}TRIANGLE_LIST_WITH_ADJACENCY: case {T}TRIANGLE_STRIP_WITH_ADJACENCY: return 3u;')]),
    ('vertices: an unknown topology given 3',
     [(f'    case {T}PATCH_LIST: return patch;\n    default: return 0u;', f'    case {T}PATCH_LIST: return patch;\n    default: return 3u;')]),
    ('count: a triangle list rounds up',
     [(f'case {T}TRIANGLE_LIST: return n / 3u;', f'case {T}TRIANGLE_LIST: return (n + 2u) / 3u;')]),
    ('count: a strip with adjacency counted as n - 4',
     [(f'case {T}TRIANGLE_STRIP_WITH_ADJACENCY: return n >= 4u ? (n - 4u) / 2u : 0u;',
       f'case {T}TRIANGLE_STRIP_WITH_ADJACENCY: return n >= 4u ? n - 4u : 0u;')]),
    ('count: a line strip of 0 vertices wraps',
     [(f'    case {T}LINE_STRIP: return n >= 1u ? n - 1u : 0u;', f'    case {T}LINE_STRIP: return n - 1u;')]),
    ('count: a triangle strip of one vertex wraps',
     [(f'case {T}TRIANGLE_FAN: return n >= 2u ? n - 2u : 0u;', f'case {T}TRIANGLE_FAN: return n - 2u;')]),
    ('count: a strip with adjacency not compared first (passes)',
     [(f'case {T}TRIANGLE_STRIP_WITH_ADJACENCY: return n >= 4u ? (n - 4u) / 2u : 0u;',
       f'case {T}TRIANGLE_STRIP_WITH_ADJACENCY: return (n - 4u) / 2u;')]),
    ('count: an unknown topology counted as n (passes)',
     [(f'    case {T}PATCH_LIST: return patch ? n / patch : 0u;\n    default: return 0u;',
       f'    case {T}PATCH_LIST: return patch ? n / patch : 0u;\n    default: return n;')]),
    # Step 9, PrimitiveVertices: lists, strips, fans, patches
    ('vertices: a primitive past the end not refused',
     [('    if (i >= count) return {};\n    switch (t) {', '    if (false) return {};\n    switch (t) {')]),
    ('vertices: a line list read as a strip',
     [(f'case {T}LINE_LIST: return {{2u * i, 2u * i + 1u}};', f'case {T}LINE_LIST: return {{i, i + 1u}};')]),
    ('strip: odd triangles not turned round',
     [(f'    case {T}TRIANGLE_STRIP: return {{i, i + 1u + i % 2u, i + 2u - i % 2u}};', f'    case {T}TRIANGLE_STRIP: return {{i, i + 1u, i + 2u}};')]),
    ('fan: the first vertex listed first',
     [(f'    case {T}TRIANGLE_FAN: return {{i + 1u, i + 2u, 0u}};', f'    case {T}TRIANGLE_FAN: return {{0u, i + 1u, i + 2u}};')]),
    ('vertices: a patch read from its index, not its first vertex',
     [('p.push_back(patch * i + k);', 'p.push_back(i + k);')]),
    # Step 10, PrimitiveVertices: adjacency
    ('adjacency: a line strip with adjacency read as a list',
     [(f'case {T}LINE_STRIP_WITH_ADJACENCY: return {{i, i + 1u, i + 2u, i + 3u}};',
       f'case {T}LINE_STRIP_WITH_ADJACENCY: return {{4u * i, 4u * i + 1u, 4u * i + 2u, 4u * i + 3u}};')]),
    ('adjacency: a triangle alone taken as the first of several',
     [('if (count == 1u) return {0u, 1u, 2u, 5u, 4u, 3u};', 'if (false) return {0u, 1u, 2u, 5u, 4u, 3u};')]),
    ("adjacency: the first triangle's far neighbour v + 5",
     [('if (i == 0u) return {v, v + 1u, v + 2u, v + 6u, v + 4u, v + 3u};', 'if (i == 0u) return {v, v + 1u, v + 2u, v + 5u, v + 4u, v + 3u};')]),
    ("adjacency: the last triangle's opposite v + 6",
     [('if (i % 2u == 1u) return {v, v + 3u, v + 4u, last ? v + 5u : v + 6u, v + 2u, v - 2u};',
       'if (i % 2u == 1u) return {v, v + 3u, v + 4u, v + 6u, v + 2u, v - 2u};'),
      ('return {v, v - 2u, v + 2u, last ? v + 5u : v + 6u, v + 4u, v + 3u};', 'return {v, v - 2u, v + 2u, v + 6u, v + 4u, v + 3u};')]),
    ('adjacency: odd and even cases swapped',
     [('if (i % 2u == 1u) return {v, v + 3u, v + 4u,', 'if (i % 2u == 0u) return {v, v + 3u, v + 4u,')]),
    # Step 11, ProvokingVertexOf
    ('provoking: a patch not refused first (passes)',
     [(f'if (t == {T}PATCH_LIST || i >= PrimitiveCount(t, n, patch)) return std::nullopt;', 'if (i >= PrimitiveCount(t, n, patch)) return std::nullopt;')]),
    ('provoking: a primitive past the end not refused',
     [(f'if (t == {T}PATCH_LIST || i >= PrimitiveCount(t, n, patch)) return std::nullopt;', f'if (t == {T}PATCH_LIST) return std::nullopt;')]),
    ("provoking: a fan's first vertex the shared one",
     [(f'case {T}TRIANGLE_FAN: return first ? i + 1u : i + 2u;', f'case {T}TRIANGLE_FAN: return first ? 0u : i + 2u;')]),
    ("provoking: a fan's last vertex the last listed",
     [(f'case {T}TRIANGLE_FAN: return first ? i + 1u : i + 2u;', f'case {T}TRIANGLE_FAN: return first ? i + 1u : 0u;')]),
    ("provoking: a strip's last vertex is i + 1",
     [(f'    case {T}TRIANGLE_STRIP: return first ? i : i + 2u;', f'    case {T}TRIANGLE_STRIP: return first ? i : i + 1u;')]),
    ('provoking: a line with adjacency gives its neighbour',
     [(f'case {T}LINE_LIST_WITH_ADJACENCY: return first ? 4u * i + 1u : 4u * i + 2u;',
       f'case {T}LINE_LIST_WITH_ADJACENCY: return first ? 4u * i : 4u * i + 2u;')]),
    # Step 12, RestartIndex, SplitAtRestart, RestartAllowedWithoutFeature
    ('restart: 8-bit value 0xFFFF',
     [('    case VK_INDEX_TYPE_UINT8_EXT: return 0xFFu;', '    case VK_INDEX_TYPE_UINT8_EXT: return 0xFFFFu;')]),
    ('restart: a type with none given 0xFFFFFFFF',
     [('    case VK_INDEX_TYPE_UINT8_EXT: return 0xFFu;\n    default: return 0u;', '    case VK_INDEX_TYPE_UINT8_EXT: return 0xFFu;\n    default: return 0xFFFFFFFFu;')]),
    ('split: 0xFFFF the restart for every type',
     [('    const uint32_t restart = RestartIndex(type);\n    std::vector<IndexRun> runs;', '    const uint32_t restart = 0xFFFFu;\n    std::vector<IndexRun> runs;')]),
    ('split: the restart index counted in the run after it',
     [('            start = k + 1u;', '            start = k;')]),
    ('split: empty runs kept',
     [('            if (k > start) runs.push_back({uint32_t(start), uint32_t(k - start)});', '            runs.push_back({uint32_t(start), uint32_t(k - start)});')]),
    ('split: the last run left out',
     [('for (size_t k = 0; k <= indices.size(); ++k) {', 'for (size_t k = 0; k < indices.size(); ++k) {')]),
    ('split: the position counted in uint32_t (passes)',
     [('    size_t start = 0u;\n    for (size_t k = 0; k <= indices.size(); ++k) {', '    uint32_t start = 0u;\n    for (uint32_t k = 0; k <= indices.size(); ++k) {')]),
    ('restart: a fan said to need the feature',
     [(f'bool RestartAllowedWithoutFeature(VkPrimitiveTopology t) noexcept {{\n    return t == {T}LINE_STRIP || t == {T}TRIANGLE_STRIP || t == {T}TRIANGLE_FAN ||',
       f'bool RestartAllowedWithoutFeature(VkPrimitiveTopology t) noexcept {{\n    return t == {T}LINE_STRIP || t == {T}TRIANGLE_STRIP ||')]),
    ('restart: a point list allowed',
     [(f'bool RestartAllowedWithoutFeature(VkPrimitiveTopology t) noexcept {{\n    return t == {T}LINE_STRIP ||',
       f'bool RestartAllowedWithoutFeature(VkPrimitiveTopology t) noexcept {{\n    return t == {T}POINT_LIST || t == {T}LINE_STRIP ||')]),
    # Step 13, the rule in Validate (written out in the reference's Lesson 21 code)
    ('validate: the restart rule left out',
     [('    if (desc_.primitiveRestart && !restartFree)\n', '    if (false)\n')]),
    ('validate: restart refused for every topology',
     [('    if (desc_.primitiveRestart && !restartFree)\n', '    if (desc_.primitiveRestart)\n')]),
    ('validate: the message without the words "primitive restart"',
     [('p.push_back("primitive restart with a list or patch topology', 'p.push_back("restart with a list or patch topology')]),
]


for name, pairs in M:
    for a, b in pairs: assert REF.count(a) == 1, (name, REF.count(a), a[:60])
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)
W = Path(tempfile.mkdtemp(prefix='mut22-'))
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
CRASH = r'(?i)crash|exception|violation|divide|0xc0'


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '22'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
JOBS = [(name, pairs) for i, (name, pairs) in enumerate(M) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(REF)
    print(f'{"unchanged":44s} {p}  {f}', flush=True)
for name, pairs in JOBS:
    text = REF
    for a, b in pairs: text = text.replace(a, b)
    v, p, f, lines = run(text)
    print(f'{name:44s} {v} {p}  {f}', flush=True)
    show = '.' if v == 'NO COUNT' else r'they crashed' if p.startswith('the run crashed') else CRASH if any(x.startswith('CRASHED') for x in f) else None
    if show:
        for l in lines:
            if re.search(show, l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
