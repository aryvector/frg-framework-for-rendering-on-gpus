# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 124's mutations: each one change to the reference engine's Lesson 124 code (refimpl.cpp); the tests of
Test124HitRecords.cpp must catch every one not marked "(passes)".
    python mutations.py <your course folder> <reference folder> > mutations.out      (in a shell where cl runs)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357,
shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the one test that needs a GPU.
The tests (TestMain.cpp, TestCraft.cpp and Test124HitRecords.cpp: 4 + 16 = 20 tests) are compiled once, before the
loop, with TestEngine.bat's flags, against the reference's headers copied over the course's; each mutation compiles
the changed refimpl.cpp again, links, and runs the tests. A name with "sanitize" in it is built as
`TestEngine.bat 124 sanitize` builds (cl's /fsanitize=address, the tests compiled the same way).
In cmd, `set "ONLY=name|name"` first runs only those (with "unchanged"); `set PART=k/n` runs every n-th mutation from
the k-th (part 1 also runs "unchanged"); `set DRYRUN=1` only checks the search strings.
Verdicts: CAUGHT when a test fails, the sanitizer stops the run, or the program ends before the tests' summary (its exit
code and last line printed); CRASHED when a test is reported CRASHED; MISSED when every test passed; BUILD FAILED when
it does not compile. Each name starts with the build step whose rule it breaks. A name ending "(passes)" breaks a rule
no test of this lesson can see: the page says "checked only by reading", and the run shows that the tests pass.
"10 groups: no bound check, plain (passes)" is the sanitize mutation's twin, built plainly: what lies past the end of
the list decides whether anything shows. "8 record: past the plan read" reads past the end of a vector in an ordinary
build: what lies there decides whether the test fails; its "sanitize" copy shows the read. The first line names the
validation layer that ran."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path(sys.argv[2])
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
M = [
    ('8 plan: ray types not kept', '    plan.rayTypes = rayTypes;\n    std::map<uint32_t, uint32_t> shared;', '    std::map<uint32_t, uint32_t> shared;'),
    ('8 plan: one record an instance', '        plan.recordCount += instance.geometryCount * rayTypes;', '        plan.recordCount += 1u;'),
    ('8 plan: ray types left out', '        plan.recordCount += instance.geometryCount * rayTypes;', '        plan.recordCount += instance.geometryCount;'),
    ('8 plan: no sharing', '            if (found != shared.end())\n', '            if (false)\n'),
    ('8 plan: sharer adds records', '                plan.instanceOffsets.push_back(found->second);\n                continue;', '                plan.instanceOffsets.push_back(found->second);\n                plan.recordCount += instance.geometryCount * rayTypes;\n                continue;'),
    ('8 plan: key offset after', '            shared.emplace(instance.shareKey, plan.recordCount);', '            shared.emplace(instance.shareKey, plan.recordCount + 1u);'),
    ('8 record: past the plan read', '    if (instance >= plan.instanceOffsets.size()) return kNoRecord;\n', '    if (instance > plan.instanceOffsets.size()) return kNoRecord;\n'),
    ('8 record: stride 1', '    return HitRecordIndex(plan.instanceOffsets[instance], geometry, plan.rayTypes, rayType);', '    return HitRecordIndex(plan.instanceOffsets[instance], geometry, 1u, rayType);'),
    ('8 record: ray type ignored', '    return HitRecordIndex(plan.instanceOffsets[instance], geometry, plan.rayTypes, rayType);', '    return HitRecordIndex(plan.instanceOffsets[instance], geometry, plan.rayTypes, 0u);'),
    ('9 check: zero ray types fine', '    if (plan.rayTypes == 0u) problems.push_back', '    if (false) problems.push_back'),
    ('9 check: fifteen refused', '    if (plan.rayTypes > kMaxRayTypes)', '    if (plan.rayTypes >= kMaxRayTypes)'),
    ('9 check: count mismatch goes on', '                           std::to_string(instances.size()) + " instances");\n        return problems;', '                           std::to_string(instances.size()) + " instances");'),
    ('9 check: count unchecked', '    if (plan.instanceOffsets.size() != instances.size())\n', '    if (false)\n'),
    ('9 check: empty fine', '        if (instance.geometryCount == 0u) problems.push_back', '        if (false) problems.push_back'),
    ('9 check: 24 bits >=', '        if (begin > kMaxInstanceRecordOffset)', '        if (begin >= kMaxInstanceRecordOffset)'),
    ('9 check: 24 bits unchecked', '        if (begin > kMaxInstanceRecordOffset)', '        if (false)'),
    ('9 check: past >=', '        if (end > plan.recordCount)', '        if (end >= plan.recordCount)'),
    ('9 check: past unchecked', '        if (end > plan.recordCount)', '        if (false)'),
    ('9 check: end in 32 bits', 'end = begin + uint64_t(instance.geometryCount) * plan.rayTypes;', 'end = uint32_t(begin + instance.geometryCount * plan.rayTypes);'),
    ('9 check: last record off by one', 'std::to_string(begin) + " to " + std::to_string(end - 1u) +', 'std::to_string(begin) + " to " + std::to_string(end) +'),
    ('9 check: key geometries unchecked', '            if (!fresh && first->second != instance.geometryCount)', '            if (false)'),
    ('9 check: sharer offset unchecked', '            if (!firstAt && at->second != plan.instanceOffsets[i])', '            if (false)'),
    ('9 check: sharers overlap', '            if (instance.shareKey != kUniqueBlock && instance.shareKey == other.shareKey) continue;   // shared on purpose\n', ''),
    ('9 check: overlap unchecked', '            if (begin < end && otherBegin < otherEnd && begin < otherEnd && otherBegin < end)', '            if (false)'),
    ('9 check: empty overlaps', '            if (begin < end && otherBegin < otherEnd && begin < otherEnd && otherBegin < end)', '            if (begin < otherEnd && otherBegin < end)'),
    ('9 check: touching overlaps', '            if (begin < end && otherBegin < otherEnd && begin < otherEnd && otherBegin < end)', '            if (begin < end && otherBegin < otherEnd && begin <= otherEnd && otherBegin <= end)'),
    ('9 check: first problem only', '        const InstanceHitRequest& instance = instances[i];\n        const std::string name', '        if (!problems.empty()) break;\n        const InstanceHitRequest& instance = instances[i];\n        const std::string name'),
    ('10 groups: shared block asked again', '        if (instances[i].shareKey != kUniqueBlock && !filled.insert(instances[i].shareKey).second) continue;\n', ''),
    ('10 groups: ray type 0 only', '            for (uint32_t r = 0; r < plan.rayTypes; ++r)\n            {\n                const uint32_t record', '            for (uint32_t r = 0; r < 1u; ++r)\n            {\n                const uint32_t record'),
    ('10 groups: geometry 0 only', '        for (uint32_t g = 0; g < instances[i].geometryCount; ++g)\n            for (uint32_t r = 0; r < plan.rayTypes; ++r)\n            {', '        for (uint32_t g = 0; g < 1u; ++g)\n            for (uint32_t r = 0; r < plan.rayTypes; ++r)\n            {'),
    ('10 groups: record by order', '                if (record < groups.size()) groups[record] = groupOf(i, g, r);', '                if (record < groups.size()) groups[record] = groupOf(i, r, g);'),
    ('10 groups: no bound check, sanitize', '                if (record < groups.size()) groups[record] = groupOf(i, g, r);', '                groups[record] = groupOf(i, g, r);'),
    ('10 groups: grown past the table', '                if (record < groups.size()) groups[record] = groupOf(i, g, r);', '                if (record >= groups.size()) groups.resize(record + 1u);\n                groups[record] = groupOf(i, g, r);'),
    # Added 13 November (FRG edition): one for each rule that had none.
    ('8 plan: offset taken after its block', '        plan.instanceOffsets.push_back(plan.recordCount);\n        plan.recordCount += instance.geometryCount * rayTypes;', '        plan.recordCount += instance.geometryCount * rayTypes;\n        plan.instanceOffsets.push_back(plan.recordCount);'),
    ('8 plan: kUniqueBlock taken for a key', '        if (instance.shareKey != kUniqueBlock)\n        {\n            const auto found', '        if (true)\n        {\n            const auto found'),
    ('9 check: ray types said last', ': their records overlap");\n        }\n    }\n    return problems;\n}', ': their records overlap");\n        }\n    }\n    if (!problems.empty()) std::rotate(problems.begin(), problems.begin() + 1, problems.end());\n    return problems;\n}'),
    ('9 check: sentences sorted', ': their records overlap");\n        }\n    }\n    return problems;\n}', ': their records overlap");\n        }\n    }\n    std::sort(problems.begin(), problems.end());\n    return problems;\n}'),
    ('9 check: unique blocks never compared', '            if (instance.shareKey != kUniqueBlock && instance.shareKey == other.shareKey) continue;', '            if (instance.shareKey == other.shareKey) continue;'),
    ('10 groups: records start at group 1 (passes)', '    std::vector<uint32_t> groups(plan.recordCount, 0u);', '    std::vector<uint32_t> groups(plan.recordCount, 1u);'),
    ('10 groups: no bound check, plain (passes)', '                if (record < groups.size()) groups[record] = groupOf(i, g, r);', '                groups[record] = groupOf(i, g, r);'),
    ('8 record: past the plan read, sanitize', '    if (instance >= plan.instanceOffsets.size()) return kNoRecord;\n', '    if (instance > plan.instanceOffsets.size()) return kNoRecord;\n'),

]

for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='mut124-'))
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
ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
mine = [(i, x) for i, x in enumerate(M) if i % n == k - 1 and (not ONLY or x[0] in ONLY.split('|'))]
TESTS = {}                                            # compiled once for each build: no mutation touches them
for san in (False, True):
    if san and not any('sanitize' in x[0] for _, x in mine): continue
    for t in ('TestMain', 'TestCraft', 'Test124HitRecords'):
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
    lines = r.stdout.splitlines()
    named = [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]
    stop = next((l.strip() for l in (r.stdout + r.stderr).splitlines() if re.search(r'ERROR: AddressSanitizer', l, re.I)), None)
    if san and stop:                                  # the address and the process number differ per run: left out
        stop = re.sub(r'^==\d+==', '', re.sub(r'0x[0-9a-f]+', '0x...', stop, flags=re.I))
        return 'stopped by the sanitizer', named + [stop[:120]]
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), None)
    if passing is None:                               # the whole program ended before its summary: caught
        last = next((l.strip() for l in reversed(lines) if l.strip()), '(nothing printed)')
        return f'no summary: the test program ended with exit code 0x{r.returncode & 0xFFFFFFFF:08X}', named + [
            'last line: ' + last]
    return passing, named


if k == 1:
    layer = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, errors='replace').stdout
    found = re.search(r'VK_LAYER_KHRONOS_validation\b.*?(\d+\.\d+\.\d+)', layer)
    print(f'the validation layer: {found.group(1) if found else "not found"}', flush=True)
    p, f = run(REF, 'unchanged')
    print(f'{"unchanged":48s} {p.split(".")[0]}  {f}', flush=True)
for i, (name, a, b) in mine:
    p, f = run(REF.replace(a, b), name)
    if p == 'BUILD FAILED' or p.startswith('TIMED OUT'):
        print(f'{name:48s} {p}  {f}', flush=True); continue
    crashed = any(x.startswith('CRASHED') for x in f)
    caught = f or p.startswith(('no summary', 'stopped'))
    print(f'{name:48s} {"CRASHED" if crashed else "CAUGHT" if caught else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W, ignore_errors=True)
