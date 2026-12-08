# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 66's mutations: each one change to the reference engine's Lesson 66 code (refimpl.cpp), a mistake against one
rule of Steps 7 to 10; each name starts with the number of the step whose rule it breaks. Test66Barriers.cpp must catch
every one, except the one marked (passes): a mistake the page says no test can see ("checked only by reading").
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3. None of the
14 tests needs a GPU.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 66 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt.
Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
Moved to Windows on 8 December 2026, the list of mutations unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
M = [
    ('7 colour: no read', 'VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};', 'VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};'),
    ('7 depth: early only', 'case Usage::DepthAttachment: return {VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,', 'case Usage::DepthAttachment: return {VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT,'),
    ('7 depth: no read', '        VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,\n', '        VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,\n'),
    ('7 sampled: SHADER_READ', 'VK_ACCESS_2_SHADER_SAMPLED_READ_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};', 'VK_ACCESS_2_SHADER_READ_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};'),
    ('7 storage read: optimal layout', 'VK_ACCESS_2_SHADER_STORAGE_READ_BIT, VK_IMAGE_LAYOUT_GENERAL};', 'VK_ACCESS_2_SHADER_STORAGE_READ_BIT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};'),
    ('7 storage write: no write', 'VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT, VK_IMAGE_LAYOUT_GENERAL};', 'VK_ACCESS_2_SHADER_STORAGE_READ_BIT, VK_IMAGE_LAYOUT_GENERAL};'),
    ('7 transfer: TRANSFER stage', '    case Usage::TransferSource: return {VK_PIPELINE_STAGE_2_COPY_BIT,', '    case Usage::TransferSource: return {VK_PIPELINE_STAGE_2_TRANSFER_BIT,'),
    ('7 transfer dest: source layout', 'VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL};', 'VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL};'),
    ('7 present: an access', 'case Usage::Present: return {VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, 0u,', 'case Usage::Present: return {VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_MEMORY_READ_BIT,'),
    ('7 present: stage NONE', 'case Usage::Present: return {VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, 0u,', 'case Usage::Present: return {VK_PIPELINE_STAGE_2_NONE, 0u,'),
    ('7 present: stage BOTTOM_OF_PIPE', 'case Usage::Present: return {VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, 0u,', 'case Usage::Present: return {VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, 0u,'),
    ('7 storage read: FRAGMENT stage', '    case Usage::StorageRead: return {VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,', '    case Usage::StorageRead: return {VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,'),
    ('8 needs: same usage, none', '    const bool writes = ((x.access | y.access) & kWriteAccesses) != 0u;\n    return writes || x.layout != y.layout;', '    if (a == b) return false;\n    const bool writes = ((x.access | y.access) & kWriteAccesses) != 0u;\n    return writes || x.layout != y.layout;'),
    ('8 needs: layouts ignored', '    return writes || x.layout != y.layout;', '    return writes;'),
    ('8 needs: only the earlier write', 'const bool writes = ((x.access | y.access) & kWriteAccesses) != 0u;', 'const bool writes = (x.access & kWriteAccesses) != 0u;'),
    ('8 needs: accesses compared', 'const bool writes = ((x.access | y.access) & kWriteAccesses) != 0u;', 'const bool writes = x.access != y.access;'),
    ('9 barrier: sides swapped', 'return Barrier{x.stage, x.access & kWriteAccesses, y.stage, y.access, x.layout, y.layout};', 'return Barrier{y.stage, y.access & kWriteAccesses, x.stage, x.access, x.layout, y.layout};'),
    ('9 barrier: layouts swapped', 'return Barrier{x.stage, x.access & kWriteAccesses, y.stage, y.access, x.layout, y.layout};', 'return Barrier{x.stage, x.access & kWriteAccesses, y.stage, y.access, y.layout, x.layout};'),
    ('9 barrier: reads in the source', 'return Barrier{x.stage, x.access & kWriteAccesses, y.stage, y.access, x.layout, y.layout};', 'return Barrier{x.stage, x.access, y.stage, y.access, x.layout, y.layout};'),
    ('9 barrier: writes only in the destination', 'return Barrier{x.stage, x.access & kWriteAccesses, y.stage, y.access, x.layout, y.layout};', 'return Barrier{x.stage, x.access & kWriteAccesses, y.stage, y.access & kWriteAccesses, x.layout, y.layout};'),
    ('9 barrier: always one', '    if (!NeedsBarrier(a, b)) return std::nullopt;\n    const auto x = StageAccessFor(a), y = StageAccessFor(b);\n    return Barrier', '    const auto x = StageAccessFor(a), y = StageAccessFor(b);\n    return Barrier'),
    ('10 overbroad: ALL_COMMANDS not special', '        if (wide & VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT) return true;   // a bit of its own, not the others ORed\n', ''),
    ('10 overbroad: MEMORY_READ not special', '        if (wide & VK_ACCESS_2_MEMORY_READ_BIT) need &= ~kReadAccesses;\n', ''),
    ('10 overbroad: MEMORY_WRITE not special', '        if (wide & VK_ACCESS_2_MEMORY_WRITE_BIT) need &= ~kWriteAccesses;\n', ''),
    ('10 overbroad: ALL_GRAPHICS not special', '        if (wide & VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT) need &=', '        if (false) need &='),
    ('10 overbroad: ALL_GRAPHICS covers all', '        if (wide & VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT) need &=', '        if (wide & VK_PIPELINE_STAGE_2_ALL_GRAPHICS_BIT) return true; if (false) need &='),
    ('10 overbroad: ALL_GRAPHICS without the tests', '            VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT |\n            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);', '            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);'),
    ('10 overbroad: ALL_TRANSFER not special', '        if (wide & VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT) need &= ~VK_PIPELINE_STAGE_2_COPY_BIT;\n', ''),
    ('10 overbroad: SHADER_READ not special', '        if (wide & VK_ACCESS_2_SHADER_READ_BIT) need &=', '        if (false) need &='),
    ('10 overbroad: SHADER_READ as every read', '        if (wide & VK_ACCESS_2_SHADER_READ_BIT) need &= ~(VK_ACCESS_2_SHADER_SAMPLED_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT);', '        if (wide & VK_ACCESS_2_SHADER_READ_BIT) need &= ~(kReadAccesses | kWriteAccesses);'),
    ('10 overbroad: SHADER_WRITE not special', '        if (wide & VK_ACCESS_2_SHADER_WRITE_BIT) need &= ~VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;\n', ''),
    ('10 overbroad: layouts compared', '                      || p.srcAccess != r.srcAccess || p.dstAccess != r.dstAccess;', '                      || p.srcAccess != r.srcAccess || p.dstAccess != r.dstAccess || p.oldLayout != r.oldLayout;'),
    ('10 overbroad: MEMORY_WRITE covers all', '        if (wide & VK_ACCESS_2_MEMORY_WRITE_BIT) need &= ~kWriteAccesses;\n', '        if (wide & VK_ACCESS_2_MEMORY_WRITE_BIT) need = 0u;\n'),
    ('10 overbroad: equal counts', '    return covers && differs;\n}', '    return covers;\n}'),
    ('10 overbroad: covers ignored', '    return covers && differs;\n}', '    return differs;\n}'),
    ('10 overbroad: destination stage unchecked', 'stageCovers(p.srcStage, r.srcStage) && stageCovers(p.dstStage, r.dstStage)', 'stageCovers(p.srcStage, r.srcStage)'),
    ('10 overbroad: destination access unchecked', '&& accessCovers(p.srcAccess, r.srcAccess) && accessCovers(p.dstAccess, r.dstAccess);', '&& accessCovers(p.srcAccess, r.srcAccess);'),
    ('8 needs: any access counts', 'const bool writes = ((x.access | y.access) & kWriteAccesses) != 0u;',
     'const bool writes = ((x.access | y.access) & (kWriteAccesses | kReadAccesses)) != 0u;'),
    ('10 overbroad: any one bit covers', '        if (wide & VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT) need &= ~VK_PIPELINE_STAGE_2_COPY_BIT;\n        return (wide & need) == need;',
     '        if (wide & VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT) need &= ~VK_PIPELINE_STAGE_2_COPY_BIT;\n        return (wide & need) != 0u;'),
    ('10 overbroad: ALL_GRAPHICS also the vertex stage (passes)', 'VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT |\n            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);',
     'VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT |\n            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT);'),
    ('10 overbroad: destination access not compared', '                      || p.srcAccess != r.srcAccess || p.dstAccess != r.dstAccess;',
     '                      || p.srcAccess != r.srcAccess;'),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut66-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '66'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
    print(f'{"unchanged":52s} {p}  {f}', flush=True)
for name, a, b in JOBS:
    v, p, f, lines = run(REF.replace(a, b))
    if KEEP:
        (KEEP / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(
            ''.join(l.replace(str(W), '<copy>') + '\n' for l in lines), encoding='utf-8')
    print(f'{name:52s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
