# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 106's mutations: each one change to the reference implementation's Lesson 106 code; the tests of
Test106SceneUpdate.cpp must catch every one not marked "(passes)" or "(does not build)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test106SceneUpdate: 4 + 18 = 22 tests) are compiled once, before the loop, at -O0 as
before (the tests' results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces,
so a mutation recompiles only the piece it changed, then everything is linked and run, one mutation at a time.
A name with "sanitize" in it is built as TestEngine.sh's sanitize mode builds on Linux (AddressSanitizer and UBSan): its
refimpl pieces are compiled with those flags (cached apart from the plain ones), and the link has them too; the tests'
objects are the plain ones, as before.
ONLY='name|name' runs only those (with "unchanged"); KEEP=file keeps the whole output of the last run (use with ONLY). python3 /home/you/frgtools/mutcheck.py 106 counts the search
strings without running anything.
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash, a time-out) and took the
tests after it with it; MISSED when nothing failed; BUILD FAILED when it does not compile; "stopped by the sanitizer"
or "reported by the sanitizer" (both CAUGHT) when a sanitized build is stopped, or reports a runtime error, before any
test fails.
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); the first twenty-eight are the
earlier edition's, renamed ("pairs before ranges", which in fact never asked the pairs, is now "pairs never asked"). A
name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading it", and the
run shows that the tests pass. A name ending "(does not build)" breaks a rule the compiler holds."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    ('7 ctor: no clamp', ': objectCount_{objectCount}, framesInFlight_{std::clamp(framesInFlight, 1u, 32u)}, staleSlots_(objectCount, 0u)', ': objectCount_{objectCount}, framesInFlight_{framesInFlight}, staleSlots_(objectCount, 0u)'),
    ('7 mark: sanitize no 32 case', '    staleSlots_[object] = framesInFlight_ == 32u ? ~0u : (1u << framesInFlight_) - 1u;', '    staleSlots_[object] = (1u << framesInFlight_) - 1u;'),
    ('7 mark: one slot', '    staleSlots_[object] = framesInFlight_ == 32u ? ~0u : (1u << framesInFlight_) - 1u;', '    staleSlots_[object] = 1u;'),
    ('7 mark: sanitize no range check', '    if (object >= objectCount_) return false;\n    // Every slot', '    if (object > objectCount_) return false;\n    // Every slot'),
    ('7 stale: sanitize slot unchecked', '    return object < objectCount_ && slot < framesInFlight_ && ((staleSlots_[object] >> slot) & 1u) != 0u;', '    return object < objectCount_ && ((staleSlots_[object] >> slot) & 1u) != 0u;'),
    ('8 take: sanitize slot unchecked', '    if (slot >= framesInFlight_) return ranges;\n', ''),
    ('8 take: clears every slot', '        staleSlots_[o] &= ~(1u << slot);                     // this slot', '        staleSlots_[o] = 0u;                     // this slot'),
    ('8 take: clears nothing', '        staleSlots_[o] &= ~(1u << slot);                     // this slot', '        (void)slot;                     // this slot'),
    ('8 take: merge grows by one object', '            ranges.back().size = (VkDeviceSize(o) + 1u) * objectSize - ranges.back().offset;   // to this object\'s end', '            ranges.back().size += objectSize;   // to this object\'s end'),
    ('8 take: gap off by one', '        if (lastStale >= 0 && int64_t(o) - lastStale - 1 <= int64_t(maxGap))', '        if (lastStale >= 0 && int64_t(o) - lastStale - 1 < int64_t(maxGap))'),
    ('8 take: gap ignored', '        if (lastStale >= 0 && int64_t(o) - lastStale - 1 <= int64_t(maxGap))', '        if (lastStale >= 0 && int64_t(o) - lastStale - 1 <= 0)'),
    ('8 take: offset in objects', '            ranges.push_back({VkDeviceSize(o) * objectSize, objectSize});', '            ranges.push_back({VkDeviceSize(o), objectSize});'),
    ('9 bytes: counts ranges', '    for (const CopyRange& r : ranges) bytes += r.size;', '    for (const CopyRange& r : ranges) bytes += r.size ? 1u : 0u;'),
    ('9 validate: empty silent', '        if (r.size == 0u) problems.push_back("range " + std::to_string(i) + " is empty");', ''),
    ('9 validate: end at size allowed wrong', '        if (r.size > bufferSize || r.offset > bufferSize - r.size)', '        if (r.size > bufferSize || r.offset >= bufferSize - r.size)'),   # was offset + size >= bufferSize, before 11 November
    ('9 validate: touching overlap', '            if (from - a.offset < a.size && from - b.offset < b.size)', '            if (from - a.offset <= a.size && from - b.offset <= b.size)'),   # was from <= to, before 11 November
    ('9 validate: pairs silent', '            if (from - a.offset < a.size && from - b.offset < b.size)', '            if (false)'),   # was if (false) for from < to, before 11 November
    ('7 ctor: no upper clamp', ': objectCount_{objectCount}, framesInFlight_{std::clamp(framesInFlight, 1u, 32u)}, staleSlots_(objectCount, 0u)', ': objectCount_{objectCount}, framesInFlight_{std::max(framesInFlight, 1u)}, staleSlots_(objectCount, 0u)'),
    ('7 stale: object unchecked', '    return object < objectCount_ && slot < framesInFlight_ && ((staleSlots_[object] >> slot) & 1u) != 0u;', '    return slot < framesInFlight_ && ((staleSlots_[object] >> slot) & 1u) != 0u;'),
    ('7 stale: slot unchecked', '    return object < objectCount_ && slot < framesInFlight_ && ((staleSlots_[object] >> slot) & 1u) != 0u;', '    return object < objectCount_ && ((staleSlots_[object] >> slot) & 1u) != 0u;'),
    ('8 take: slot unchecked', '    if (slot >= framesInFlight_) return ranges;\n', ''),
    ('8 take: no first-range guard', '        if (lastStale >= 0 && int64_t(o) - lastStale - 1 <= int64_t(maxGap))', '        if (int64_t(o) - lastStale - 1 <= int64_t(maxGap))'),
    ('9 validate: pairs never asked', '    for (size_t i = 0; i < ranges.size(); ++i)\n        for (size_t j = i + 1; j < ranges.size(); ++j)', '    for (size_t i = 0; i < ranges.size() && false; ++i)\n        for (size_t j = i + 1; j < ranges.size(); ++j)'),
    # Added 11 November, with the test checks that close the gaps the reviews found (B_NOTES, FOR THE MAINTAINER).
    ('9 validate: end wraps', '        if (r.size > bufferSize || r.offset > bufferSize - r.size)   // offset + size > bufferSize, without the sum: it can wrap', '        if (r.offset + r.size > bufferSize)'),
    ('9 validate: overlap wraps', '            if (from - a.offset < a.size && from - b.offset < b.size)\n            {\n                // The shared bytes stop where the first of the two ends: `from` plus the smaller of what each has left.\n                const VkDeviceSize shared = std::min(a.size - (from - a.offset), b.size - (from - b.offset));\n                problems.push_back("ranges " + std::to_string(i) + " and " + std::to_string(j) + " both write bytes " +\n                                   std::to_string(from) + " to " + RangeEnd(from, shared));\n            }', '            const VkDeviceSize to = std::min(a.offset + a.size, b.offset + b.size);\n            if (from < to)\n                problems.push_back("ranges " + std::to_string(i) + " and " + std::to_string(j) + " both write bytes " +\n                                   std::to_string(from) + " to " + std::to_string(to));'),
    ('9 validate: end printed wrapped', '    if (sum >= offset) return std::to_string(sum);                  // no wrap', '    return std::to_string(sum);'),
    ('9 validate: size half dropped', '        if (r.size > bufferSize || r.offset > bufferSize - r.size)   // offset + size > bufferSize, without the sum: it can wrap', '        if (r.offset > bufferSize - r.size)   // offset + size > bufferSize, without the sum: it can wrap'),
    ('9 validate: second range not asked', '            if (from - a.offset < a.size && from - b.offset < b.size)', '            if (from - a.offset < a.size)'),
    # FRG edition (13 November 2026): one for each rule that had none
    # Step 7, "the stale bits start at 0"
    ('7 ctor: every object stale at first', 'staleSlots_(objectCount, 0u)', 'staleSlots_(objectCount, ~0u)'),
    # Step 7, "stale is a bit, not a count": a second mark in one frame must not undo the first
    ('7 mark: a second mark undoes the first', '    staleSlots_[object] = framesInFlight_ == 32u ? ~0u : (1u << framesInFlight_) - 1u;', '    staleSlots_[object] ^= framesInFlight_ == 32u ? ~0u : (1u << framesInFlight_) - 1u;'),
    # Step 7, "a mark after an upload sets the bits again": "already dirty somewhere, nothing to do" is wrong
    ('7 mark: skipped while any slot is stale', '    if (object >= objectCount_) return false;\n    // Every slot', '    if (object >= objectCount_) return false;\n    if (staleSlots_[object] != 0u) return true;\n    // Every slot'),
    # Step 8, "nothing stale is no ranges": every object taken, whether stale or not
    ('8 take: every object taken', '        if (((staleSlots_[o] >> slot) & 1u) == 0u) continue;\n', ''),
    # Step 8, "the objects are walked in increasing order"
    ('8 take: walked backwards', '    for (uint32_t o = 0; o < objectCount_; ++o)\n    {\n        if (((staleSlots_[o] >> slot) & 1u) == 0u) continue;', '    for (uint32_t o = objectCount_; o-- > 0u;)\n    {\n        if (((staleSlots_[o] >> slot) & 1u) == 0u) continue;'),
    # Step 9, "UploadBytes is noexcept, as the header declares it": the compiler refuses a definition without it
    ('9 bytes: noexcept dropped (does not build)', 'VkDeviceSize UploadBytes(const std::vector<CopyRange>& ranges) noexcept\n{', 'VkDeviceSize UploadBytes(const std::vector<CopyRange>& ranges)\n{'),
    # Step 9, "no ranges is no problem": no test hands ValidateRanges an empty list
    ('9 validate: an empty list is a problem (passes)', '    std::vector<std::string> problems;\n    for (size_t i = 0; i < ranges.size(); ++i)\n    {\n        const CopyRange& r = ranges[i];', '    std::vector<std::string> problems;\n    if (ranges.empty()) problems.push_back("no ranges");\n    for (size_t i = 0; i < ranges.size(); ++i)\n    {\n        const CopyRange& r = ranges[i];'),
    # Step 9, "every problem is said, none stops the check": the pairs skipped once a range has a problem
    ('9 validate: pairs skipped after a range problem', '    for (size_t i = 0; i < ranges.size(); ++i)\n        for (size_t j = i + 1; j < ranges.size(); ++j)', '    if (!problems.empty()) return problems;\n    for (size_t i = 0; i < ranges.size(); ++i)\n        for (size_t j = i + 1; j < ranges.size(); ++j)'),
]
# Step 9, "the ranges' problems all come before the pairs'": the two loops of ValidateRanges swapped
_a = REF.index('    for (size_t i = 0; i < ranges.size(); ++i)\n    {\n        const CopyRange& r = ranges[i];')
_b = REF.index('    for (size_t i = 0; i < ranges.size(); ++i)\n        for (size_t j = i + 1; j < ranges.size(); ++j)', _a)
_c = REF.index('    return problems;', _b)
M.append(('9 validate: pairs before ranges', REF[_a:_c], REF[_b:_c] + REF[_a:_b]))
# Fix after review (22 November 2026), Step 9, "the ends are written out exactly": the last digit's carry dropped
M.append(('9 validate: carry dropped', "    return std::to_string(1844674407370955161u + sum / 10u + last / 10u) + char('0' + last % 10u);", "    return std::to_string(1844674407370955161u + sum / 10u) + std::to_string(last);"))
for name, a, b in M: assert REF.count(a) == 1, name

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
V = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
SAN = ['-fsanitize=address,undefined', '-fno-omit-frame-pointer']   # as TestEngine.sh's sanitize mode
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1', 'ASAN_OPTIONS': 'detect_leaks=0'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test106SceneUpdate'):
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(W / f'{t}.o')], cwd=V, check=True)
    TESTS.append(str(W / f'{t}.o'))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src, san):
    try:
        objs = fastref.objects(src, FLAGS + san, cwd=V)      # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or ''))
    b = subprocess.run(['g++', *san, *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=V, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=V, capture_output=True, text=True, env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', ['(timed out)']
    if os.environ.get('KEEP'):                        # KEEP=file: the whole test output of the last run, kept
        Path(os.environ['KEEP']).write_text(r.stdout + r.stderr)
    failed = [l.strip() for l in r.stdout.splitlines() if l.strip().startswith('FAILED')]
    if san and r.returncode != 0 and not failed:
        stop = next((l.strip() for l in r.stderr.splitlines() if 'ERROR: AddressSanitizer' in l or 'runtime error' in l), 'stopped')
        return 'stopped by the sanitizer', [stop[:120]]
    if san and 'runtime error' in r.stderr and not failed:
        said = next(l.strip() for l in r.stderr.splitlines() if 'runtime error' in l)   # UBSan reports and carries on, as in TestEngine's sanitize mode
        return 'reported by the sanitizer', [said[said.index('runtime error'):][:120]]
    passing = next((l.strip() for l in r.stdout.splitlines() if 'passing' in l), '?')
    return passing, failed


p, f = run(REF, [])
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b), SAN if 'sanitize' in name else [])
    if p == 'BUILD FAILED':
        print(f'{name:40s} BUILD FAILED  {f}', flush=True); continue
    if p.endswith('by the sanitizer'):
        print(f'{name:40s} CAUGHT {p}  {f}', flush=True); continue
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2))
    print(f'{name:40s} {("CAUGHT" if whole else "CRASHED") if f or not whole else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
for flags in (FLAGS, FLAGS + SAN):   # this run's objects
    shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(flags) + '|' + str(V)), ignore_errors=True)
