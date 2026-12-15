# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 81's mutations: each one change to the reference engine's Lesson 81 code (refimpl.cpp), a mistake against one
rule of Steps 7 to 11. Test81Queries.cpp must catch every one, except those marked (passes): the ones the page says
no test can see on the course's GPU ("checked only by reading").
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3, and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the tests that need a GPU.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 81 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt. BASE='FAILED   name|...' gives the unchanged run's failures
to a part that does not run it.
Each search string must occur exactly once in refimpl.cpp. Each name starts with the build step whose rule it breaks.
A mutation is CAUGHT when a test fails or crashes that the unchanged run passed, or the whole run crashes; MISSED when
its failures are only the unchanged run's, or none; WAITS (a function is still to write), NOT BUILT (the mutation itself
is wrong), NO COUNT (no summary line: nothing to count).
Moved to Windows on 15 December 2026; the eight Step 11 mutations were added then."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
M = [
    ('7 count: one less', '    return static_cast<uint32_t>(std::popcount(flags));', '    return flags ? static_cast<uint32_t>(std::popcount(flags)) - 1u : 0u;'),
    ('7 index: bits above', '    return StatisticsCount(flags & (statistic - 1u));   // the values of the bits below it come first', '    return StatisticsCount(flags & ~(statistic | (statistic - 1u)));'),
    ('7 index: bit itself counted', '    return StatisticsCount(flags & (statistic - 1u));   // the values of the bits below it come first', '    return StatisticsCount(flags & ((statistic << 1u) - 1u));'),
    ('7 index: absent not refused', '    if ((flags & statistic) == 0u) return std::nullopt;\n', ''),
    ('7 name: fragment as vertex', '    case VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT: return "fragment shader invocations";', '    case VK_QUERY_PIPELINE_STATISTIC_FRAGMENT_SHADER_INVOCATIONS_BIT: return "vertex shader invocations";'),
    ('7 name: tessellation evaluation wrong', '        return "tessellation evaluation shader invocations";', '        return "tessellation evaluation invocations";'),
    ('7 name: unknown empty', '    case VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT: return "compute shader invocations";\n    default: return "unknown";', '    case VK_QUERY_PIPELINE_STATISTIC_COMPUTE_SHADER_INVOCATIONS_BIT: return "compute shader invocations";\n    default: return "";'),
    ('8 occlusion: zero accepted', '    if (count == 0u) return Error(ErrorCode::InvalidArgument, "a pool of 0 queries");\n    Result<VkQueryPool> pool = MakePool(device, VK_QUERY_TYPE_OCCLUSION', '    Result<VkQueryPool> pool = MakePool(device, VK_QUERY_TYPE_OCCLUSION'),
    ('8 occlusion: values 0', '    out.type_ = VK_QUERY_TYPE_OCCLUSION;\n    out.count_ = count;\n    out.values_ = 1u;', '    out.type_ = VK_QUERY_TYPE_OCCLUSION;\n    out.count_ = count;\n    out.values_ = 0u;'),
    ('8 statistics: no statistics accepted', '    if (statistics == 0u) return Error(ErrorCode::InvalidArgument, "a statistics query of no statistics");', ''),
    ('8 statistics: feature not asked (passes)', '    if (!features.pipelineStatisticsQuery)\n        return Error', '    if (false)\n        return Error'),
    ('8 statistics: values 1', '    out.values_ = StatisticsCount(statistics);', '    out.values_ = 1u;'),
    ('8 statistics: count not kept', '    out.type_ = VK_QUERY_TYPE_PIPELINE_STATISTICS;\n    out.count_ = count;', '    out.type_ = VK_QUERY_TYPE_PIPELINE_STATISTICS;\n    out.count_ = 1u;'),
    ('8 statistics: type not kept', '    out.type_ = VK_QUERY_TYPE_PIPELINE_STATISTICS;\n    out.count_ = count;', '    out.count_ = count;'),
    ('10 reset: one query', '    vkCmdResetQueryPool(cmd, pool_.Get(), 0u, count_);', '    vkCmdResetQueryPool(cmd, pool_.Get(), 0u, 1u);'),
    ('10 begin: precise always', '    vkCmdBeginQuery(cmd, pool_.Get(), query, exact ? VkQueryControlFlags(VK_QUERY_CONTROL_PRECISE_BIT) : VkQueryControlFlags(0u));', '    vkCmdBeginQuery(cmd, pool_.Get(), query, VK_QUERY_CONTROL_PRECISE_BIT);'),
    ('10 begin: precise never (passes)', '    vkCmdBeginQuery(cmd, pool_.Get(), query, exact ? VkQueryControlFlags(VK_QUERY_CONTROL_PRECISE_BIT) : VkQueryControlFlags(0u));', '    vkCmdBeginQuery(cmd, pool_.Get(), query, 0u);'),
    ('10 begin: precise on statistics passed', '    const bool exact = precise && type_ == VK_QUERY_TYPE_OCCLUSION;', '    const bool exact = precise;'),
    ('10 begin: precise on statistics silent', '    FRG_ASSERT(!precise || type_ == VK_QUERY_TYPE_OCCLUSION, "Begin: PRECISE asked of a statistics query");\n', ''),
    ('10 begin: bound one past', '    if (query >= count_)\n    {\n        FRG_ASSERT(query < count_, "Begin: a query past the pool\'s last");', '    if (query > count_)\n    {\n        FRG_ASSERT(query <= count_, "Begin: a query past the pool\'s last");'),
    ('10 begin: past the last recorded', '        FRG_ASSERT(query < count_, "Begin: a query past the pool\'s last");\n        return;', '        FRG_ASSERT(query < count_, "Begin: a query past the pool\'s last");'),
    ('10 end: past the last recorded', '        FRG_ASSERT(query < count_, "End: a query past the pool\'s last");\n        return;', '        FRG_ASSERT(query < count_, "End: a query past the pool\'s last");'),
    ('10 read: no availability slot', '    const uint32_t stride = values_ + 1u;   // the values, then the availability', '    const uint32_t stride = values_;'),
    ('10 read: availability ignored', '        if (at[values_] != 0u) results[q] = std::vector<uint64_t>(at, at + values_);', '        results[q] = std::vector<uint64_t>(at, at + values_);'),
    ('10 read: waits (passes)', '                                             VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);\n    if (r != VK_SUCCESS && r != VK_NOT_READY) return Error(ErrorCode::VulkanCallFailed, "vkGetQueryPoolResults", r);\n    std::vector<std::optional<std::vector<uint64_t>>>', '                                             VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT);\n    if (r != VK_SUCCESS && r != VK_NOT_READY) return Error(ErrorCode::VulkanCallFailed, "vkGetQueryPoolResults", r);\n    std::vector<std::optional<std::vector<uint64_t>>>'),
    ('10 read: not ready an error', '    if (r != VK_SUCCESS && r != VK_NOT_READY) return Error(ErrorCode::VulkanCallFailed, "vkGetQueryPoolResults", r);\n    std::vector<std::optional<std::vector<uint64_t>>>', '    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkGetQueryPoolResults", r);\n    std::vector<std::optional<std::vector<uint64_t>>>'),
    ('10 read: first value only', '        if (at[values_] != 0u) results[q] = std::vector<uint64_t>(at, at + values_);', '        if (at[values_] != 0u) results[q] = std::vector<uint64_t>(at, at + 1);'),
    ('9 visible: no answer hides', '    if (!samples) return true;   // no answer yet: draw it rather than leave a hole', '    if (!samples) return false;'),
    ('9 visible: threshold strict', '    return *samples >= threshold;', '    return *samples > threshold;'),
    # FRG edition (13 November 2026): one for each rule that had none.
    ('8 pool: statistics not passed', '    info.pipelineStatistics = statistics;\n', '    info.pipelineStatistics = 0u;\n'),
    ('8 deleter: never destroys',
     'void QueryPool::PoolDeleter::operator()(VkQueryPool handle) const noexcept\n{\n    if (handle != VK_NULL_HANDLE && owner != VK_NULL_HANDLE) vkDestroyQueryPool(owner, handle, nullptr);\n}',
     'void QueryPool::PoolDeleter::operator()(VkQueryPool handle) const noexcept\n{\n    (void)handle;\n}'),
    ('8 deleter: no device check (passes)',
     'void QueryPool::PoolDeleter::operator()(VkQueryPool handle) const noexcept\n{\n    if (handle != VK_NULL_HANDLE && owner != VK_NULL_HANDLE) vkDestroyQueryPool(owner, handle, nullptr);\n}',
     'void QueryPool::PoolDeleter::operator()(VkQueryPool handle) const noexcept\n{\n    if (handle != VK_NULL_HANDLE) vkDestroyQueryPool(owner, handle, nullptr);\n}'),
    ('10 read: one entry too many', '    std::vector<std::optional<std::vector<uint64_t>>> results(count_);\n',
     '    std::vector<std::optional<std::vector<uint64_t>>> results(count_ + 1u);\n'),
    # Step 11 (added 15 December 2026; the same changes were run by hand on 26 November as copy_mutations.txt)
    ('11 copy: stride 8 bytes short', '    vkCmdCopyQueryPoolResults(cmd, pool_.Get(), firstQuery, n, buffer.Handle(), offset, ResultStride(),', '    vkCmdCopyQueryPoolResults(cmd, pool_.Get(), firstQuery, n, buffer.Handle(), offset, ResultStride() - 8u,'),
    ('11 copy: from query 0', '    vkCmdCopyQueryPoolResults(cmd, pool_.Get(), firstQuery, n, buffer.Handle(), offset, ResultStride(),', '    vkCmdCopyQueryPoolResults(cmd, pool_.Get(), 0u, n, buffer.Handle(), offset, ResultStride(),'),
    ('11 copy: offset by 4', '    const bool aligned = offset % 8u == 0u;', '    const bool aligned = offset % 4u == 0u;'),
    ('11 copy: fit without the offset', '    const bool fits = offset <= buffer.Size() && bytes <= buffer.Size() - offset;', '    const bool fits = bytes <= buffer.Size();'),
    ('11 copy: no query let through', '    const bool inPool = firstQuery < count_ && n >= 1u && n <= count_ - firstQuery;', '    const bool inPool = firstQuery < count_ && n <= count_ - firstQuery;'),
    ('11 copy: usage not checked', '    const bool writable = (buffer.Usage() & VK_BUFFER_USAGE_TRANSFER_DST_BIT) != 0u;', '    const bool writable = true;'),
    ('11 copy: broken copies recorded', '    if (!inPool || !aligned || !fits || !writable) return;', '    if (!inPool) return;'),
    ('11 copy: no wait (passes)', '                              VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT);', '                              VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);'),
]

for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut81-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '81'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
