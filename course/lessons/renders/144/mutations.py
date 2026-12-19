# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 144's mutations: each one change to the reference engine's Lesson 144 code (refimpl.cpp), a mistake against
one of the page's rules, named with what it changes. Test144LowDiscrepancy.cpp must catch every one not marked "(does
not build)", "(passes)" or "(hangs)", and the compiler must refuse every one that is marked "(does not build)".
    python mutations.py <your course folder> > mutations.out      (in a shell where cl runs: a VS Developer prompt)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357,
shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the test that runs a compute shader.
The tests (TestMain.cpp, TestCraft.cpp and Test144LowDiscrepancy.cpp: 4 + 9 = 13 tests) are compiled once, before the
loop, with TestEngine.bat's flags, against the reference's headers copied over the course's; each mutation compiles the
changed refimpl.cpp again, links, and runs the tests, all in one process, as TestEngine.bat runs them once no function
is missing.
In cmd, `set "ONLY=name|name"` first runs only those (with "unchanged"); `set PART=k/n` runs every n-th mutation from
the k-th (part 1 also runs "unchanged"); `set DRYRUN=1` only checks the search strings.
Verdicts: CAUGHT when a test fails or crashes, or the whole program ends before the tests' summary (its exit code and
last line printed); MISSED when every test passed; BUILD FAILED when it does not compile, with cl's first two error
lines; HUNG when the test program is still running after 60 s (a mutation marked "(hangs)"; any other gets 600 s): it
is ended, and the last two lines it had printed are shown. A name ending "(passes)" breaks no rule a test can see:
wider arithmetic gives the same low 32 bits. The first line names the validation layer that ran."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LOOP = "    for (; i; i >>= 1u, v ^= v >> 1u) if (i & 1u) r ^= v;"
PERM = "    x += seed; x ^= x * 0x6c50b47cu; x ^= x * 0xb82f1e52u; x ^= x * 0xc7afe638u; x ^= x * 0x8d22f6e6u;"
CELL = "const uint64_t cx = uint64_t(double(p[0]) * double(1u << a)), cy = uint64_t(double(p[1]) * double(1u << (k - a)));"
M = [
    ('reverse: no swap of single bits', "    x = ((x >> 1) & 0x55555555u) | ((x & 0x55555555u) << 1); x = ((x >> 2) & 0x33333333u) | ((x & 0x33333333u) << 2);",
     "    x = ((x >> 2) & 0x33333333u) | ((x & 0x33333333u) << 2);"),
    ('reverse: halves not swapped', "    return (x >> 16) | (x << 16);\n}\nuint32_t SobolDimension0", "    return x;\n}\nuint32_t SobolDimension0"),
    ('dimension 0: the index itself', "uint32_t SobolDimension0(uint32_t i) noexcept { return ReverseBits(i); }", "uint32_t SobolDimension0(uint32_t i) noexcept { return i; }"),
    ('dimension 1: v >>= 1', LOOP, "    for (; i; i >>= 1u, v >>= 1u) if (i & 1u) r ^= v;"),
    ('dimension 1: v starts at 1 << 30', "    uint32_t r = 0u, v = 1u << 31;\n    for (; i;", "    uint32_t r = 0u, v = 1u << 30;\n    for (; i;"),
    ('dimension 1: OR, not XOR', LOOP, "    for (; i; i >>= 1u, v ^= v >> 1u) if (i & 1u) r |= v;"),
    ('scramble: no reversal first', "    x = ReverseBits(x);\n    x += seed;", "    x += seed;"),
    ('scramble: no reversal after', "x ^= x * 0x8d22f6e6u;\n    return ReverseBits(x);", "x ^= x * 0x8d22f6e6u;\n    return x;"),
    ('scramble: the seed not added', "    x = ReverseBits(x);\n    x += seed;", "    x = ReverseBits(x);"),
    ('scramble: an odd constant', "x ^= x * 0x6c50b47cu;", "x ^= x * 0x6c50b47du;"),
    ('scramble: the seed XORed after', "    x = ReverseBits(x);\n" + PERM,
     "    x = ReverseBits(x);\n    x ^= x * 0x6c50b47cu; x ^= x * 0xb82f1e52u; x ^= x * 0xc7afe638u; x ^= x * 0x8d22f6e6u; x ^= seed;"),
    ('point: one seed for both', "ToUnitFloat(OwenScramble(SobolDimension1(i), sy))};", "ToUnitFloat(OwenScramble(SobolDimension1(i), sx))};"),
    ('point: dimension 0 twice', "ToUnitFloat(OwenScramble(SobolDimension1(i), sy))};", "ToUnitFloat(OwenScramble(SobolDimension0(i), sy))};"),
    ('stratified: any count', "    if (n == 0 || (n & (n - 1)) != 0) return false;", "    if (n == 0) return false;"),
    ('stratified: no points', "    if (n == 0 || (n & (n - 1)) != 0) return false;", "    if ((n & (n - 1)) != 0) return false;"),
    ('stratified: squares only', "    for (uint32_t a = 0; a <= k; ++a) {\n        std::set<uint64_t> cells;", "    for (uint32_t a = k / 2; a <= k / 2; ++a) {\n        std::set<uint64_t> cells;"),
    ('stratified: the last grid skipped', "    for (uint32_t a = 0; a <= k; ++a) {\n        std::set<uint64_t> cells;", "    for (uint32_t a = 0; a < k; ++a) {\n        std::set<uint64_t> cells;"),
    ('stratified: rows from a', CELL,
     "const uint64_t cx = uint64_t(double(p[0]) * double(1u << a)), cy = uint64_t(double(p[1]) * double(1u << a));"),
    # one for each rule that had none. A name ending "(does not build)" breaks a rule the compiler holds the code to.
    ('reverse: noexcept left off (does not build)', "uint32_t ReverseBits(uint32_t x) noexcept {", "uint32_t ReverseBits(uint32_t x) {"),
    ('dimension 1: v an int (1 << 31)', "    uint32_t r = 0u, v = 1u << 31;\n    for (; i;", "    uint32_t r = 0u; int v = 1 << 31;\n    for (; i;"),
    ('dimension 1: bits taken highest first', LOOP,
     "    for (uint32_t b = 0u; b < 32u; ++b, v ^= v >> 1u) if (i & (0x80000000u >> b)) r ^= v;"),
    ('scramble: two constants swapped', "x ^= x * 0x6c50b47cu; x ^= x * 0xb82f1e52u;", "x ^= x * 0xb82f1e52u; x ^= x * 0x6c50b47cu;"),
    ('stratified: cells rounded, not floored', CELL,
     "const uint64_t cx = uint64_t(double(p[0]) * double(1u << a) + 0.5), cy = uint64_t(double(p[1]) * double(1u << (k - a)) + 0.5);"),
    ('stratified: a shared cell not noticed', "        if (cells.size() != n) return false;\n    }\n    return true;",
     "        if (cells.size() > n) return false;\n    }\n    return true;"),
    ('stratified: true after the first grid', "        if (cells.size() != n) return false;\n    }\n    return true;",
     "        if (cells.size() != n) return false;\n        return true;\n    }\n    return true;"),
    ('stratified: noexcept added (does not build)', "bool IsStratified(std::span<const Point2> points) {", "bool IsStratified(std::span<const Point2> points) noexcept {"),
    ('scramble: in 64 bits (passes)', PERM,
     "    uint64_t w = x; w += seed; w ^= w * 0x6c50b47cu; w ^= w * 0xb82f1e52u; w ^= w * 0xc7afe638u; w ^= w * 0x8d22f6e6u; x = uint32_t(w);"),
    # Step 9: the loop never shifts i. No test can fail: the run never ends.
    ('dimension 1: i never shifted (hangs)', LOOP, "    for (; i; v ^= v >> 1u) if (i & 1u) r ^= v;"),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='mut144-'))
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
for t in ('TestMain', 'TestCraft', 'Test144LowDiscrepancy'):
    subprocess.run(['cl'] + FLAGS + ['/c', f'tests\\{t}.cpp', f'/Fo:{t}.obj'], cwd=F, check=True, capture_output=True)
    TESTS.append(f'{t}.obj')


def errors(text):
    return [l.strip() for l in (text or '').splitlines() if re.search(r'error (C|LNK)\d', l)][:2]


def run(src, seconds=600):
    (F / 'refimpl.cpp').write_text(src, encoding='utf-8')
    c = subprocess.run(['cl'] + FLAGS + ['/c', 'refimpl.cpp', '/Fo:refimpl.obj'], cwd=F, capture_output=True, text=True,
                       errors='replace')
    if c.returncode: return 'BUILD FAILED', errors(c.stdout)
    b = subprocess.run(['cl', '/nologo', *TESTS, 'refimpl.obj', '/Fe:t.exe'] + LINK, cwd=F, capture_output=True,
                       text=True, errors='replace')
    if b.returncode: return 'BUILD FAILED', errors(b.stdout)
    try:
        r = subprocess.run([str(F / 't.exe'), '-r=plain'], cwd=F, capture_output=True, text=True, errors='replace',
                           env=env, timeout=seconds)
    except subprocess.TimeoutExpired as x:            # run() ends the program and keeps what it had printed
        out = x.stdout.decode('utf-8', 'replace') if isinstance(x.stdout, bytes) else (x.stdout or '')
        last = [l.strip() for l in out.splitlines() if l.strip()][-2:]
        return f'HUNG: still running after {seconds} s, ended', last or ['(nothing printed)']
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
    p, f = run(REF.replace(a, b), 60 if name.endswith('(hangs)') else 600)
    if p == 'BUILD FAILED' or p.startswith('HUNG'):
        print(f'{name:48s} {p}  {f}', flush=True); continue
    caught = f or p.startswith('no summary')
    print(f'{name:48s} {"CAUGHT" if caught else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W, ignore_errors=True)
