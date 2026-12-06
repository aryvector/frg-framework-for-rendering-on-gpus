# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 81's mutations: each one change to the reference engine's Lesson 81 code; Test81Queries.cpp must catch every
one not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test81Queries: 4 + 11 = 15 tests) are compiled once, before the loop, at -O0 as before
(the tests' results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces, so a
mutation recompiles only the piece it changed, then everything is linked and run, one mutation at a time.
ONLY='name|name' runs only those (with "unchanged"); KEEP=file keeps the whole test output of the last run in file. python3 /home/you/frgtools/mutcheck.py 81 counts the search
strings without running anything.
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash, a time-out) and took the
tests after it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); the first twenty-nine are the
earlier edition's, renamed. A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked
only by reading it", and the run shows that the tests pass."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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
    ('8 statistics: feature not asked', '    if (!features.pipelineStatisticsQuery)\n        return Error', '    if (false)\n        return Error'),
    ('8 statistics: values 1', '    out.values_ = StatisticsCount(statistics);', '    out.values_ = 1u;'),
    ('8 statistics: count not kept', '    out.type_ = VK_QUERY_TYPE_PIPELINE_STATISTICS;\n    out.count_ = count;', '    out.type_ = VK_QUERY_TYPE_PIPELINE_STATISTICS;\n    out.count_ = 1u;'),
    ('8 statistics: type not kept', '    out.type_ = VK_QUERY_TYPE_PIPELINE_STATISTICS;\n    out.count_ = count;', '    out.count_ = count;'),
    ('10 reset: one query', '    vkCmdResetQueryPool(cmd, pool_.Get(), 0u, count_);', '    vkCmdResetQueryPool(cmd, pool_.Get(), 0u, 1u);'),
    ('10 begin: precise always', '    vkCmdBeginQuery(cmd, pool_.Get(), query, exact ? VkQueryControlFlags(VK_QUERY_CONTROL_PRECISE_BIT) : VkQueryControlFlags(0u));', '    vkCmdBeginQuery(cmd, pool_.Get(), query, VK_QUERY_CONTROL_PRECISE_BIT);'),
    ('10 begin: precise never', '    vkCmdBeginQuery(cmd, pool_.Get(), query, exact ? VkQueryControlFlags(VK_QUERY_CONTROL_PRECISE_BIT) : VkQueryControlFlags(0u));', '    vkCmdBeginQuery(cmd, pool_.Get(), query, 0u);'),
    ('10 begin: precise on statistics passed', '    const bool exact = precise && type_ == VK_QUERY_TYPE_OCCLUSION;', '    const bool exact = precise;'),
    ('10 begin: precise on statistics silent', '    FRG_ASSERT(!precise || type_ == VK_QUERY_TYPE_OCCLUSION, "Begin: PRECISE asked of a statistics query");\n', ''),
    ('10 begin: bound one past', '    if (query >= count_)\n    {\n        FRG_ASSERT(query < count_, "Begin: a query past the pool\'s last");', '    if (query > count_)\n    {\n        FRG_ASSERT(query <= count_, "Begin: a query past the pool\'s last");'),
    ('10 begin: past the last recorded', '        FRG_ASSERT(query < count_, "Begin: a query past the pool\'s last");\n        return;', '        FRG_ASSERT(query < count_, "Begin: a query past the pool\'s last");'),
    ('10 end: past the last recorded', '        FRG_ASSERT(query < count_, "End: a query past the pool\'s last");\n        return;', '        FRG_ASSERT(query < count_, "End: a query past the pool\'s last");'),
    ('10 read: no availability slot', '    const uint32_t stride = values_ + 1u;   // the values, then the availability', '    const uint32_t stride = values_;'),
    ('10 read: availability ignored', '        if (at[values_] != 0u) results[q] = std::vector<uint64_t>(at, at + values_);', '        results[q] = std::vector<uint64_t>(at, at + values_);'),
    ('10 read: waits', '                                             VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);\n    if (r != VK_SUCCESS && r != VK_NOT_READY) return Error(ErrorCode::VulkanCallFailed, "vkGetQueryPoolResults", r);\n    std::vector<std::optional<std::vector<uint64_t>>>', '                                             VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT);\n    if (r != VK_SUCCESS && r != VK_NOT_READY) return Error(ErrorCode::VulkanCallFailed, "vkGetQueryPoolResults", r);\n    std::vector<std::optional<std::vector<uint64_t>>>'),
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
for t in ('TestMain', 'TestCraft', 'Test81Queries'):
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
        Path(os.environ['KEEP']).write_text(r.stdout + r.stderr)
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
