# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 84's mutations: each one change to the reference engine's Lesson 84 code; Test84Conditional.cpp must catch every
one not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test84Conditional: 4 + 8 = 12 tests) are compiled once, before the loop, at -O0 as before
(the tests' results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces, so a
mutation recompiles only the piece it changed, then everything is linked and run, one mutation at a time.
ONLY='name|name' runs only those (with "unchanged"); KEEP=file keeps the whole test output of every run in file, one after another; REPEAT=n runs each mutation n times; DRYRUN=1 only counts the search strings
(python3 /home/you/frgtools/mutcheck.py 84 does the same without running anything).
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test that
ran: a test skipped for want of conditional rendering is not counted); CRASHED when tests are missing from the count,
because the process died (an abort, a crash, a time-out) and took the tests after it with it; MISSED when nothing failed;
BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); the first twenty-one are the
earlier edition's, renamed. A name ending "(passes)" breaks a rule no test of this lesson can see on the course's GPU: the
page says "checked only by reading it", and the run shows that the tests pass. A name ending "(timing)" is caught or
missed as the GPU's timing falls: nowait.out holds REPEAT=10 runs of it alone."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
COPY = '    vkCmdCopyQueryPoolResults(cmd, pool, query, 1u, predicate, offset, 4u, VK_QUERY_RESULT_WAIT_BIT);'
ROOM = '    if (offset > bufferSize || bufferSize - offset < 4u)   // no 32-bit value fits from the offset'
M = [
    ('7 support: extension never found', '        if (std::strcmp(e.extensionName, VK_EXT_CONDITIONAL_RENDERING_EXTENSION_NAME) == 0) support.extension = true;', '        (void)e;'),
    ('7 support: inherited from the other', '    support.inheritedConditionalRendering = conditional.inheritedConditionalRendering == VK_TRUE;', '    support.inheritedConditionalRendering = conditional.conditionalRendering == VK_TRUE;'),
    ('7 support: features never read', '    support.conditionalRendering = conditional.conditionalRendering == VK_TRUE;', ''),
    ('7 executes: inverted ignored', '    return (predicate != 0u) != inverted;   // the flag turns the test round', '    return predicate != 0u;'),
    ('7 executes: low bit only', '    return (predicate != 0u) != inverted;   // the flag turns the test round', '    return ((predicate & 1u) != 0u) != inverted;'),
    ('8 predicate: usage not checked', '    if ((usage & VK_BUFFER_USAGE_CONDITIONAL_RENDERING_BIT_EXT) == 0u)', '    if (false)'),
    ('8 predicate: offset not checked', '    if (offset % 4u != 0u)\n        problems.push_back("an offset of " + std::to_string(offset) + ", not a multiple of 4 "\n                           "(VUID-VkConditionalRenderingBeginInfoEXT-offset-01984)");', '    if (false)\n        problems.push_back("an offset of " + std::to_string(offset) + ", not a multiple of 4 "\n                           "(VUID-VkConditionalRenderingBeginInfoEXT-offset-01984)");'),
    ('8 predicate: end strict', ROOM, '    if (offset > bufferSize || bufferSize - offset <= 4u)'),
    ('8 predicate: end only past', ROOM, '    if (offset >= bufferSize)'),
    ('8 predicate: copy usage not checked', '    if (writtenByCopy && (usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) == 0u)', '    if (false)'),
    ('8 predicate: copy usage always checked', '    if (writtenByCopy && (usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) == 0u)', '    if ((usage & VK_BUFFER_USAGE_TRANSFER_DST_BIT) == 0u)'),
    ('7 support: features asked without the extension (passes)', '    if (!support.extension) return support;\n    VkPhysicalDeviceConditionalRenderingFeaturesEXT conditional{};', '    VkPhysicalDeviceConditionalRenderingFeaturesEXT conditional{};'),
    ('9 load: only begin checked (passes)', '    if (out.begin_ == nullptr || out.end_ == nullptr)\n        return Error', '    if (out.begin_ == nullptr)\n        return Error'),
    ('9 begin: no null guard (passes)', '        FRG_ASSERT(begin_ != nullptr, "ConditionalRendering::Begin on an object Load did not make");\n        return;', '        FRG_ASSERT(begin_ != nullptr, "ConditionalRendering::Begin on an object Load did not make");'),
    ('9 end: no null guard (passes)', '        FRG_ASSERT(end_ != nullptr, "ConditionalRendering::End on an object Load did not make");\n        return;', '        FRG_ASSERT(end_ != nullptr, "ConditionalRendering::End on an object Load did not make");'),
    ('9 load: no check', '    if (out.begin_ == nullptr || out.end_ == nullptr)\n        return Error', '    if (false)\n        return Error'),
    ('9 begin: inverted ignored', '    info.flags = inverted ? VkConditionalRenderingFlagsEXT(VK_CONDITIONAL_RENDERING_INVERTED_BIT_EXT) : 0u;', '    info.flags = 0u;'),
    ('9 begin: offset 0', '    info.offset = offset;\n    info.flags', '    info.offset = 0u;\n    info.flags'),
    ('10 copy: no wait (timing)', COPY, COPY.replace('VK_QUERY_RESULT_WAIT_BIT', '0u')),
    ('10 copy: offset 0', COPY, COPY.replace('predicate, offset,', 'predicate, 0u,')),
    ('10 copy: no barrier (passes)', '    barrier.dstAccessMask = VK_ACCESS_2_CONDITIONAL_RENDERING_READ_BIT_EXT;\n    VkDependencyInfo dependency{};\n    dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;\n    dependency.memoryBarrierCount = 1u;\n    dependency.pMemoryBarriers = &barrier;\n    vkCmdPipelineBarrier2(cmd, &dependency);\n}', '    barrier.dstAccessMask = VK_ACCESS_2_CONDITIONAL_RENDERING_READ_BIT_EXT;\n    VkDependencyInfo dependency{};\n    dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;\n    dependency.memoryBarrierCount = 1u;\n    dependency.pMemoryBarriers = &barrier;\n    (void)dependency;\n}'),
    # FRG edition: one for each rule that had none
    ('7 support: feature structure without its sType', '    conditional.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CONDITIONAL_RENDERING_FEATURES_EXT;\n', ''),
    ('8 predicate: room without the past-the-end test', ROOM, '    if (bufferSize - offset < 4u)'),
    ('8 predicate: stops at the first problem', '"(VUID-VkConditionalRenderingBeginInfoEXT-buffer-01982)");\n', '"(VUID-VkConditionalRenderingBeginInfoEXT-buffer-01982)");\n    if (!problems.empty()) return problems;\n'),
    ('8 predicate: no numbers in the text (passes)', '"an offset of " + std::to_string(offset) + ", not a multiple of 4 "\n                           "(VUID-VkConditionalRenderingBeginInfoEXT-offset-01984)"', '"an offset that is not a multiple of 4 "\n                           "(VUID-VkConditionalRenderingBeginInfoEXT-offset-01984)"'),
    ('9 end: records nothing', 'Load did not make");\n        return;\n    }\n    end_(cmd);', 'Load did not make");\n        return;\n    }\n    (void)cmd;'),
    ('10 copy: 64-bit', COPY, COPY.replace('VK_QUERY_RESULT_WAIT_BIT', 'VK_QUERY_RESULT_WAIT_BIT | VK_QUERY_RESULT_64_BIT')),
    # phase B: the feature structure without its sType is caught by the comparison, not by the layer; this one by the layer
    ('7 support: features2 without its sType', '    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;\n    features.pNext = &conditional;\n', '    features.pNext = &conditional;\n'),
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
for t in ('TestMain', 'TestCraft', 'Test84Conditional'):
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
    if os.environ.get('KEEP'):                        # KEEP=file: the whole test output of each run, kept
        with open(os.environ['KEEP'], 'a') as k: k.write(r.stdout + r.stderr + '\n======== end of a run\n')
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if 'passing' in l), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith('FAILED')]


p, f = run(REF)
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in [m for m in M for _ in range(int(os.environ.get('REPEAT', '1')))]:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    if p == 'BUILD FAILED':
        print(f'{name:40s} BUILD FAILED  {f}', flush=True); continue
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2))
    print(f'{name:40s} {("CAUGHT" if whole else "CRASHED") if f or not whole else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(V)), ignore_errors=True)   # this run's objects
