# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 144's mutations: each one change to the reference engine's Lesson 144 code; Test144LowDiscrepancy.cpp must catch
every one, and the compiler must refuse every one whose name ends "(does not build)". (The mistake that hangs the run,
SobolDimension1's loop never shifting i, is hang.py's.)
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test144LowDiscrepancy) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run, one
mutation at a time. The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation).
ONLY='name|name' runs only those (with "unchanged"); python3 /home/you/frgtools/mutcheck.py 144 counts the search
strings without running anything.
Each line: the mutation, CAUGHT (a test failed, or crashed) or MISSED, the passing count, and the FAILED and CRASHED
lines; or BUILD FAILED and the compiler's first two error lines. A name ending "(passes)" is meant to pass every test. The last
nine were added for the FRG edition (13 November 2026, and "stratified: noexcept added" in phase B, 21 November), one
for each rule that had none."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    ('reverse: no swap of single bits', "    x = ((x >> 1) & 0x55555555u) | ((x & 0x55555555u) << 1); x = ((x >> 2) & 0x33333333u) | ((x & 0x33333333u) << 2);",
     "    x = ((x >> 2) & 0x33333333u) | ((x & 0x33333333u) << 2);"),
    ('reverse: halves not swapped', "    return (x >> 16) | (x << 16);\n}\nuint32_t SobolDimension0", "    return x;\n}\nuint32_t SobolDimension0"),
    ('dimension 0: the index itself', "uint32_t SobolDimension0(uint32_t i) noexcept { return ReverseBits(i); }", "uint32_t SobolDimension0(uint32_t i) noexcept { return i; }"),
    ('dimension 1: v >>= 1', "    for (; i; i >>= 1u, v ^= v >> 1u) if (i & 1u) r ^= v;", "    for (; i; i >>= 1u, v >>= 1u) if (i & 1u) r ^= v;"),
    ('dimension 1: v starts at 1 << 30', "    uint32_t r = 0u, v = 1u << 31;\n    for (; i;", "    uint32_t r = 0u, v = 1u << 30;\n    for (; i;"),
    ('dimension 1: OR, not XOR', "    for (; i; i >>= 1u, v ^= v >> 1u) if (i & 1u) r ^= v;", "    for (; i; i >>= 1u, v ^= v >> 1u) if (i & 1u) r |= v;"),
    ('scramble: no reversal first', "    x = ReverseBits(x);\n    x += seed;", "    x += seed;"),
    ('scramble: no reversal after', "x ^= x * 0x8d22f6e6u;\n    return ReverseBits(x);", "x ^= x * 0x8d22f6e6u;\n    return x;"),
    ('scramble: the seed not added', "    x = ReverseBits(x);\n    x += seed;", "    x = ReverseBits(x);"),
    ('scramble: an odd constant', "x ^= x * 0x6c50b47cu;", "x ^= x * 0x6c50b47du;"),
    ('scramble: the seed XORed after', "    x = ReverseBits(x);\n    x += seed; x ^= x * 0x6c50b47cu; x ^= x * 0xb82f1e52u; x ^= x * 0xc7afe638u; x ^= x * 0x8d22f6e6u;",
     "    x = ReverseBits(x);\n    x ^= x * 0x6c50b47cu; x ^= x * 0xb82f1e52u; x ^= x * 0xc7afe638u; x ^= x * 0x8d22f6e6u; x ^= seed;"),
    ('point: one seed for both', "ToUnitFloat(OwenScramble(SobolDimension1(i), sy))};", "ToUnitFloat(OwenScramble(SobolDimension1(i), sx))};"),
    ('point: dimension 0 twice', "ToUnitFloat(OwenScramble(SobolDimension1(i), sy))};", "ToUnitFloat(OwenScramble(SobolDimension0(i), sy))};"),
    ('stratified: any count', "    if (n == 0 || (n & (n - 1)) != 0) return false;", "    if (n == 0) return false;"),
    ('stratified: no points', "    if (n == 0 || (n & (n - 1)) != 0) return false;", "    if ((n & (n - 1)) != 0) return false;"),
    ('stratified: squares only', "    for (uint32_t a = 0; a <= k; ++a) {\n        std::set<uint64_t> cells;", "    for (uint32_t a = k / 2; a <= k / 2; ++a) {\n        std::set<uint64_t> cells;"),
    ('stratified: the last grid skipped', "    for (uint32_t a = 0; a <= k; ++a) {\n        std::set<uint64_t> cells;", "    for (uint32_t a = 0; a < k; ++a) {\n        std::set<uint64_t> cells;"),
    ('stratified: rows from a', "const uint64_t cx = uint64_t(double(p[0]) * double(1u << a)), cy = uint64_t(double(p[1]) * double(1u << (k - a)));",
     "const uint64_t cx = uint64_t(double(p[0]) * double(1u << a)), cy = uint64_t(double(p[1]) * double(1u << a));"),
    # added for the FRG edition (13 November 2026), one for each rule that had none. A name ending "(does not build)"
    # breaks a rule the compiler holds the code to: its verdict is BUILD FAILED, with the compiler's first error lines.
    ('reverse: noexcept left off (does not build)', "uint32_t ReverseBits(uint32_t x) noexcept {", "uint32_t ReverseBits(uint32_t x) {"),
    ('dimension 1: v an int (1 << 31)', "    uint32_t r = 0u, v = 1u << 31;\n    for (; i;", "    uint32_t r = 0u; int v = 1 << 31;\n    for (; i;"),
    ('dimension 1: bits taken highest first', "    for (; i; i >>= 1u, v ^= v >> 1u) if (i & 1u) r ^= v;",
     "    for (uint32_t b = 0u; b < 32u; ++b, v ^= v >> 1u) if (i & (0x80000000u >> b)) r ^= v;"),
    ('scramble: two constants swapped', "x ^= x * 0x6c50b47cu; x ^= x * 0xb82f1e52u;", "x ^= x * 0xb82f1e52u; x ^= x * 0x6c50b47cu;"),
    ('stratified: cells rounded, not floored', "const uint64_t cx = uint64_t(double(p[0]) * double(1u << a)), cy = uint64_t(double(p[1]) * double(1u << (k - a)));",
     "const uint64_t cx = uint64_t(double(p[0]) * double(1u << a) + 0.5), cy = uint64_t(double(p[1]) * double(1u << (k - a)) + 0.5);"),
    ('stratified: a shared cell not noticed', "        if (cells.size() != n) return false;\n    }\n    return true;",
     "        if (cells.size() > n) return false;\n    }\n    return true;"),
    ('stratified: true after the first grid', "        if (cells.size() != n) return false;\n    }\n    return true;",
     "        if (cells.size() != n) return false;\n        return true;\n    }\n    return true;"),
    # added in phase B (21 November 2026): Step 11's rule that IsStratified is not noexcept, as its header declares it.
    ('stratified: noexcept added (does not build)', "bool IsStratified(std::span<const Point2> points) {", "bool IsStratified(std::span<const Point2> points) noexcept {"),
    # A name ending "(passes)" breaks no rule a test can see: the run shows the tests pass, and the page says "checked only
    # by reading it". Wider arithmetic gives the same low 32 bits: adding, multiplying and XOR carry only upwards.
    ('scramble: in 64 bits (passes)', "    x += seed; x ^= x * 0x6c50b47cu; x ^= x * 0xb82f1e52u; x ^= x * 0xc7afe638u; x ^= x * 0x8d22f6e6u;",
     "    uint64_t w = x; w += seed; w ^= w * 0x6c50b47cu; w ^= w * 0xb82f1e52u; w ^= w * 0xc7afe638u; w ^= w * 0x8d22f6e6u; x = uint32_t(w);"),
]
for name, a, b in M: assert REF.count(a) == 1, name

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test144LowDiscrepancy'):
    o = W / f'{t}.o'
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(o)], cwd=FRG, check=True)
    TESTS.append(str(o))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src):
    try:
        objs = fastref.objects(src, FLAGS, cwd=FRG)    # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or ''))
    b = subprocess.run(['g++', *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=FRG, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=FRG, capture_output=True, text=True, env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', []
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s*\d+ of \d+ passing', l)), 'the run ended: 0 of ?')   # a crash ends the run on Linux
    return passing, [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]


p, f = run(REF)
print(f'{"unchanged":44s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')   # 'a|b': run only these, for a quick check
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    if p == 'BUILD FAILED' or p.startswith('TIMED OUT'):
        print(f'{name:44s} {p}  {f}', flush=True)
    else:
        print(f'{name:44s} {"CAUGHT" if f else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(FRG)), ignore_errors=True)   # this run's objects
