# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 106's mutations: each one change to the reference engine's Lesson 106 code (refimpl.cpp); the tests of
Test106SceneUpdate.cpp must catch every one not marked "(passes)" or "(does not build)".
    python mutations.py <your course folder> <reference folder> > mutations.out      (in a shell where cl runs)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357,
shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, with cl and TestEngine.bat's flags.
The tests (TestMain.cpp, TestCraft.cpp and Test106SceneUpdate.cpp: 4 + 18 = 22 tests) are compiled once, before the
loop, against the reference's headers copied over the course's; each mutation compiles the changed refimpl.cpp again,
links, and runs the tests. A name with "sanitize" in it is built as `TestEngine.bat 106 sanitize` builds (cl's
/fsanitize=address, the tests compiled the same way). MSVC has AddressSanitizer only, no UBSan: a shift by 32 or more
is not reported by it, so the three "sanitize" mutations that shift by 32 are caught, or not, by the tests alone.
In cmd, `set "ONLY=name|name"` first runs only those (with "unchanged"); `set KEEP=folder` keeps the whole test output
of each run there, one file a mutation (its name, each run of other characters made one "_", then .out).
Verdicts: CAUGHT when a test fails, the sanitizer stops the run, or the program ends before the tests' summary (its exit
code and last line printed); CRASHED when a test is reported CRASHED; MISSED when every test passed; BUILD FAILED when
it does not compile. Each name starts with the build step whose rule it breaks. A name ending "(passes)" breaks a rule
no test of this lesson can see: the page says "checked only by reading it", and the run shows that the tests pass. A
name ending "(does not build)" breaks a rule the compiler holds. "7 stale: object unchecked" reads past the end of a
vector in an ordinary build: what lies there decides whether a test fails; its "sanitize" copy shows the read."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path(sys.argv[2])
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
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
# Windows (17 December 2026): "7 stale: object unchecked" passed every test in an ordinary build here; the same, built
# as `TestEngine.bat 106 sanitize` builds
M.append(('7 stale: sanitize object unchecked', '    return object < objectCount_ && slot < framesInFlight_ && ((staleSlots_[object] >> slot) & 1u) != 0u;', '    return slot < framesInFlight_ && ((staleSlots_[object] >> slot) & 1u) != 0u;'))
for name, a, b in M: assert REF.count(a) == 1, name


SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='mut106-'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')                  # TestMain.cpp reads Progress.hpp
shutil.copytree(H / 'include', W / 'frg' / 'include', dirs_exist_ok=True)       # the reference's headers over the course's
F = W / 'frg'
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
         '/external:I', 'third_party', '/external:W0', '/DFRG_HAS_SHADERC=1',          # TestEngine.bat's, with shaderc
         '/I', 'include', '/I', 'third_party', '/I', 'tests', '/I', SDK + '\\Include']
SAN = ['/fsanitize=address']                          # as TestEngine.bat's sanitize mode
LINK = ['/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib']
env = {**os.environ, 'FRG_NO_RECORD': '1', 'PATH': SDK + '\\Bin;' + os.environ['PATH']}
TESTS = {}                                            # compiled once for each build: no mutation touches them
for san in (False, True):
    for t in ('TestMain', 'TestCraft', 'Test106SceneUpdate'):
        obj = f'{t}{"-san" if san else ""}.obj'
        subprocess.run(['cl'] + FLAGS + (SAN if san else []) + ['/c', f'tests\\{t}.cpp', f'/Fo:{obj}'], cwd=F, check=True,
                       capture_output=True)
        TESTS.setdefault(san, []).append(obj)


def errors(text):
    return [re.sub(r'^.*?refimpl\.cpp', 'refimpl.cpp', l.strip()) for l in (text or '').splitlines()
            if re.search(r'error (C|LNK)\d', l)][:2]


def run(src, tag):
    san = 'sanitize' in tag
    (F / 'refimpl.cpp').write_text(src, encoding='utf-8')
    c = subprocess.run(['cl'] + FLAGS + (SAN if san else []) + ['/c', 'refimpl.cpp', '/Fo:refimpl.obj'], cwd=F,
                       capture_output=True, text=True, errors='replace')
    if c.returncode: return 'BUILD FAILED', errors(c.stdout)
    b = subprocess.run(['cl', '/nologo', *(SAN if san else []), *TESTS[san], 'refimpl.obj', '/Fe:t.exe'] + LINK, cwd=F,
                       capture_output=True, text=True, errors='replace')
    if b.returncode: return 'BUILD FAILED', errors(b.stdout)
    try:
        r = subprocess.run([str(F / 't.exe'), '-r=plain'], cwd=F, capture_output=True, text=True, errors='replace',
                           env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', ['(timed out)']
    if os.environ.get('KEEP'):                        # KEEP=folder: the whole test output of each run, kept
        t = tempfile.gettempdir()                     # the temporary folder holds the account's name: shown as %TEMP%
        text = (r.stdout + r.stderr).replace(t.replace('\\', '/'), '%TEMP%').replace(t, '%TEMP%')
        Path(os.environ['KEEP'], re.sub(r'[^A-Za-z0-9]+', '_', tag).strip('_') + '.out').write_text(text, encoding='utf-8')
    lines = r.stdout.splitlines()
    named = [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]
    stop = next((l.strip() for l in (r.stdout + r.stderr).splitlines() if re.search(r'ERROR: AddressSanitizer', l, re.I)), None)
    if san and stop:
        return 'stopped by the sanitizer', named + [re.sub(r'0x[0-9a-f]+', '0x...', stop, flags=re.I)[:120]]
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), None)
    if passing is None:                               # the whole program ended before its summary: caught
        last = next((l.strip() for l in reversed(lines) if l.strip()), '(nothing printed)')
        return f'no summary: the test program ended with exit code 0x{r.returncode & 0xFFFFFFFF:08X}', named + [
            'last line: ' + last]
    return passing, named


p, f = run(REF, 'unchanged')
print(f'{"unchanged":52s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b), name)
    if p == 'BUILD FAILED':
        print(f'{name:52s} BUILD FAILED  {f}', flush=True); continue
    crashed = any(x.startswith('CRASHED') for x in f)
    caught = f or p.startswith(('no summary', 'stopped'))
    print(f'{name:52s} {"CRASHED" if crashed else "CAUGHT" if caught else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W, ignore_errors=True)
