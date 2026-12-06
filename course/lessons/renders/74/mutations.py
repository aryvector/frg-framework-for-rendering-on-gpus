# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 74's mutations: each one change to the reference engine's Lesson 74 code; Test74Streaming.cpp must catch every one
not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test74Streaming) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run,
one mutation at a time. The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation).
ONLY='name|name' runs only those (with "unchanged"); KEEP=file keeps the whole test output of the last run (with ONLY,
that mutation's); DRYRUN=1 only counts the search strings
(python3 /home/you/frgtools/mutcheck.py 74 does the same without running anything).
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash) and took the tests after
it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
A name ending "(passes)" breaks a rule no test of this lesson can see on the course's machine: the page says "checked
only by reading it", and the run shows that the tests pass. The last one was added for the FRG edition
(13 November 2026), for the one rule that had none (Step 10: asked on every call)."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    ('in flight: this frame only', '    return item.lastUsedFrame + framesInFlight > currentFrame;   // used by this frame or one of the frames before it still running', '    return item.lastUsedFrame == currentFrame;'),
    ('in flight: one frame too many', '    return item.lastUsedFrame + framesInFlight > currentFrame;   // used by this frame or one of the frames before it still running', '    return item.lastUsedFrame + framesInFlight >= currentFrame;'),
    ('resident: first only', '    for (const Streamable& item : resident) bytes += item.bytes;\n    return bytes;\n}', '    if (!resident.empty()) bytes = resident[0].bytes;\n    return bytes;\n}'),
    ('evictable: in flight counted', '        if (!InFlight(item, currentFrame, framesInFlight)) bytes += item.bytes;', '        bytes += item.bytes;'),
    ('fit: strictly smaller', '    return bytes <= budgetBytes;', '    return bytes < budgetBytes;'),
    ('room: overspent wraps', '    const uint64_t room = budgetBytes > used ? budgetBytes - used : 0u;', '    const uint64_t room = budgetBytes - used;'),
    ('room: never checked', '    if (room >= neededBytes) return {true, {}};                               // already room: evict nothing', ''),
    ('refuse: never-fit not checked', '    if (!CanEverFit(neededBytes, budgetBytes) || EvictableBytes(resident, currentFrame, framesInFlight) < short_)', '    if (EvictableBytes(resident, currentFrame, framesInFlight) < short_)'),
    ('refuse: evictable not checked', '    if (!CanEverFit(neededBytes, budgetBytes) || EvictableBytes(resident, currentFrame, framesInFlight) < short_)', '    if (!CanEverFit(neededBytes, budgetBytes))'),
    ('refuse: still evicts', '        return {false, {}};                                                    // decided before anything is chosen', '        return {false, {resident.empty() ? 0u : resident[0].id}};'),
    ('candidates: in flight too (passes)', '        if (!InFlight(item, currentFrame, framesInFlight)) candidates.push_back(item);', '        candidates.push_back(item);'),
    ('sort: newest first', '        if (a.lastUsedFrame != b.lastUsedFrame) return a.lastUsedFrame < b.lastUsedFrame;   // least recently used first', '        if (a.lastUsedFrame != b.lastUsedFrame) return a.lastUsedFrame > b.lastUsedFrame;'),
    ('sort: priority first', '        if (a.lastUsedFrame != b.lastUsedFrame) return a.lastUsedFrame < b.lastUsedFrame;   // least recently used first\n        if (a.priority != b.priority) return a.priority < b.priority;                       // then the least wanted', '        if (a.priority != b.priority) return a.priority < b.priority;\n        if (a.lastUsedFrame != b.lastUsedFrame) return a.lastUsedFrame < b.lastUsedFrame;'),
    ('sort: most wanted first', '        if (a.priority != b.priority) return a.priority < b.priority;                       // then the least wanted', '        if (a.priority != b.priority) return a.priority > b.priority;'),
    ('sort: id not compared', '        return a.id < b.id;                                                                 // then always the same order', '        return false;'),
    ('short: the overspend not freed', '    const uint64_t short_ = used + neededBytes - budgetBytes;', '    const uint64_t short_ = neededBytes - room;'),
    ('take: one too many', '        if (freed >= short_) break;', '        if (freed > short_) break;'),
    ('take: all', '        if (freed >= short_) break;', '        if (false) break;'),
    ('take: what is needed, not what is short', '        if (freed >= short_) break;', '        if (freed >= neededBytes) break;'),
    ('fits: false when evicting', '    EvictionPlan plan{true, {}};', '    EvictionPlan plan{false, {}};'),
    ('mip: no levels (passes)', '    if (mipLevels == 0u) return 0u;\n    uint32_t level = 0u;', '    uint32_t level = 0u;'),
    ('mip: one level too far', '    while (level + 1u < mipLevels && std::max(baseSize >> (level + 1u), 1u) >= screenPixels) ++level;', '    while (level < mipLevels && std::max(baseSize >> (level + 1u), 1u) >= screenPixels) ++level;'),
    ('mip: covers strictly', '    while (level + 1u < mipLevels && std::max(baseSize >> (level + 1u), 1u) >= screenPixels) ++level;', '    while (level + 1u < mipLevels && std::max(baseSize >> (level + 1u), 1u) > screenPixels) ++level;'),
    ('mip: the level that does not cover', '    while (level + 1u < mipLevels && std::max(baseSize >> (level + 1u), 1u) >= screenPixels) ++level;', '    while (level + 1u < mipLevels && std::max(baseSize >> level, 1u) >= screenPixels) ++level;'),
    ('budget: says unsupported when it is', '    if (!supported) return Error(ErrorCode::FeatureUnsupported, "the device does not have VK_EXT_memory_budget");', '    if (supported) return Error(ErrorCode::FeatureUnsupported, "the device does not have VK_EXT_memory_budget");'),
    ('budget: no extension check (passes)', '    if (!supported) return Error(ErrorCode::FeatureUnsupported, "the device does not have VK_EXT_memory_budget");', ''),
    ('budget: usage as budget (passes)', '        heaps.push_back({properties.memoryProperties.memoryHeaps[h].size, budget.heapBudget[h], budget.heapUsage[h]});', '        heaps.push_back({properties.memoryProperties.memoryHeaps[h].size, budget.heapUsage[h], budget.heapUsage[h]});'),
    ('budget: one heap too many', '    for (uint32_t h = 0; h < properties.memoryProperties.memoryHeapCount; ++h)', '    for (uint32_t h = 0; h <= properties.memoryProperties.memoryHeapCount; ++h)'),
    ('budget: not chained', '    properties.pNext = &budget;                                   // filled with the budgets and usages of now', ''),
    # Added 11 November, with the test checks that close the gaps the reviews found (B_NOTES, FOR THE MAINTAINER).
    ('mip: no one-texel floor', 'std::max(baseSize >> (level + 1u), 1u) >= screenPixels) ++level;\n    return level;', '(baseSize >> (level + 1u)) >= screenPixels) ++level;\n    return level;'),
    # ---- added for the FRG edition (13 November 2026): one for each rule that had none
    ('budget: kept from the first call (passes)', '    vkGetPhysicalDeviceMemoryProperties2(physical, &properties);\n    std::vector<HeapBudget> heaps;', '    static std::vector<HeapBudget> kept;   // asked once, then kept\n    if (!kept.empty()) return kept;\n    vkGetPhysicalDeviceMemoryProperties2(physical, &properties);\n    std::vector<HeapBudget>& heaps = kept;'),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test74Streaming'):
    o = W / f'{t}.o'
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(o)], cwd=FRG, check=True)
    TESTS.append(str(o))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src):
    try:
        objs = fastref.objects(src, FLAGS, cwd=FRG)    # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or ''))
    b = subprocess.run(['g++', *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=FRG, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=FRG, capture_output=True, text=True, env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', []
    if os.environ.get('KEEP'):                        # KEEP=file: the whole test output of the last run, kept
        Path(os.environ['KEEP']).write_text(r.stdout + r.stderr)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s*\d+ of \d+ passing', l)), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith('FAILED')]


def verdict(p, f):
    if p == 'BUILD FAILED': return 'BUILD FAILED'
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2))
    if not whole: return 'CRASHED'
    return 'CAUGHT' if f else 'MISSED'


p, f = run(REF)
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')   # 'a|b': run only these, for a quick check
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    v = verdict(p, f)
    print(f'{name:40s} {v} {p.split(".")[0] if v != "BUILD FAILED" else ""}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(FRG)), ignore_errors=True)   # this run's objects
