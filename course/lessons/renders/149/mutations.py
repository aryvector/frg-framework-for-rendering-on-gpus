# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 149's mutations: each one change to the reference implementation's Lesson 149 code;
Test149ReservoirValidation.cpp must catch every one, the compiler must refuse every one whose name ends "(does not
build)", and one whose name ends "(passes)" breaks a rule no test can see (the page says that rule is checked only by
reading it).
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test149ReservoirValidation) are compiled once, before the loop; refimpl.cpp is compiled
as lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run,
one mutation at a time. The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation).
ONLY='name|name' runs only those (with "unchanged"); python3 /home/you/frgtools/mutcheck.py 149 counts the search
strings without running anything.
Each line: the mutation, CAUGHT (a test failed, or crashed: a crash ends the run on Linux, and the test framework prints
CRASHED for the test it was in) or MISSED, the passing count, and the FAILED and CRASHED lines; or BUILD FAILED and the
compiler's first two error lines. The last seven were added for the FRG edition (13 November 2026), one for each rule that
had none."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    ('validate: only W tested for finite', "if (!std::isfinite(r.contributionWeight) || !std::isfinite(r.weightSum)) { ++h.notFinite; bad = true; }", "if (!std::isfinite(r.contributionWeight)) { ++h.notFinite; bad = true; }"),
    ('validate: NaN by comparison', "if (!std::isfinite(r.contributionWeight) || !std::isfinite(r.weightSum)) { ++h.notFinite; bad = true; }", "if (r.contributionWeight > 1e30f || r.weightSum > 1e30f) { ++h.notFinite; bad = true; }"),
    ('validate: <= lightCount', "r.sample >= lightCount) { ++h.lightOutOfRange;", "r.sample > lightCount) { ++h.lightOutOfRange;"),
    ('validate: light checked without W', "if (r.contributionWeight > 0.0f && r.sample >= lightCount)", "if (r.sample >= lightCount)"),
    ('validate: >= cap', "if (r.count > cap) { ++h.countOverCap;", "if (r.count >= cap) { ++h.countOverCap;"),
    ('validate: bad counted per problem', "if (bad) { if (h.bad == 0u) h.firstBad = i; ++h.bad; }", "if (bad) { if (h.bad == 0u) h.firstBad = i; h.bad += 1u + (r.count > cap); }"),
    ('validate: the last bad remembered', "if (bad) { if (h.bad == 0u) h.firstBad = i; ++h.bad; }", "if (bad) { h.firstBad = i; ++h.bad; }"),
    ('bias: divide by n', "e.standardError = std::sqrt(q / double(v.size() - 1)) / std::sqrt(double(v.size()));", "e.standardError = std::sqrt(q / double(v.size())) / std::sqrt(double(v.size()));"),
    ('bias: no square root of n', "e.standardError = std::sqrt(q / double(v.size() - 1)) / std::sqrt(double(v.size()));", "e.standardError = std::sqrt(q / double(v.size() - 1));"),
    ('bias: no tolerance for crumbs', "    if (e.standardError <= tiny) e.z", "    if (e.standardError <= 0.0) e.z"),
    ('bias: z unsigned', "    else e.z = e.bias / e.standardError;", "    else e.z = std::fabs(e.bias) / e.standardError;"),
    ('bias: the sign of z kept', "e.significant = std::fabs(e.z) > threshold;", "e.significant = e.z > threshold;"),
    ('bias: no renders, no infinity', "if (v.empty()) { e.standardError = std::numeric_limits<double>::infinity(); return e; }", "if (v.empty()) return e;"),
    ('bias: one render, no infinity', "if (v.size() < 2) { e.standardError = std::numeric_limits<double>::infinity(); return e; }", "if (v.size() < 2) return e;"),
    ('renders: no step back', "    while (n > 2u && double(n - 1u) >= x * (1.0 - 1e-12)) --n;\n", ""),
    ('renders: at least 1', "    return std::max(n, 2u);\n}\n} // namespace FRG::PathTracing\n#include <PathTracing/Denoiser.hpp>", "    return std::max(n, 1u);\n}\n} // namespace FRG::PathTracing\n#include <PathTracing/Denoiser.hpp>"),
    ('renders: the sign kept', "const double x = (threshold * spread / std::fabs(bias)) * (threshold * spread / std::fabs(bias));", "const double x = (threshold * spread / bias) * std::fabs(threshold * spread / bias);"),
    # Added by the 8 November review: each of these passed every test before the checks that now catch them.
    ('validate: weightSum not tested negative', "if (r.contributionWeight < 0.0f || r.weightSum < 0.0f)", "if (r.contributionWeight < 0.0f)"),
    ('validate: light out of range for W != 0', "if (r.contributionWeight > 0.0f && r.sample >= lightCount)", "if (r.contributionWeight != 0.0f && r.sample >= lightCount)"),
    ('validate: no count for W != 0', "if (r.contributionWeight > 0.0f && r.count == 0u)", "if (r.contributionWeight != 0.0f && r.count == 0u)"),
    ('bias: significant on the threshold', "e.significant = std::fabs(e.z) > threshold;", "e.significant = std::fabs(e.z) >= threshold;"),
    ('bias: infinity without its sign', "std::numeric_limits<double>::infinity() * (e.bias > 0 ? 1 : -1)", "std::numeric_limits<double>::infinity()"),
    ('bias: an absolute tiny', "const double tiny = 1e-12 * std::max(1.0, std::fabs(e.mean));", "const double tiny = 1e-12;"),
    ('renders: no 32-bit guard', "    if (x >= 4294967295.0) return UINT32_MAX;\n", ""),
    # Added 11 November, with the test checks that close the gaps the reviews found (B_NOTES, FOR THE MAINTAINER).
    ('validate: cap only while W > 0', 'if (r.count > cap) { ++h.countOverCap;', 'if (r.contributionWeight > 0.0f && r.count > cap) { ++h.countOverCap;'),
    # Added for the FRG edition (13 November 2026), one for each rule that had none. A name ending "(does not build)"
    # breaks a rule the compiler holds the code to; one ending "(passes)" breaks a rule no test can see.
    ('validate: weight without count not checked', "        if (r.contributionWeight > 0.0f && r.count == 0u) { ++h.weightWithoutCount; bad = true; }\n", ""),
    ('validate: checked not counted', "        ++h.checked;\n", ""),
    ('bias: renders not counted', "BiasEstimate e; e.renders = uint32_t(v.size());", "BiasEstimate e;"),
    ('bias: no bias for one render (passes)', "e.bias = e.mean - exact;\n    if (v.size() < 2) { e.standardError = std::numeric_limits<double>::infinity(); return e; }",
     "\n    if (v.size() < 2) { e.standardError = std::numeric_limits<double>::infinity(); return e; }\n    e.bias = e.mean - exact;"),
    ('renders: a bias of 0 needs 2', "if (bias == 0.0) return UINT32_MAX;", "if (bias == 0.0) return 2u;"),
    ('renders: if, not while (passes)', "    while (n > 2u && double(n - 1u) >= x * (1.0 - 1e-12)) --n;", "    if (n > 2u && double(n - 1u) >= x * (1.0 - 1e-12)) --n;"),
    ('renders: noexcept left off (does not build)', "uint32_t RendersToDetect(double bias, double spread, double threshold) noexcept {",
     "uint32_t RendersToDetect(double bias, double spread, double threshold) {"),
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
for t in ('TestMain', 'TestCraft', 'Test149ReservoirValidation'):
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
