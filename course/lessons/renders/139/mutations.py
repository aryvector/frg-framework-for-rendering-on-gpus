# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 139's mutations: each one change to the reference engine's Lesson 139 code; Test139Random.cpp must catch every
one, and the compiler must refuse every one whose name ends "(does not build)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test139Random) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run, one
mutation at a time. The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation).
ONLY='name|name' runs only those (with "unchanged"); python3 /home/you/frgtools/mutcheck.py 139 counts the search
strings without running anything.
Each line: the mutation, CAUGHT (a test failed, or crashed: a crash ends the run on Linux, and the test framework prints
CRASHED for the test it was in) or MISSED, the passing count, and the FAILED and CRASHED lines; or BUILD FAILED and the
compiler's first two error lines. The last seven were added for the FRG edition (13 November 2026), one for each rule
that had none."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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
    # added for the FRG edition (13 November 2026), one for each rule that had none. A name ending "(does not build)"
    # breaks a rule the compiler holds the code to: its verdict is BUILD FAILED, with the compiler's first error lines.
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
for name, a, b in M: assert REF.count(a) == 1, name

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test139Random'):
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
