# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 139's mutations: each one change to the reference engine's Lesson 139 code (refimpl.cpp), a mistake against
one of the page's rules, named with what it changes. Test139Random.cpp must catch every one not marked "(does not
build)", and the compiler must refuse every one that is.
    python mutations.py <your course folder> > mutations.out      (in a shell where cl runs: a VS Developer prompt)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357,
shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the test that runs a compute shader.
The tests (TestMain.cpp, TestCraft.cpp and Test139Random.cpp: 4 + 11 = 15 tests) are compiled once, before the loop,
with TestEngine.bat's flags, against the reference's headers copied over the course's; each mutation compiles the
changed refimpl.cpp again, links, and runs the tests.
In cmd, `set "ONLY=name|name"` first runs only those (with "unchanged"); `set PART=k/n` runs every n-th mutation from
the k-th (part 1 also runs "unchanged"); `set DRYRUN=1` only checks the search strings.
Verdicts: CAUGHT when a test fails or crashes, or the whole program ends before the tests' summary (its exit code and
last line printed); MISSED when every test passed; BUILD FAILED when it does not compile, with cl's first two error
lines. The first line names the validation layer that ran."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
M = [
    ('hash: another multiplier', "    const uint32_t state = input * 747796405u + 2891336453u;", "    const uint32_t state = input * 747796403u + 2891336453u;"),
    ('hash: no increment', "    const uint32_t state = input * 747796405u + 2891336453u;", "    const uint32_t state = input * 747796405u;"),
    ('hash: shift by 27', "    const uint32_t word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;\n    return (word >> 22u) ^ word;\n}\nuint32_t NextUint",
     "    const uint32_t word = ((state >> ((state >> 27u) + 4u)) ^ state) * 277803737u;\n    return (word >> 22u) ^ word;\n}\nuint32_t NextUint"),
    ('hash: no final shift', "    return (word >> 22u) ^ word;\n}\nuint32_t NextUint", "    return word;\n}\nuint32_t NextUint"),
    ('next: the old state permuted', "    rng.state = rng.state * 747796405u + 2891336453u;\n    const uint32_t word = ((rng.state >> ((rng.state >> 28u) + 4u)) ^ rng.state) * 277803737u;",
     "    const uint32_t old = rng.state;\n    rng.state = rng.state * 747796405u + 2891336453u;\n    const uint32_t word = ((old >> ((old >> 28u) + 4u)) ^ old) * 277803737u;"),
    ('next: the state itself', "    const uint32_t word = ((rng.state >> ((rng.state >> 28u) + 4u)) ^ rng.state) * 277803737u;\n    return (word >> 22u) ^ word;",
     "    return rng.state;"),
    ('next: another increment', "    rng.state = rng.state * 747796405u + 2891336453u;", "    rng.state = rng.state * 747796405u + 2891336451u;"),
    ('float: bits over 2^32', "float ToUnitFloat(uint32_t bits) noexcept { return float(bits >> 8u) * (1.0f / 16777216.0f); }",
     "float ToUnitFloat(uint32_t bits) noexcept { return float(bits) * (1.0f / 4294967296.0f); }"),
    ('float: 23 bits', "float ToUnitFloat(uint32_t bits) noexcept { return float(bits >> 8u) * (1.0f / 16777216.0f); }",
     "float ToUnitFloat(uint32_t bits) noexcept { return float(bits >> 9u) * (1.0f / 16777216.0f); }"),
    ('pixel: the frame unhashed', "return Rng{PcgHash((y * width + x) ^ PcgHash(frame))};", "return Rng{PcgHash((y * width + x) ^ frame)};"),
    ('pixel: x and y swapped', "return Rng{PcgHash((y * width + x) ^ PcgHash(frame))};", "return Rng{PcgHash((x * width + y) ^ PcgHash(frame))};"),
    ('pixel: the index unhashed', "return Rng{PcgHash((y * width + x) ^ PcgHash(frame))};", "return Rng{(y * width + x) ^ PcgHash(frame)};"),
    ('repeats: not sorted', "    std::sort(s.begin(), s.end());\n    uint64_t repeated = 0;", "    uint64_t repeated = 0;"),
    ('repeats: against the first', "    for (size_t i = 1; i < s.size(); ++i) repeated += s[i] == s[i - 1];", "    for (size_t i = 1; i < s.size(); ++i) repeated += s[i] == s[0];"),
    ('repeats: to size minus one', "    for (size_t i = 1; i < s.size(); ++i) repeated += s[i] == s[i - 1];", "    for (size_t i = 0; i < s.size() - 1; ++i) repeated += s[i + 1] == s[i];"),
    ('float: scaled by 2^-23', "float ToUnitFloat(uint32_t bits) noexcept { return float(bits >> 8u) * (1.0f / 16777216.0f); }",
     "float ToUnitFloat(uint32_t bits) noexcept { return float(bits >> 8u) * (1.0f / 8388608.0f); }"),
    # one for each rule that had none. A name ending "(does not build)" breaks a rule the compiler holds the code to.
    ('hash: noexcept left off (does not build)', "uint32_t PcgHash(uint32_t input) noexcept {", "uint32_t PcgHash(uint32_t input) {"),
    ('hash: the state in 64 bits (auto, no u)', "    const uint32_t state = input * 747796405u + 2891336453u;", "    const auto state = input * 747796405u + 2891336453;"),
    ('next: shift by 27', "    const uint32_t word = ((rng.state >> ((rng.state >> 28u) + 4u)) ^ rng.state) * 277803737u;",
     "    const uint32_t word = ((rng.state >> ((rng.state >> 27u) + 4u)) ^ rng.state) * 277803737u;"),
    ('float: NextFloat does not advance the stream', "float NextFloat(Rng& rng) noexcept { return ToUnitFloat(NextUint(rng)); }",
     "float NextFloat(Rng& rng) noexcept { return ToUnitFloat(PcgHash(rng.state)); }"),
    ("pixel: the old seed's mix as the index", "return Rng{PcgHash((y * width + x) ^ PcgHash(frame))};", "return Rng{PcgHash((x * 9781u ^ y * 6271u) ^ PcgHash(frame))};"),
    ('pixel: the frame left out', "return Rng{PcgHash((y * width + x) ^ PcgHash(frame))};", "return Rng{PcgHash(y * width + x)};"),
    ('repeats: sorted in place (does not build)', "    std::vector<uint32_t> s(seeds.begin(), seeds.end());\n    std::sort(s.begin(), s.end());",
     "    auto& s = seeds;\n    std::sort(s.begin(), s.end());"),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='mut139-'))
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
for t in ('TestMain', 'TestCraft', 'Test139Random'):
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


ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
if k == 1:
    layer = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, errors='replace').stdout
    found = re.search(r'VK_LAYER_KHRONOS_validation\b.*?(\d+\.\d+\.\d+)', layer)
    print(f'the validation layer: {found.group(1) if found else "not found"}', flush=True)
    p, f = run(REF)
    print(f'{"unchanged":48s} {p.split(".")[0]}  {f}', flush=True)
for i, (name, a, b) in enumerate(M):
    if i % n != k - 1 or (ONLY and name not in ONLY.split('|')): continue
    p, f = run(REF.replace(a, b))
    if p == 'BUILD FAILED':
        print(f'{name:48s} BUILD FAILED  {f}', flush=True); continue
    caught = f or p.startswith('no summary')
    print(f'{name:48s} {"CAUGHT" if caught else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W, ignore_errors=True)
