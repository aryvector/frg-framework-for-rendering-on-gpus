# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 66's mutations: each one change to the reference engine's Lesson 66 code; Test66Barriers.cpp must catch every
one not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test66Barriers: 4 + 14 = 18 tests) are compiled once, before the loop, at -O0 as before
(the tests' results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces, so a
mutation recompiles only the piece it changed, then everything is linked and run, one mutation at a time.
ONLY='name|name' runs only those (with "unchanged"); DRYRUN=1 only counts the search strings
(python3 /home/you/frgtools/mutcheck.py 66 does the same without running anything).
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash, a time-out) and took the
tests after it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); the first thirty-seven are the
earlier edition's, renamed. A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked
only by reading it", and the run shows that the tests pass."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
V = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test66Barriers'):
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
