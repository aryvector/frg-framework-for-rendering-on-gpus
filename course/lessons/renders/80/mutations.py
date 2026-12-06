# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 80's mutations: each one change to the reference engine's Lesson 80 code; Test80Timestamps.cpp must catch
every one not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test80Timestamps) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run,
one mutation at a time. The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation).
ONLY='name|name' runs only those (with "unchanged"); DRYRUN=1 only counts the search strings
KEEP=dir keeps each run's whole test output in dir, one file a mutation (to see why a test failed).
(python3 /home/you/frgtools/mutcheck.py 80 does the same without running anything).
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash) and took the tests after
it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
A name ending "(passes)" breaks a rule no test of this lesson can see on the course's GPU (lavapipe: 1 ns a tick, 64
valid bits, commands run one after another): the page says "checked only by reading it", and the run shows that the
tests pass. The two shifts ("a 32-bit 1", "64 bits shifted too") are undefined behaviour in C++: what they give is what
this compiler at -O0 on x86-64 gives. The last six were added for the FRG edition (13 November 2026), one for each rule
that had none."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    ('elapsed: no mask', '    const uint64_t delta = ((end & mask) - (begin & mask)) & mask;   // modulo 2^validBits: a wrap in between still counts', '    const uint64_t delta = end - begin;'),
    ('elapsed: wrap not masked', '    const uint64_t delta = ((end & mask) - (begin & mask)) & mask;   // modulo 2^validBits: a wrap in between still counts', '    const uint64_t delta = (end & mask) - (begin & mask);'),
    ('elapsed: mask one bit short', '    const uint64_t mask = props.validBits >= 64u ? ~0ull : (1ull << props.validBits) - 1ull;', '    const uint64_t mask = props.validBits >= 64u ? ~0ull : (1ull << (props.validBits - 1u)) - 1ull;'),
    ('elapsed: period ignored', '    return double(delta) * double(props.period);', '    return double(delta);'),
    ('props: family not checked', '    if (queueFamily >= count)\n        return Error(ErrorCode::InvalidArgument, "queue family " + std::to_string(queueFamily) + " does not exist");', ''),
    ('props: zero bits accepted (passes)', '    if (families[queueFamily].timestampValidBits == 0u)\n        return Error(ErrorCode::FeatureUnsupported, "queue family " + std::to_string(queueFamily) + " writes no timestamps");', ''),
    ('props: bits always 64 (passes)', '    return TimestampProperties{properties.limits.timestampPeriod, families[queueFamily].timestampValidBits};', '    return TimestampProperties{properties.limits.timestampPeriod, 64u};'),
    ('props: period 1 (passes)', '    return TimestampProperties{properties.limits.timestampPeriod, families[queueFamily].timestampValidBits};', '    return TimestampProperties{1.0f, families[queueFamily].timestampValidBits};'),
    ('create: zero accepted', '    if (regions == 0u) return Error(ErrorCode::InvalidArgument, "a timer of 0 regions");', ''),
    ('create: one query a region', '    info.queryCount = 2u * regions;   // a begin and an end for each region', '    info.queryCount = regions + 1u;'),
    ('create: regions not kept', '    timer.regions_ = regions;\n', ''),
    ('create: props not kept (passes)', '    timer.props_ = props;\n', ''),
    ('reset: half', '    vkCmdResetQueryPool(cmd, pool_.Get(), 0u, 2u * regions_);', '    vkCmdResetQueryPool(cmd, pool_.Get(), 0u, regions_);'),
    ('begin: wrong query', '    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, pool_.Get(), 2u * region);', '    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, pool_.Get(), region);'),
    ('end: same query as begin+0', '    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, pool_.Get(), 2u * region + 1u);', '    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, pool_.Get(), 2u * (region + 1u) % (2u * regions_));'),
    ('end: at top of pipe (passes)', '    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, pool_.Get(), 2u * region + 1u);', '    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, pool_.Get(), 2u * region + 1u);'),
    ('begin: no check', '    FRG_ASSERT(region < regions_, "a region past the timer\'s last");\n    if (region >= regions_) return;   // past the pool: nothing recorded, under a handler that lets the program go on\n    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT', '    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT'),
    ('end: recorded past the last', '    if (region >= regions_) return;   // past the pool: nothing recorded, under a handler that lets the program go on\n    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT', '    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT'),
    ('read: waits (passes)', 'words.data(), 2u * sizeof(uint64_t),\n                                             VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT);\n    if (r != VK_SUCCESS && r != VK_NOT_READY)', 'words.data(), 2u * sizeof(uint64_t),\n                                             VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WITH_AVAILABILITY_BIT | VK_QUERY_RESULT_WAIT_BIT);\n    if (r != VK_SUCCESS && r != VK_NOT_READY)'),
    ('read: not ready an error', '    if (r != VK_SUCCESS && r != VK_NOT_READY) return Error(ErrorCode::VulkanCallFailed, "vkGetQueryPoolResults", r);\n    std::vector<std::optional<double>> times(regions_);', '    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkGetQueryPoolResults", r);\n    std::vector<std::optional<double>> times(regions_);'),
    ('read: availability of begin only', '        if (begin[1] != 0u && end[1] != 0u) times[k] = ElapsedNanoseconds(begin[0], end[0], props_);', '        if (begin[1] != 0u) times[k] = ElapsedNanoseconds(begin[0], end[0], props_);'),
    ('read: availability ignored', '        if (begin[1] != 0u && end[1] != 0u) times[k] = ElapsedNanoseconds(begin[0], end[0], props_);', '        times[k] = ElapsedNanoseconds(begin[0], end[0], props_);'),
    ('read: begin and end swapped', '        if (begin[1] != 0u && end[1] != 0u) times[k] = ElapsedNanoseconds(begin[0], end[0], props_);', '        if (begin[1] != 0u && end[1] != 0u) times[k] = ElapsedNanoseconds(end[0], begin[0], props_);'),
    ('timings: zero allowed', '        if (region.nanoseconds <= 0.0)', '        if (region.nanoseconds < 0.0)'),
    ('timings: frame itself too long', '        else if (region.nanoseconds > frameNanoseconds)', '        else if (region.nanoseconds >= frameNanoseconds)'),
    ('timings: long not checked', '        else if (region.nanoseconds > frameNanoseconds)', '        else if (false)'),
    ('smooth: first from zero', '    if (!previous) return sample;   // nothing to blend with', '    if (!previous) return alpha * sample;'),
    ('smooth: weights swapped', '    return *previous + alpha * (sample - *previous);', '    return sample + alpha * (*previous - sample);'),
    # ---- added for the FRG edition (13 November 2026): one for each rule that had none
    ('elapsed: a 32-bit 1', '    const uint64_t mask = props.validBits >= 64u ? ~0ull : (1ull << props.validBits) - 1ull;', '    const uint64_t mask = props.validBits >= 64u ? ~0ull : (1u << props.validBits) - 1ull;'),
    ('elapsed: 64 bits shifted too', '    const uint64_t mask = props.validBits >= 64u ? ~0ull : (1ull << props.validBits) - 1ull;', '    const uint64_t mask = (1ull << props.validBits) - 1ull;'),
    ('create: a failure not returned (passes)', '    if (r != VK_SUCCESS) return Error(ErrorCode::VulkanCallFailed, "vkCreateQueryPool", r);\n    GpuTimer timer;', '    (void)r;\n    GpuTimer timer;'),
    ('deleter: no device check (passes)', 'void GpuTimer::PoolDeleter::operator()(VkQueryPool handle) const noexcept\n{\n    if (handle != VK_NULL_HANDLE && owner != VK_NULL_HANDLE)', 'void GpuTimer::PoolDeleter::operator()(VkQueryPool handle) const noexcept\n{\n    if (handle != VK_NULL_HANDLE)'),
    ('begin: at bottom of pipe (passes)', '    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, pool_.Get(), 2u * region);', '    vkCmdWriteTimestamp2(cmd, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, pool_.Get(), 2u * region);'),
    ('read: one entry too many', '        if (begin[1] != 0u && end[1] != 0u) times[k] = ElapsedNanoseconds(begin[0], end[0], props_);\n    }\n    return times;', '        if (begin[1] != 0u && end[1] != 0u) times[k] = ElapsedNanoseconds(begin[0], end[0], props_);\n    }\n    times.push_back(std::nullopt);\n    return times;'),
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
for t in ('TestMain', 'TestCraft', 'Test80Timestamps'):
    o = W / f'{t}.o'
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(o)], cwd=FRG, check=True)
    TESTS.append(str(o))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src, name='unchanged'):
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
    if os.environ.get('KEEP'):
        Path(os.environ['KEEP']).mkdir(parents=True, exist_ok=True)
        (Path(os.environ['KEEP']) / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(r.stdout + r.stderr)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s*\d+ of \d+ passing', l)), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith('FAILED')]


def verdict(p, f):
    if p == 'BUILD FAILED': return 'BUILD FAILED'
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2)) and 'not run' not in p
    if not whole: return 'CRASHED'
    return 'CAUGHT' if f else 'MISSED'


p, f = run(REF)
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')   # 'a|b': run only these, for a quick check
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b), name)
    v = verdict(p, f)
    print(f'{name:40s} {v} {p.split(".")[0] if v != "BUILD FAILED" else ""}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(FRG)), ignore_errors=True)   # this run's objects
