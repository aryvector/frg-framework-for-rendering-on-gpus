# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 87's mutations: each one change to the reference engine's Lesson 87 code; Test87TransformFeedback.cpp must catch
every one not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test87TransformFeedback: 4 + 10 = 14 tests) are compiled once, before the loop, at -O0 as
before (the tests' results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces,
so a mutation recompiles only the piece it changed, then everything is linked and run, one mutation at a time.
ONLY='name|name' runs only those (with "unchanged"); KEEP=file keeps the whole test output of the last run; DRYRUN=1 only counts the search strings
(python3 /home/you/frgtools/mutcheck.py 87 does the same without running anything).
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test that
ran: a test skipped for want of transform feedback is not counted); CRASHED when tests are missing from the count,
because the process died (an abort, a crash, a time-out) and took the tests after it with it; MISSED when nothing failed;
BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); the first thirty-eight are the
earlier edition's, renamed. A name ending "(passes)" breaks a rule no test of this lesson can see on the course's GPU: the
page says "checked only by reading it", and the run shows that the tests pass."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
TAIL = '(size != VK_WHOLE_SIZE && (offset > bufferSize || size > bufferSize - offset))   // offset + size, without wrapping'
SIZE02362 = '    if (size != VK_WHOLE_SIZE && size > bufferSize)\n'
M = [
    ('9 support: extension never found', '        if (std::strcmp(e.extensionName, VK_EXT_TRANSFORM_FEEDBACK_EXTENSION_NAME) == 0) support.extension = true;', '        (void)e;'),
    ('9 support: features read without the extension (passes)', '    if (!support.extension) return support;\n    VkPhysicalDeviceTransformFeedbackFeaturesEXT', '    VkPhysicalDeviceTransformFeedbackFeaturesEXT'),
    ('9 support: stride from the buffer size', '    support.maxBufferDataStride = properties.maxTransformFeedbackBufferDataStride;', '    support.maxBufferDataStride = uint32_t(properties.maxTransformFeedbackBufferSize);'),
    ('9 support: draw from the queries (passes)', '    support.draw = properties.transformFeedbackDraw == VK_TRUE;', '    support.draw = properties.transformFeedbackQueries == VK_TRUE;'),
    ('10 per primitive: line strip as 1', '        case VK_PRIMITIVE_TOPOLOGY_LINE_LIST:\n        case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP: return 2u;', '        case VK_PRIMITIVE_TOPOLOGY_LINE_LIST: return 2u;\n        case VK_PRIMITIVE_TOPOLOGY_LINE_STRIP: return 1u;'),
    ('10 per primitive: adjacency as 3', '        default: return 0u;                                    // adjacency and patches: not captured here', '        default: return 3u;'),
    ('10 bytes: the draw vertices, not its primitives', '    return VkDeviceSize(PrimitiveCount(topology, vertexCount)) * CapturedVerticesPerPrimitive(topology) * stride;', '    return CapturedVerticesPerPrimitive(topology) == 0u ? 0u : VkDeviceSize(vertexCount) * stride;'),
    ('10 bytes: in 32 bits', '    return VkDeviceSize(PrimitiveCount(topology, vertexCount)) * CapturedVerticesPerPrimitive(topology) * stride;', '    return VkDeviceSize(PrimitiveCount(topology, vertexCount) * CapturedVerticesPerPrimitive(topology) * stride);'),
    ('10 fit: vertices, not primitives', '    const VkDeviceSize fit = room / primitiveBytes;                // whole primitives only', '    const VkDeviceSize fit = room / stride / 1u;'),
    ('10 fit: part of one counted', '    const VkDeviceSize fit = room / primitiveBytes;                // whole primitives only', '    const VkDeviceSize fit = (room + primitiveBytes - 1u) / primitiveBytes;'),
    ('10 byte count: no max', '    if (vertexStride == 0u || counterOffset >= counterValue) return 0u;   // max(0, ...) before the division', '    if (vertexStride == 0u) return 0u;'),
    ('10 byte count: offset ignored', '    return (counterValue - counterOffset) / vertexStride;', '    return counterValue / vertexStride;'),
    ('11 rule: binding not checked', '    if (binding >= support.maxBuffers)', '    if (false)'),
    ('11 rule: binding past the limit only', '    if (binding >= support.maxBuffers)', '    if (binding > support.maxBuffers)'),
    ('11 rule: usage not checked', '    if ((usage & VK_BUFFER_USAGE_TRANSFORM_FEEDBACK_BUFFER_BIT_EXT) == 0u)', '    if (false)'),
    ('11 rule: alignment not checked', '    if (offset % 4u != 0u)\n        problems.push_back("an offset of " + std::to_string(offset) + ", not a multiple of 4 "\n                           "(VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02359)");', '    if (false)\n        problems.push_back("an offset of " + std::to_string(offset) + ", not a multiple of 4 "\n                           "(VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02359)");'),
    ('11 rule: offset at the end allowed', '    if (offset >= bufferSize)', '    if (offset > bufferSize)'),
    ('11 rule: offset + size wraps', TAIL, '(size != VK_WHOLE_SIZE && offset + size > bufferSize)'),
    ('11 rule: offset + size not checked', TAIL, '(false)'),
    ('12 load: no check', '    if (!out.bind_ || !out.begin_ || !out.end_ || !out.beginQuery_ || !out.endQuery_ || !out.drawByteCount_)', '    if (false)'),
    ('12 bind: size ignored', '    bind_(cmd, binding, 1u, &buffer, &offset, &size);', '    const VkDeviceSize whole = VK_WHOLE_SIZE;\n    bind_(cmd, binding, 1u, &buffer, &offset, &whole);'),
    ('12 begin: never resumes', '    else begin_(cmd, 0u, 1u, &resumeFrom, &resumeOffset);                    // binding 0 continues from the counter', '    else begin_(cmd, 0u, 0u, nullptr, nullptr);'),
    ('12 end: counter never written', '    else end_(cmd, 0u, 1u, &counter, &counterOffset);', '    else end_(cmd, 0u, 0u, nullptr, nullptr);'),
    ('12 query: never begun', '    beginQuery_(cmd, pool, query, 0u, stream);', '    (void)cmd; (void)pool; (void)query; (void)stream;'),
    ('12 draw: stride and offset swapped', '    drawByteCount_(cmd, 1u, 0u, counter, counterOffset, bytesBefore, vertexStride);', '    drawByteCount_(cmd, 1u, 0u, counter, counterOffset, vertexStride, bytesBefore == 0u ? 16u : bytesBefore);'),
    ('13 barrier: no source (passes)', '    barrier.srcStageMask = VK_PIPELINE_STAGE_2_TRANSFORM_FEEDBACK_BIT_EXT;\n    barrier.srcAccessMask = VK_ACCESS_2_TRANSFORM_FEEDBACK_WRITE_BIT_EXT | VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT;', '    barrier.srcStageMask = VK_PIPELINE_STAGE_2_NONE;\n    barrier.srcAccessMask = 0u;'),
    ('13 barrier: no counter read (passes)', '                            VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_READ_BIT_EXT |\n                            VK_ACCESS_2_TRANSFORM_FEEDBACK_WRITE_BIT_EXT', '                            VK_ACCESS_2_TRANSFORM_FEEDBACK_WRITE_BIT_EXT'),
    ('13 barrier: no indirect read (passes)', '    barrier.dstAccessMask = VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT |', '    barrier.dstAccessMask = VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT |'),
    ('9 support: geometryStreams from the other feature (passes)', '    support.geometryStreams = features.geometryStreams == VK_TRUE;', '    support.geometryStreams = features.transformFeedback == VK_TRUE;'),
    ('10 bytes: count x per primitive in 32 bits', '    return VkDeviceSize(PrimitiveCount(topology, vertexCount)) * CapturedVerticesPerPrimitive(topology) * stride;', '    return VkDeviceSize(PrimitiveCount(topology, vertexCount) * CapturedVerticesPerPrimitive(topology)) * stride;'),
    ('10 fit: no clamp, cut to 32 bits', '    return fit > 0xFFFFFFFFu ? 0xFFFFFFFFu : uint32_t(fit);', '    return uint32_t(fit);'),
    ('12 bind: binding ignored', '    bind_(cmd, binding, 1u, &buffer, &offset, &size);', '    bind_(cmd, 0u, 1u, &buffer, &offset, &size);'),
    ('12 bind: offset ignored', '    bind_(cmd, binding, 1u, &buffer, &offset, &size);', '    const VkDeviceSize zero = 0u;\n    bind_(cmd, binding, 1u, &buffer, &zero, &size);'),
    ('12 begin: resume offset ignored', '    else begin_(cmd, 0u, 1u, &resumeFrom, &resumeOffset);                    // binding 0 continues from the counter', '    else begin_(cmd, 0u, 1u, &resumeFrom, nullptr);'),
    ('12 end: counter offset ignored', '    else end_(cmd, 0u, 1u, &counter, &counterOffset);', '    else end_(cmd, 0u, 1u, &counter, nullptr);'),
    ('12 query: stream as the flags', '    beginQuery_(cmd, pool, query, 0u, stream);', '    beginQuery_(cmd, pool, query, stream, 0u);'),
    ('12 draw: both offsets ignored', '    drawByteCount_(cmd, 1u, 0u, counter, counterOffset, bytesBefore, vertexStride);', '    drawByteCount_(cmd, 1u, 0u, counter, 0u, 0u, vertexStride);'),
    # FRG edition: one for each rule that had none
    ('9 support: feature structure without its sType', '    features.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TRANSFORM_FEEDBACK_FEATURES_EXT;\n', ''),
    ('10 fit: no guard for a primitive of 0 bytes', '    if (primitiveBytes == 0u) return 0u;\n', ''),
    ('11 rule: stops at the first problem', '" (VUID-vkCmdBindTransformFeedbackBuffersEXT-firstBinding-02356)");\n', '" (VUID-vkCmdBindTransformFeedbackBuffersEXT-firstBinding-02356)");\n    if (!problems.empty()) return problems;\n'),
    ('11 rule: exactly to the end refused', TAIL, TAIL.replace('size > bufferSize - offset', 'size >= bufferSize - offset')),
    ('11 rule: no numbers in the text (passes)', '"an offset of " + std::to_string(offset) + ", not a multiple of 4 "\n                           "(VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02359)"', '"an offset that is not a multiple of 4 "\n                           "(VUID-vkCmdBindTransformFeedbackBuffersEXT-pOffsets-02359)"'),
    ('13 barrier: no vertex read (passes)', '    barrier.dstAccessMask = VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT | VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT |', '    barrier.dstAccessMask = VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT |'),
    ('13 barrier: no write after write (passes)', '                            VK_ACCESS_2_TRANSFORM_FEEDBACK_WRITE_BIT_EXT | VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT |\n                            VK_ACCESS_2_HOST_READ_BIT;', '                            VK_ACCESS_2_HOST_READ_BIT;'),
    ('13 barrier: no host read (passes)', '                            VK_ACCESS_2_TRANSFORM_FEEDBACK_WRITE_BIT_EXT | VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT |\n                            VK_ACCESS_2_HOST_READ_BIT;', '                            VK_ACCESS_2_TRANSFORM_FEEDBACK_WRITE_BIT_EXT | VK_ACCESS_2_TRANSFORM_FEEDBACK_COUNTER_WRITE_BIT_EXT;'),
]
# Lesson 87, Step 11: refimpl.cpp has a size check of its own (1.3.275's pSizes-02362) until the proposed edit removes it
# (1.4.357 has no such rule: pOffsets-02363 covers offset plus effective size). Mutated only while it is there.
if REF.count(SIZE02362) == 1:
    M.insert(next(i for i, m in enumerate(M) if m[0] == '11 rule: offset + size wraps'),
             ('11 rule: size above the buffer not checked (1.3.275 pSizes-02362)', SIZE02362, '    if (false)\n'))
    M.insert(next(i for i, m in enumerate(M) if m[0] == '11 rule: offset + size wraps'),
             ('11 rule: 02363 also after 02362', '    else if (size != VK_WHOLE_SIZE && (offset > bufferSize',
              '    if (size != VK_WHOLE_SIZE && (offset > bufferSize'))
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
for t in ('TestMain', 'TestCraft', 'Test87TransformFeedback'):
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
