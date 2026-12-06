# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 118's mutations: each one change to the reference implementation's Lesson 118 code; Test118AsMemory.cpp must
catch every one not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test118AsMemory) are compiled once, before the loop, at -O0 as before (the tests' results
do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces, so a mutation recompiles
only the piece it changed, then everything is linked and run, one mutation at a time.
ONLY='name|name' runs only those (with "unchanged"); KEEP=folder writes each run's whole output (stdout, then stderr) to
folder/<name>.txt, so a reason given for a failure can be read in that mutation's own output; python3 /home/you/frgtools/mutcheck.py 118 counts the search
strings without running anything.
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died and took the tests after it with it; MISSED
when nothing failed; BUILD FAILED when it does not compile.
The first twenty-five are the earlier edition's (Steps 8 and 9). The ones starting "10" are for the FRG edition's Step
10, AsBuild (13 November 2026), one for each of its rules. A name ending "(passes)" breaks a rule no test of this lesson
can see on this GPU: the page says "checked only by reading it", and the run shows that the tests pass.
The last two (storage without device-address usage; scratch buffer without the extra alignment) were added on
22 November 2026. mutations.out and mutkeep/ are one run of all 45, on 23 November 2026, after the test descriptions
were reworded: every line of mutations.out came out as it was before (21 and 22 November runs)."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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

for name, a, b in M: assert REF.count(a) == 1, name

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test118AsMemory'):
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
        k = Path(os.environ['KEEP']); k.mkdir(parents=True, exist_ok=True)
        (k / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(r.stdout + '\n--- stderr ---\n' + r.stderr)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s*\d+ of \d+ passing', l)), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]


def verdict(p, f):
    if p == 'BUILD FAILED': return 'BUILD FAILED'
    if p.startswith('TIMED OUT'): return p
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len([x for x in f if x.startswith('FAILED')]) == int(m.group(2))
    if not whole: return 'CRASHED'
    return 'CAUGHT' if f else 'MISSED'


p, f = run(REF)
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')   # 'a|b': run only these, for a quick check
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b), name)
    v = verdict(p, f)
    shown = p.split(".")[0] if v in ('CAUGHT', 'MISSED', 'CRASHED') else ''
    print(f'{name:40s} {v} {shown}  {f}', flush=True)
shutil.rmtree(W)
