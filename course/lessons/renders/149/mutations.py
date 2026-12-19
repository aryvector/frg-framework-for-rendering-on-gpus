# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 149's mutations: each one change to the reference engine's Lesson 149 code (refimpl.cpp), a mistake against
one of the page's rules of Steps 8 to 10. Test149ReservoirValidation.cpp must catch every one, except the two whose
names end "(passes)", which break a rule the page says is checked only by reading, and the one whose name ends "(does
not build)", which must not compile (a definition repeats its declaration's noexcept).
    python mutations.py <your course folder> > mutations.out      (in a shell where cl runs: a VS Developer prompt)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357,
shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the one test that needs a GPU.
The tests (TestMain.cpp, TestCraft.cpp and Test149ReservoirValidation.cpp: 4 + 8 = 12 tests) are compiled once, before
the loop, with TestEngine.bat's flags, against the reference's headers copied over the course's; each mutation compiles
the changed refimpl.cpp again, links, and runs the tests.
In cmd, `set "ONLY=name|name"` first runs only those (with "unchanged"); `set KEEP=file` keeps the whole test output
of the last run in that file; `set DRYRUN=1` only checks the search strings.
Verdicts: CAUGHT when a test fails or crashes, or the whole program ends before the tests' summary (its exit code and
last line printed); MISSED when every test passed; BUILD FAILED when it does not compile, with cl's first error.
The first line names the validation layer that ran.
The last seven were added for the FRG edition (13 November 2026), one for each rule that had none."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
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

for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='mut149-'))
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
for t in ('TestMain', 'TestCraft', 'Test149ReservoirValidation'):
    subprocess.run(['cl'] + FLAGS + ['/c', f'tests\\{t}.cpp', f'/Fo:{t}.obj'], cwd=F, check=True, capture_output=True)
    TESTS.append(f'{t}.obj')


def errors(text):
    """cl's first error, without the folder the file was compiled in."""
    return [re.sub(r'^.*[\\/]', '', l.strip()) for l in (text or '').splitlines() if re.search(r'error (C|LNK)\d', l)][:1]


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
    if os.environ.get('KEEP'):                        # the whole test output of the last run, kept
        Path(os.environ['KEEP']).write_text(r.stdout + r.stderr, encoding='utf-8')
    lines = r.stdout.splitlines()
    named = [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), None)
    if passing is None:                               # the whole program ended before its summary: caught
        last = next((l.strip() for l in reversed(lines) if l.strip()), '(nothing printed)')
        return f'no summary: the test program ended with exit code 0x{r.returncode & 0xFFFFFFFF:08X}', named + [
            'last line: ' + last]
    return passing, named


ONLY = os.environ.get('ONLY', '')
layer = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, errors='replace').stdout
found = re.search(r'VK_LAYER_KHRONOS_validation\b.*?(\d+\.\d+\.\d+)', layer)
print(f'the validation layer: {found.group(1) if found else "not found"}', flush=True)
p, f = run(REF)
print(f'{"unchanged":48s} {p.split(".")[0]}  {f}', flush=True)
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    if p == 'BUILD FAILED':
        print(f'{name:48s} BUILD FAILED  {f}', flush=True); continue
    caught = f or p.startswith('no summary')
    print(f'{name:48s} {"CAUGHT" if caught else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W, ignore_errors=True)
