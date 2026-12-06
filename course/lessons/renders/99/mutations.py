# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 99's mutations: each one change to the reference engine's Lesson 99 code; Test99PipelineVariants.cpp must catch
every one not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test99PipelineVariants) are compiled once, before the loop, at -O0 as before (the tests'
results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's pieces, so a mutation
recompiles only the piece it changed, then everything is linked and run, one mutation at a time. ONLY='name|name' runs
only those (with "unchanged"); DRYRUN=1 only counts the search strings (python3 /home/you/frgtools/mutcheck.py 99
does the same without running anything).
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash, a time-out) and took the
tests after it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); twenty-five are the earlier
edition's, renamed. A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only
by reading it", and the run shows that the tests pass.
"6 valid: the 32-feature shift" builds the stray-bit mask by shifting 1 by 32, undefined in C++. The earlier runner built
that one mutation with the address and undefined-behaviour sanitizers; this one builds every mutation alike (-O0, no
sanitizer), so its verdict is what the plain build does on this machine."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
# ExplainInvalid's two parts, the features' rules and then the stray bits, as one block of the reference, to swap them
RULES_AT = '    for (uint32_t i = 0; i < n; ++i)\n    {\n        if (!FeatureOn(key, i)) continue;\n        for (uint32_t j = 0; j < n; ++j)'
STRAY = ('    for (uint32_t b = n; b < 32u; ++b)\n        if (FeatureOn(key, b)) why.push_back("bit " + std::to_string(b) + '
         '" names no feature; there are " + std::to_string(n));\n')
_r = REF.index(RULES_AT); _s = REF.index(STRAY, _r); _e = _s + len(STRAY)
ENTRY = '        s.entries.push_back({i, static_cast<uint32_t>(i * sizeof(VkBool32)), sizeof(VkBool32)});'
M = [
    # Step 6: IsValidKey, ExplainInvalid
    ('6 valid: stray bits allowed', '    if (StrayBits(features.size(), key) != 0u) return false;', ''),
    ('6 valid: stray mask off by one', '    return featureCount >= 32u ? 0u : key & ~((1u << featureCount) - 1u);', '    return featureCount >= 32u ? 0u : key & ~((1u << (featureCount + 1u)) - 1u);'),
    ('6 valid: the 32-feature shift', '    return featureCount >= 32u ? 0u : key & ~((1u << featureCount) - 1u);', '    return key & ~((1u << featureCount) - 1u);'),
    ('6 valid: needs as any', '        if ((key & features[i].needs) != features[i].needs) return false;   // something it needs is off', '        if (features[i].needs != 0u && (key & features[i].needs) == 0u) return false;'),
    ('6 valid: needs ignored', '        if ((key & features[i].needs) != features[i].needs) return false;   // something it needs is off', ''),
    ('6 valid: excludes ignored', '        if ((key & features[i].excludes) != 0u) return false;               // something it excludes is on', ''),
    ('6 valid: rules of features that are off', '    for (uint32_t i = 0; i < features.size(); ++i)\n    {\n        if (!FeatureOn(key, i)) continue;\n        if ((key & features[i].needs)', '    for (uint32_t i = 0; i < features.size(); ++i)\n    {\n        if ((key & features[i].needs)'),
    ('6 explain: needs missing', '                why.push_back(features[i].name + " needs " + features[j].name + ", which is off");', '                {}'),
    ('6 explain: mutual said twice', '            if ((features[i].excludes & bit) != 0u && FeatureOn(key, j) && (i < j || !both))', '            if ((features[i].excludes & bit) != 0u && FeatureOn(key, j))'),
    ('6 explain: one-way said never', '            if ((features[i].excludes & bit) != 0u && FeatureOn(key, j) && (i < j || !both))', '            if ((features[i].excludes & bit) != 0u && FeatureOn(key, j) && i < j)'),
    ('6 explain: stray bits silent', '        if (FeatureOn(key, b)) why.push_back("bit "', '        if (false) why.push_back("bit "'),
    ('6 explain: features from the last', RULES_AT, RULES_AT.replace('for (uint32_t i = 0; i < n; ++i)', 'for (uint32_t i = n; i-- > 0;)')),
    ('6 explain: stray bits before the rules (passes)', REF[_r:_e], REF[_s:_e] + REF[_r:_s]),
    # Step 7: Canonical, CountValid, VariantsToBuild, CountDistinct
    ('7 canonical: one pass', '                key &= ~(1u << i);\n                changed = true;', '                key &= ~(1u << i);'),
    ('7 canonical: any of onlyWith', '            if (FeatureOn(key, i) && with != 0u && (key & with) != with)', '            if (FeatureOn(key, i) && with != 0u && (key & with) == 0u)'),
    ('7 canonical: onlyWith 0 cleared', '            if (FeatureOn(key, i) && with != 0u && (key & with) != with)', '            if (FeatureOn(key, i) && (key & with) != with || (FeatureOn(key, i) && with == 0u))'),
    ('7 count: one key short', '    for (uint64_t key = 0u; key < (uint64_t{1} << features.size()); ++key)\n        if (IsValidKey', '    for (uint64_t key = 1u; key < (uint64_t{1} << features.size()); ++key)\n        if (IsValidKey'),
    ('7 build: invalid built', '        if (IsValidKey(features, key)) build.push_back(Canonical(features, key));', '        build.push_back(Canonical(features, key));'),
    ('7 build: not canonical', '        if (IsValidKey(features, key)) build.push_back(Canonical(features, key));', '        if (IsValidKey(features, key)) build.push_back(key);'),
    ('7 build: not sorted', '    std::sort(build.begin(), build.end());\n', ''),
    ('7 distinct: valid keys counted', '    return VariantsToBuild(features, every).size();', '    return CountValid(features);'),
    ('7 canonical: one pass, last feature first', '    for (bool changed = true; changed;)   // until a pass clears nothing\n    {\n        changed = false;\n        for (uint32_t i = 0; i < features.size(); ++i)\n        {\n            const uint32_t with = features[i].onlyWith;\n            if (FeatureOn(key, i) && with != 0u && (key & with) != with)\n            {\n                key &= ~(1u << i);\n                changed = true;', '    for (bool changed = true; changed;)   // until a pass clears nothing\n    {\n        changed = false;\n        for (uint32_t i = uint32_t(features.size()); i-- > 0;)\n        {\n            const uint32_t with = features[i].onlyWith;\n            if (FeatureOn(key, i) && with != 0u && (key & with) != with)\n            {\n                key &= ~(1u << i);'),
    ('7 build: canonical form checked', '        if (IsValidKey(features, key)) build.push_back(Canonical(features, key));', '        if (IsValidKey(features, Canonical(features, key))) build.push_back(Canonical(features, key));'),
    ('7 count: a uint32_t key (passes)', '    for (uint64_t key = 0u; key < (uint64_t{1} << features.size()); ++key)\n        if (IsValidKey', '    for (uint32_t key = 0u; key < (uint32_t{1} << features.size()); ++key)\n        if (IsValidKey'),
    ('7 build: repeats kept', '    std::sort(build.begin(), build.end());\n    build.erase(std::unique(build.begin(), build.end()), build.end());', '    std::sort(build.begin(), build.end());'),
    # Step 8: SpecializationFor
    ('8 spec: ids from 1', '        s.entries.push_back({i, static_cast<uint32_t>(i * sizeof(VkBool32)), sizeof(VkBool32)});', '        s.entries.push_back({i + 1u, static_cast<uint32_t>(i * sizeof(VkBool32)), sizeof(VkBool32)});'),
    ('8 spec: bool offsets', '        s.entries.push_back({i, static_cast<uint32_t>(i * sizeof(VkBool32)), sizeof(VkBool32)});', '        s.entries.push_back({i, i, sizeof(VkBool32)});'),
    ('8 spec: bit left in place', '        s.data.push_back(FeatureOn(key, i) ? VK_TRUE : VK_FALSE);', '        s.data.push_back(key & (1u << i));'),
    ('8 spec: one byte each', '        s.entries.push_back({i, static_cast<uint32_t>(i * sizeof(VkBool32)), sizeof(VkBool32)});', '        s.entries.push_back({i, static_cast<uint32_t>(i * sizeof(VkBool32)), 1u});'),
    ('8 spec: entries only for features that are on', ENTRY, '        if (FeatureOn(key, i)) ' + ENTRY.strip()),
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
for t in ('TestMain', 'TestCraft', 'Test99PipelineVariants'):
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
