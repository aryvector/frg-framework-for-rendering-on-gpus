# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 99's mutations: each one change to the reference engine's Lesson 99 code (refimpl.cpp);
Test99PipelineVariants.cpp must catch every one not marked "(passes)".
    python mutations.py <your course folder> > mutations.out      (in a shell where cl runs: a VS Developer prompt)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357,
shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the one test that needs a GPU.
The tests (TestMain.cpp, TestCraft.cpp and Test99PipelineVariants.cpp: 4 + 16 = 20 tests) are compiled once, before
the loop, with TestEngine.bat's flags, against the reference's headers copied over the course's; each mutation compiles
the changed refimpl.cpp again, links, and runs the tests.
In cmd, `set "ONLY=name|name"` first runs only those (with "unchanged"); `set DRYRUN=1` only checks the search strings.
Verdicts: CAUGHT when a test fails or crashes, or the whole program ends before the tests' summary (its exit code and
last line printed); MISSED when every test passed; BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks. A name ending "(passes)" breaks a rule no test of this
lesson can see: the page says "checked only by reading it", and the run shows that the tests pass.
"6 valid: the 32-feature shift" builds the stray-bit mask by shifting 1 by 32, which C++ leaves undefined: its verdict
is what cl's build does on this machine, nothing more."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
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

SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='mut99-'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')                  # TestMain.cpp reads Progress.hpp
shutil.copytree(H / 'include', W / 'frg' / 'include', dirs_exist_ok=True)       # the reference's headers over the course's
F = W / 'frg'
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
         '/external:I', 'third_party', '/external:W0', '/DFRG_HAS_SHADERC=1',          # TestEngine.bat's, with shaderc
         '/I', 'include', '/I', 'third_party', '/I', 'tests', '/I', SDK + '\\Include']
LINK = ['/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib']
env = {**os.environ, 'FRG_NO_RECORD': '1', 'PATH': SDK + '\\Bin;' + os.environ['PATH']}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test99PipelineVariants'):
    subprocess.run(['cl'] + FLAGS + ['/c', f'tests\\{t}.cpp', f'/Fo:{t}.obj'], cwd=F, check=True, capture_output=True)
    TESTS.append(f'{t}.obj')


def errors(text):
    return [l.strip() for l in (text or '').splitlines() if re.search(r'error (C|LNK)\d', l)][:2]


def run(src):
    (F / 'refimpl.cpp').write_text(src, encoding='utf-8')
    c = subprocess.run(['cl'] + FLAGS + ['/c', 'refimpl.cpp', '/Fo:refimpl.obj'], cwd=F, capture_output=True, text=True,
                       errors='replace')
    if c.returncode: return 'BUILD FAILED', errors(c.stdout)
    b = subprocess.run(['cl', '/nologo', *TESTS, 'refimpl.obj', '/Fe:t.exe'] + LINK, cwd=F, capture_output=True,
                       text=True, errors='replace')
    if b.returncode: return 'BUILD FAILED', errors(b.stdout)
    try:
        r = subprocess.run([str(F / 't.exe'), '-r=plain'], cwd=F, capture_output=True, text=True, errors='replace',
                           env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', ['(timed out)']
    lines = r.stdout.splitlines()
    named = [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), None)
    if passing is None:                               # the whole program ended before its summary: caught
        last = next((l.strip() for l in reversed(lines) if l.strip()), '(nothing printed)')
        return f'no summary: the test program ended with exit code 0x{r.returncode & 0xFFFFFFFF:08X}', named + [
            'last line: ' + last]
    return passing, named


p, f = run(REF)
print(f'{"unchanged":52s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    if p == 'BUILD FAILED':
        print(f'{name:52s} BUILD FAILED  {f}', flush=True); continue
    caught = f or p.startswith('no summary')
    print(f'{name:52s} {"CAUGHT" if caught else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W, ignore_errors=True)
