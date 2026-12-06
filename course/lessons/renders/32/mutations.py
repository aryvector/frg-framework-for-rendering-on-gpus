# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 32's mutations: each one a change to the reference engine's Lesson 32 code (refimpl.cpp), a mistake a learner
could make or a rule on the page names. Test32PushDescriptors.cpp must catch every one, except those marked (passes),
which the page names as "checked only by reading it", each with its reason.
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy).
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 32 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). TestEngine.bat
builds every file again on each run. A run still going after LIMIT seconds is ended with taskkill /T /F, and what it
printed up to then is reported. ONLY='name|name' runs only those (a name that matches none runs only "unchanged").
PART=k/n runs every n-th mutation from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string
and stops before any compile. Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count). Under a
mutation whose test crashed, indented, the lines that say how.
The mutations are grouped by the build step whose rules they break (FRG edition, 13 November 2026), each name starting
with the step's number. A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked
only by reading it", and the run shows that the tests pass. Moved to Windows on 4 December 2026, the list of mutations
unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
SRC = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
# (name, [(search, replacement), ...])
M = [
    # ---- Step 10: dynamic buffers counted
    ('10 dynamic: only the uniform type is dynamic', [
        ('return type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC || type == VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC;',
         'return type == VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;')]),
    ('10 count: one offset per binding, not per element', [
        ('count += b.count;                                   // one offset per element of an array binding',
         'count += 1u;')]),
    ('10 stride: rounded down', [
        ('return (size + alignment - 1u) & ~(alignment - 1u);', 'return size & ~(alignment - 1u);')]),
    ('10 stride: an alignment of 0 masked', [
        ('    if (alignment <= 1u)\n        return size;\n    return (size + alignment - 1u)',
         '    if (alignment == 1u)\n        return size;\n    return (size + alignment - 1u)')]),
    # ---- Step 11: the offsets checked
    ('11 offsets: the count message\'s numbers swapped', [
        ('"dynamic offsets: " + std::to_string(offsets.size()) + " given, " + std::to_string(expected) +',
         '"dynamic offsets: " + std::to_string(expected) + " given, " + std::to_string(offsets.size()) +')]),
    ('11 offsets: one offset per binding, not per element', [
        ('        for (uint32_t element = 0u; element < b->count; ++element, ++next)\n            if (alignment > 1u && offsets[next] % alignment != 0u)',
         '        for (uint32_t element = 0u; element < b->count; ++element)\n            if (alignment > 1u && offsets[next + 0u * element] % alignment != 0u)')]),
    ('11 offsets: not sorted (declared order)', [
        ('    std::sort(dynamic.begin(), dynamic.end(),\n              [](const DescriptorBinding* a, const DescriptorBinding* b) { return a->binding < b->binding; });\n    size_t next = 0u;',
         '    size_t next = 0u;')]),
    ('11 offsets: the storage alignment for both types', [
        ('const VkDeviceSize alignment = uniform ? limits.minUniformBufferOffsetAlignment : limits.minStorageBufferOffsetAlignment;',
         'const VkDeviceSize alignment = limits.minStorageBufferOffsetAlignment;')]),
    ('11 offsets: 01972 for both types', [
        ('(uniform ? " (VUID-vkCmdBindDescriptorSets-pDynamicOffsets-01971)"',
         '(false ? " (VUID-vkCmdBindDescriptorSets-pDynamicOffsets-01971)"')]),
    ('11 offsets: going on after the count message', [
        ('        return problems;                                        // which offset is whose is unknown: nothing more to check',
         '        ;')]),
    ('11 offsets: the alignment message without the binding and element', [
        ('" (binding " + std::to_string(b->binding) +\n                                   ", element " + std::to_string(element) + ") is "',
         '" is "')]),
    # ---- Step 12: a set bound with its offsets
    ('12 bind: set index always 0', [
        ('    vkCmdBindDescriptorSets(commandBuffer, bindPoint, layout, setIndex, 1u, &set,\n                            static_cast<uint32_t>(dynamicOffsets.size()), dynamicOffsets.data());',
         '    vkCmdBindDescriptorSets(commandBuffer, bindPoint, layout, 0u * setIndex, 1u, &set,\n                            static_cast<uint32_t>(dynamicOffsets.size()), dynamicOffsets.data());')]),
    ('12 bind: the offsets not passed', [
        ('layout, setIndex, 1u, &set,\n                            static_cast<uint32_t>(dynamicOffsets.size()), dynamicOffsets.data());',
         'layout, setIndex, 1u, &set,\n                            0u * static_cast<uint32_t>(dynamicOffsets.size()), nullptr);')]),
    # ---- Step 13: the push limit, and a push set layout's rules
    ('13 limit: read without asking for the extension (passes)', [
        ('    if (!supported)\n        return 0u;\n    VkPhysicalDevicePushDescriptorPropertiesKHR push{};',
         '    (void)supported;\n    VkPhysicalDevicePushDescriptorPropertiesKHR push{};')]),
    ('13 limit: the structure not chained', [
        ('    properties.pNext = &push;\n    vkGetPhysicalDeviceProperties2(device.PhysicalHandle(), &properties);\n    return push.maxPushDescriptors;',
         '    properties.pNext = nullptr;\n    vkGetPhysicalDeviceProperties2(device.PhysicalHandle(), &properties);\n    return push.maxPushDescriptors;')]),
    ('13 layout: a set layout without the push flag accepted', [
        ('    if ((desc.flags & VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR) == 0u)\n        problems.push_back("the set layout lacks',
         '    if (false)\n        problems.push_back("the set layout lacks')]),
    ('13 layout: the host-only pool flag accepted', [
        ('    if ((desc.flags & VK_DESCRIPTOR_SET_LAYOUT_CREATE_HOST_ONLY_POOL_BIT_EXT) != 0u)\n        problems.push_back("a push set layout cannot also have',
         '    if (false)\n        problems.push_back("a push set layout cannot also have')]),
    ('13 layout: a dynamic buffer accepted', [
        ('const char* what = IsDynamicBuffer(b.type)                          ? "a dynamic buffer',
         'const char* what = false                                           ? "a dynamic buffer')]),
    ('13 layout: partially bound refused too', [
        ('                                                        VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT;\n        if ((b.flags & notForPush) != 0u)',
         '                                                        VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT |\n'
         '                                                        VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT;\n        if ((b.flags & notForPush) != 0u)')]),
    ('13 layout: one descriptor over the limit allowed', [
        ('    if (total > maxPushDescriptors)\n        problems.push_back("the set layout holds "',
         '    if (total > maxPushDescriptors + 1u)\n        problems.push_back("the set layout holds "')]),
    ('13 layout: the total added up in 32 bits (passes)', [
        ('    uint64_t total = 0u;\n    for (const DescriptorBinding& b : desc.bindings)\n    {\n        total += b.count;',
         '    uint32_t total = 0u;\n    for (const DescriptorBinding& b : desc.bindings)\n    {\n        total += b.count;')]),
    # ---- Step 14: the push
    ('14 push: the writes asked about before the pointer', [
        ('    if (push == nullptr)\n    {\n        Error error(ErrorCode::FeatureUnsupported',
         '    if (push == nullptr && !writer.MakeWrites(VK_NULL_HANDLE).empty())\n    {\n        Error error(ErrorCode::FeatureUnsupported')]),
    ('14 push: an empty writer pushed anyway', [
        ('    if (writes.empty())\n    {\n        Error error(ErrorCode::InvalidArgument, "the writer holds no writes',
         '    if (false)\n    {\n        Error error(ErrorCode::InvalidArgument, "the writer holds no writes')]),
    ('14 push: an empty writer refused without a log line (passes)', [
        ('"(VUID-vkCmdPushDescriptorSet-descriptorWriteCount-arraylength)");\n        LogError() << LogCategoryName{"DescriptorWriter"} << error << End();',
         '"(VUID-vkCmdPushDescriptorSet-descriptorWriteCount-arraylength)");')]),
    ('14 push: set number always 0 (passes)', [
        ('    push(commandBuffer, bindPoint, layout, set, static_cast<uint32_t>(writes.size()), writes.data());',
         '    push(commandBuffer, bindPoint, layout, 0u * set, static_cast<uint32_t>(writes.size()), writes.data());')]),
    ('14 push: a device without the extension refused as InvalidArgument', [
        ('Error error(ErrorCode::FeatureUnsupported, "vkCmdPushDescriptorSetKHR is not available',
         'Error error(ErrorCode::InvalidArgument, "vkCmdPushDescriptorSetKHR is not available')]),
    ('14 push: the writes counted as 0', [
        ('    push(commandBuffer, bindPoint, layout, set, static_cast<uint32_t>(writes.size()), writes.data());',
         '    push(commandBuffer, bindPoint, layout, set, 0u * static_cast<uint32_t>(writes.size()), writes.data());')]),
    # ---- Step 15: a copy checked
    ('15 copy: a source binding of count 0 not reported', [
        ('    else if (from->count == 0u)\n        problems.push_back("source binding "',
         '    else if (false)\n        problems.push_back("source binding "')]),
    ('15 copy: a missing destination binding not reported', [
        ('    if (to == nullptr)\n        problems.push_back("the destination set layout has no binding "',
         '    if (false)\n        problems.push_back("the destination set layout has no binding "')]),
    ('15 copy: a copy of no descriptors not reported', [
        ('    if (copy.count == 0u)\n        problems.push_back("a copy of no descriptors");',
         '    if (false)\n        problems.push_back("a copy of no descriptors");')]),
    ('15 copy: the destination asked about only when the source is fine (passes)', [
        ('" has no descriptors (VUID-VkCopyDescriptorSet-srcBinding-12533)");\n    if (to == nullptr)',
         '" has no descriptors (VUID-VkCopyDescriptorSet-srcBinding-12533)");\n    else if (to == nullptr)')]),
    ('15 copy: the source range not checked', [
        ('    if (uint64_t(copy.srcElement) + copy.count > from->count)', '    if (false)')]),
    ('15 copy: the destination range summed in 32 bits (passes)', [
        ('    if (uint64_t(copy.dstElement) + copy.count > to->count)', '    if (uint32_t(copy.dstElement + copy.count) > to->count)')]),
    ('15 copy: the types not compared', [
        ('    if (from->type != to->type)\n        problems.push_back("source binding "',
         '    if (false)\n        problems.push_back("source binding "')]),
    ('15 copy: immutable samplers refused for any type', [
        ('if (to->type == VK_DESCRIPTOR_TYPE_SAMPLER && !to->immutableSamplers.empty())', 'if (!to->immutableSamplers.empty())')]),
    ('15 copy: overlap ignores binding numbers', [
        ('if (sameSet && copy.srcBinding == copy.dstBinding && copy.srcElement', 'if (sameSet && copy.srcElement')]),
    ('15 copy: overlap judged between two sets too', [
        ('if (sameSet && copy.srcBinding == copy.dstBinding && copy.srcElement', 'if (copy.srcBinding == copy.dstBinding && copy.srcElement')]),
    # ---- Step 16: the copy
    ('16 copy: src and dst elements swapped', [
        ('    c.srcArrayElement = copy.srcElement;', '    c.srcArrayElement = copy.dstElement;')]),
    ('16 copy: dstBinding from srcBinding', [
        ('    c.dstBinding = copy.dstBinding;', '    c.dstBinding = copy.srcBinding;')]),
    ('16 copy: one call per copy (passes)', [
        ('        made.push_back(MakeDescriptorCopy(src, dst, copy));\n'
         '    vkUpdateDescriptorSets(device.Handle(), 0u, nullptr, static_cast<uint32_t>(made.size()), made.data());',
         '    {\n        made.push_back(MakeDescriptorCopy(src, dst, copy));\n'
         '        vkUpdateDescriptorSets(device.Handle(), 0u, nullptr, 1u, &made.back());\n    }')]),
]
for name, pairs in M:
    for a, b in pairs: assert SRC.count(a) == 1, (name, SRC.count(a), a[:60])
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)
W = Path(tempfile.mkdtemp(prefix='mut32-'))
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
CRASH = re.compile(r'(?i)crash|exception|violation|divide|0xc0|sigsegv')


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '32'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
    v, p, f, _ = run(SRC)
    print(f'{"unchanged":72s} {p}  {f}', flush=True)
for name, pairs in JOBS:
    text = SRC
    for a, b in pairs: text = text.replace(a, b)
    v, p, f, lines = run(text)
    print(f'{name:72s} {v} {p}  {f}', flush=True)
    show = '.' if os.environ.get('SHOWALL') or v == 'NO COUNT' else \
           CRASH if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f) else None
    if show:
        for l in lines:
            if re.search(show, l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
