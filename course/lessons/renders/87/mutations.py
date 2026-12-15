# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 87's mutations: each one change to the reference engine's Lesson 87 code (refimpl.cpp), a mistake against one
rule of Steps 9 to 13. Test87TransformFeedback.cpp must catch every one, except those marked (passes): the ones the
page says no test can see on the course's GPU ("checked only by reading").
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3, and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the tests that need a GPU.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 87 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt. BASE='FAILED   name|...' gives the unchanged run's failures
to a part that does not run it.
Each search string must occur exactly once in refimpl.cpp.
A mutation is CAUGHT when a test fails or crashes that the unchanged run passed, or the whole run crashes; MISSED when
its failures are only the unchanged run's, or none; WAITS (a function is still to write), NOT BUILT (the mutation itself
is wrong), NO COUNT (no summary line: nothing to count).
Each name starts with the build step whose rule it breaks. Moved to Windows on 15 December 2026, the list of mutations
unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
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
# Lesson 87, Step 11: refimpl.cpp checks a size above the whole buffer on its own (pSizes-02362, a VUID the 1.4.357
# registry does not have: its pOffsets-02363 covers the offset plus the effective size). Mutated only while it is there.
if REF.count(SIZE02362) == 1:
    M.insert(next(i for i, m in enumerate(M) if m[0] == '11 rule: offset + size wraps'),
             ('11 rule: size above the buffer not checked (pSizes-02362)', SIZE02362, '    if (false)\n'))
    M.insert(next(i for i, m in enumerate(M) if m[0] == '11 rule: offset + size wraps'),
             ('11 rule: 02363 also after 02362', '    else if (size != VK_WHOLE_SIZE && (offset > bufferSize',
              '    if (size != VK_WHOLE_SIZE && (offset > bufferSize'))
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut87-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '87'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
