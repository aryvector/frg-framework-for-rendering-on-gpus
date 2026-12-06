# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 124's mutations: each one change to the reference implementation's Lesson 124 code; the tests of
Test124HitRecords.cpp must catch every one not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test124HitRecords: 4 + 16 = 20 tests) are compiled once, before the loop, at -O0 as
before (the tests' results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces,
so a mutation recompiles only the piece it changed, then everything is linked and run, one mutation at a time.
A name with "sanitize" in it is built as TestEngine.sh's sanitize mode builds on Linux (AddressSanitizer and UBSan): its
refimpl pieces are compiled with those flags (cached apart from the plain ones), and the link has them too; the tests'
objects are the plain ones, as before.
ONLY='name|name' runs only those (with "unchanged"). python3 /home/you/frgtools/mutcheck.py 124 counts the search
strings without running anything.
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash, a time-out) and took the
tests after it with it; MISSED when nothing failed; BUILD FAILED when it does not compile; "stopped by the sanitizer"
or "reported by the sanitizer" (both CAUGHT) when a sanitized build is stopped, or reports a runtime error, before any
test fails.
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); the first thirty-three are the
earlier edition's, renamed ("validate:" is now "9 check:"). A name ending "(passes)" breaks a rule no test of this
lesson can see: the page says "checked only by reading it", and the run shows that the tests pass. "10 groups: no bound
check, plain (passes)" is the sanitize mutation's twin, built plainly: the page says a plain run did not notice the write
past the list."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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

]

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
V = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
SAN = ['-fsanitize=address,undefined', '-fno-omit-frame-pointer']   # as TestEngine.sh's sanitize mode
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1', 'ASAN_OPTIONS': 'detect_leaks=0'}
for name, a, b in M: assert REF.count(a) == 1, name
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test124HitRecords'):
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
    failed = [l.strip() for l in r.stdout.splitlines() if l.strip().startswith('FAILED')]
    if san and r.returncode != 0 and not failed:
        stop = next((l.strip() for l in r.stderr.splitlines() if 'ERROR: AddressSanitizer' in l or 'runtime error' in l), 'stopped')
        return 'stopped by the sanitizer', [stop[:120]]
    if san and 'runtime error' in r.stderr and not failed:
        said = next(l.strip() for l in r.stderr.splitlines() if 'runtime error' in l)   # UBSan reports and carries on, as in TestEngine's sanitize mode
        return 'reported by the sanitizer', [said[said.index('runtime error'):][:120]]
    passing = next((l.strip() for l in r.stdout.splitlines() if re.match(r'^\s*\d+ of \d+ passing', l)), '?')
    return passing, failed


p, f = run(REF, [])
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b), SAN if 'sanitize' in name else [])
    if p == 'BUILD FAILED' or p.startswith('TIMED OUT'):
        print(f'{name:40s} {p}  {f}', flush=True); continue
    if p.endswith('by the sanitizer'):
        print(f'{name:40s} CAUGHT {p}  {f}', flush=True); continue
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2))
    print(f'{name:40s} {("CAUGHT" if whole else "CRASHED") if f or not whole else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
for flags in (FLAGS, FLAGS + SAN):   # this run's objects
    shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(flags) + '|' + str(V)), ignore_errors=True)
