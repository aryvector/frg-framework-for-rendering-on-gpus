# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 74's mutations: each one change to the reference engine's Lesson 74 code (refimpl.cpp), a mistake against one
rule of Steps 7 to 10. Test74Streaming.cpp must catch every one, except those marked (passes): the ones the page says
no test can see ("checked only by reading"), or that give the same answers as the right code here.
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3, and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the one test that needs a GPU.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 74 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt.
Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
Moved to Windows on 13 December 2026, the list of mutations unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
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

W = Path(tempfile.mkdtemp(prefix='mut74-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '74'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
