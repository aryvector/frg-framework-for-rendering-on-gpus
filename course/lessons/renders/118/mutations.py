# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 118's mutations: each one change to the reference engine's Lesson 118 code (refimpl.cpp), a mistake against
one rule of Steps 8 to 10. Test118AsMemory.cpp must catch every one not marked "(passes)".
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3, and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the tests that need a GPU, with validation layer 1.4.357 and the
tests' messenger, which returns VK_TRUE: the layer skips each call it reports.
A name ending "(passes)" breaks a rule no test of this lesson can see on the course's GPU: the page says "checked only
by reading it", and the run shows that the tests pass.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 118 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt (renders/mutkeep/ is that folder). BASE='FAILED   name|...'
gives the unchanged run's failures to a part that does not run it.
Each search string must occur exactly once in refimpl.cpp.
A mutation is CAUGHT when a test fails or crashes that the unchanged run passed, or the whole run crashes; MISSED when
its failures are only the unchanged run's, or none; WAITS (a function is still to write), NOT BUILT (the mutation
does not compile), NO COUNT (no summary line: nothing to count).
The first twenty-five break a rule of Steps 8 and 9; those whose names start "10" break one of Step 10's.
Moved to Windows on 17 December 2026, the list of 45 mutations unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
M = [
    ('plan: structures end to end', '        storage = AsRoundUp(storage, kAsOffsetAlignment);               // 256, whatever the last structure\'s size\n', ''),
    ('plan: structures at 128', '        storage = AsRoundUp(storage, kAsOffsetAlignment);', '        storage = AsRoundUp(storage, 128u);'),
    ('plan: storage the sum, rounded', '        plan.storageBytes = storage;', '        plan.storageBytes = AsRoundUp(storage, kAsOffsetAlignment);'),
    ('plan: batched shares scratch', '        if (recording == BuildRecording::Batched)                      // a region each, one after another', '        if (recording != BuildRecording::Batched)                      // a region each, one after another'),
    ('plan: scratch not aligned', '            scratch = AsRoundUp(scratch, scratchAlignment);\n', ''),
    ('plan: scratch aligned once', '            scratch = AsRoundUp(scratch, scratchAlignment);', '            if (scratch == 0u) scratch = AsRoundUp(scratch, scratchAlignment);'),
    ('plan: shared scratch the sum', '            plan.scratchBytes = std::max(plan.scratchBytes, b.buildScratch);', '            plan.scratchBytes += b.buildScratch;'),
    ('plan: scratch counts updates', '            scratch += b.buildScratch;', '            scratch += b.updateScratch;'),
    ('plan: zero alignment divides', '    if (alignment == 0u) return value;\n', ''),
    ('validate: no count check', '    if (plan.structureOffsets.size() != n || plan.scratchOffsets.size() != n)', '    if (false)'),
    ('validate: count check goes on', '        return problems;                                               // nothing else can be checked', '        if (plan.structureOffsets.size() < n || plan.scratchOffsets.size() < n) return problems;'),
    ('validate: alignment 0 not 1', '    const VkDeviceSize align = scratchAlignment == 0u ? 1u : scratchAlignment;', '    const VkDeviceSize align = scratchAlignment == 0u ? 2u : scratchAlignment;'),
    ('validate: 256 unchecked', '        if (at % kAsOffsetAlignment != 0u) problems.push_back', '        if (false) problems.push_back'),
    ('validate: end >=', '        if (end > plan.storageBytes)', '        if (end >= plan.storageBytes)'),
    ('validate: scratch alignment unchecked', '        if (sat % align != 0u)', '        if (false)'),
    ('validate: scratch end unchecked', '        if (send > plan.scratchBytes)', '        if (false)'),
    ('validate: structure overlap <=', '            if (from < to) problems.push_back("structures "', '            if (from <= to) problems.push_back("structures "'),
    ('validate: no structure overlap', '            if (from < to) problems.push_back("structures "', '            if (false) problems.push_back("structures "'),
    ('validate: scratch overlap always', '            if (recording != BuildRecording::Batched) continue;       // one at a time, sharing is the plan\n', ''),
    ('validate: scratch overlap never', '            if (sfrom < sto) problems.push_back', '            if (false) problems.push_back'),
    ('validate: overlap bytes wrong', '            const VkDeviceSize from = std::max(plan.structureOffsets[i], plan.structureOffsets[j]);', '            const VkDeviceSize from = std::min(plan.structureOffsets[i], plan.structureOffsets[j]);'),
    ('plan: batched scratch offsets not pushed', '            plan.scratchOffsets.push_back(scratch);', '            (void)0;'),
    ('validate: scratch alignment unchecked one at a time', '        if (sat % align != 0u)', '        if (recording == BuildRecording::Batched && sat % align != 0u)'),
    ('validate: scratch end unchecked one at a time', '        if (send > plan.scratchBytes)', '        if (recording == BuildRecording::Batched && send > plan.scratchBytes)'),
    ("validate: only build 0's pairs checked", '    for (size_t i = 0; i < n; ++i)\n        for (size_t j = i + 1; j < n; ++j)', '    for (size_t i = 0; i < n; ++i)\n        for (size_t j = i + 1; j < n && i == 0u; ++j)'),
    ('10 build: the functions never asked', '    if (!functions.Require("vkCmdBuildAccelerationStructuresKHR"))\n        return Refuse(ErrorCode::NotSupported, "building an acceleration structure needs VK_KHR_acceleration_structure enabled on the device");\n', ''),
    ('10 build: no geometries accepted (passes)', '    if (geometries.empty() || geometries.size() != ranges.size())', '    if (geometries.size() != ranges.size())'),
    ('10 build: a refusal not logged', '    Error error{code, std::move(detail)};\n    LogError() << LogCategoryName{"AccelerationStructure"} << error << End();\n    return error;', '    Error error{code, std::move(detail)};\n    return error;'),
    ('10 build: sizes for one primitive', '    for (const auto& r : ranges) counts.push_back(r.primitiveCount);', '    for (const auto& r : ranges) { (void)r; counts.push_back(1u); }'),
    ('10 build: storage without structure usage', '                       .AddUsage(VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)\n                       .SetMemory(MemoryUsage::DeviceLocal).SetDebugName(debugName)', '                       .AddUsage(VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)\n                       .SetMemory(MemoryUsage::DeviceLocal).SetDebugName(debugName)'),
    ('10 build: scratch without storage usage', '    auto scratch = BufferBuilder().SetSize(sizes.buildScratchSize + alignment)\n                       .AddUsage(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)', '    auto scratch = BufferBuilder().SetSize(sizes.buildScratchSize + alignment)\n                       .AddUsage(VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)'),
    ('10 build: scratch address not aligned', '    info.scratchData.deviceAddress = AlignUp(*scratchAddress, alignment);', '    info.scratchData.deviceAddress = *scratchAddress;'),
    ('10 build: no barriers', '        RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,\n                            VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);\n        const VkAccelerationStructureBuildRangeInfoKHR* first = ranges.data();\n        functions.vkCmdBuildAccelerationStructuresKHR(cb, 1u, &info, &first);\n        RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,\n                            VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);\n', '        const VkAccelerationStructureBuildRangeInfoKHR* first = ranges.data();\n        functions.vkCmdBuildAccelerationStructuresKHR(cb, 1u, &info, &first);\n'),
    ('10 build: the address never asked', '    out.address_ = functions.vkGetAccelerationStructureDeviceAddressKHR(device.Handle(), &where);', '    (void)where;'),
    ('10 class: the structure never destroyed', '        destroy_(device_, structure_, nullptr);           // the structure first; its buffer after, as members go', '        (void)0;           // the structure first; its buffer after, as members go'),
    ('10 class: a move leaves the handle behind', '    : device_{other.device_}, destroy_{other.destroy_}, structure_{std::exchange(other.structure_, VK_NULL_HANDLE)},', '    : device_{other.device_}, destroy_{other.destroy_}, structure_{other.structure_},'),
    ('10 class: a move assignment leaves the handle behind (passes)', '        structure_ = std::exchange(other.structure_, VK_NULL_HANDLE);', '        structure_ = other.structure_;'),
    ('10 bottom: built as a top level', '    return Build(device, allocator, pool, functions, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, parts, ranges,\n                 VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR, debugName);', '    return Build(device, allocator, pool, functions, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, parts, ranges,\n                 VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR, debugName);'),
    ('10 bottom: built for a fast build (passes)', '    return Build(device, allocator, pool, functions, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, parts, ranges,\n                 VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR, debugName);', '    return Build(device, allocator, pool, functions, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, parts, ranges,\n                 VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_BUILD_BIT_KHR, debugName);'),
    ('10 top: no instances not refused', '    if (instances.empty())\n        return Refuse(ErrorCode::InvalidArgument, "a top level needs at least one instance");\n', ''),
    ('10 top: instances without build-input usage', '                     .AddUsage(VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)\n                     .SetMemory(MemoryUsage::HostVisible).Build(device, allocator);', '                     .AddUsage(VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)\n                     .SetMemory(MemoryUsage::HostVisible).Build(device, allocator);'),
    ('10 top: instances not at a multiple of 16', '    const VkDeviceAddress aligned = AlignUp(*address, 16u);', '    const VkDeviceAddress aligned = *address;'),
    ('10 top: one instance counted', '    range.primitiveCount = static_cast<uint32_t>(instances.size());', '    range.primitiveCount = 1u;'),
    ('10 build: storage without device-address usage', '                       .AddUsage(VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT)\n                       .SetMemory(MemoryUsage::DeviceLocal).SetDebugName(debugName)', '                       .AddUsage(VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR)\n                       .SetMemory(MemoryUsage::DeviceLocal).SetDebugName(debugName)'),
    ('10 build: scratch buffer without the extra alignment (passes)', '    auto scratch = BufferBuilder().SetSize(sizes.buildScratchSize + alignment)', '    auto scratch = BufferBuilder().SetSize(sizes.buildScratchSize)'),
]

for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut118-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '118'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
    print(f'{"unchanged":44s} {p}  {f}', flush=True)
for name, a, b in JOBS:
    v, p, f, lines = run(REF.replace(a, b))
    if KEEP:
        (KEEP / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(
            ''.join(l.replace(str(W), '<copy>') + '\n' for l in lines), encoding='utf-8')
    print(f'{name:44s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
