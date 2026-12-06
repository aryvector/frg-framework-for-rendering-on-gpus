# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 151's mutations: each one change to the reference implementation's Lesson 151 code; Test151Denoiser.cpp must
catch every one, and the compiler must refuse every one whose name ends "(does not build)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test151Denoiser) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run, one
mutation at a time. The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation).
ONLY='name|name' runs only those (with "unchanged"); python3 /home/you/frgtools/mutcheck.py 151 counts the search
strings without running anything.
Each line: the mutation, CAUGHT (a test failed, or crashed: a crash ends the run on Linux, and the test framework prints
CRASHED for the test it was in) or MISSED, the passing count, and the FAILED and CRASHED lines; or BUILD FAILED and the
compiler's first two error lines. The last five were added for the FRG edition (13 November 2026), one for each rule
that had none."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    ('gaps: one more each pass', "uint32_t ATrousStepWidth(uint32_t iteration) noexcept { return 1u << iteration; }", "uint32_t ATrousStepWidth(uint32_t iteration) noexcept { return iteration + 1u; }"),
    ('kernel: a box', "    return kB3Spline[size_t(dx + 2)] * kB3Spline[size_t(dy + 2)];", "    return 1.0f / 25.0f;"),
    ('depth: no floor', "std::max(std::fabs(gradient) * distance, 1e-4f)", "(std::fabs(gradient) * distance)"),
    ('depth: the gradient signed', "std::max(std::fabs(gradient) * distance, 1e-4f)", "std::max(gradient * distance, 1e-4f)"),
    ('depth: sigma left out', "/ (sigma * std::max(std::fabs(gradient) * distance, 1e-4f))", "/ std::max(std::fabs(gradient) * distance, 1e-4f)"),
    ('normal: an absolute value', "std::pow(std::max(0.0f, a[0] * b[0] + a[1] * b[1] + a[2] * b[2]), sigma)", "std::pow(std::fabs(a[0] * b[0] + a[1] * b[1] + a[2] * b[2]), sigma)"),
    ('normal: no power', "std::pow(std::max(0.0f, a[0] * b[0] + a[1] * b[1] + a[2] * b[2]), sigma)", "std::max(0.0f, a[0] * b[0] + a[1] * b[1] + a[2] * b[2])"),
    ('pass: not renormalised', "        out[p] = sum / weights;\n    }\n}\nDenoiserPlan", "        out[p] = sum;\n    }\n}\nDenoiserPlan"),
    ('pass: guides ignored', "            if (g) wt *= DepthWeight(", "            if (false) wt *= DepthWeight("),
    ('pass: the distance without the gap', "std::sqrt(float(dx * dx + dy * dy)) * float(step), g->sigmaDepth)", "std::sqrt(float(dx * dx + dy * dy)), g->sigmaDepth)"),
    ("pass: the tap's gradient", "g->depthGradient[p], std::sqrt", "g->depthGradient[q], std::sqrt"),
    ('pass: no normal weight', "\n                       * NormalWeight(g->normal[p], g->normal[q], g->sigmaNormal);", ";"),
    ('plan: 32-bit pixels', "const uint64_t px = uint64_t(e.width) * e.height;", "const uint64_t px = e.width * e.height;"),
    ('plan: a cap of 7', "d.iterations = std::min(iterations, 8u);", "d.iterations = std::min(iterations, 7u);"),
    ('plan: history 16 bytes', "d.historyBytes = px * 8u;", "d.historyBytes = px * 16u;"),
    # Added by the 8 November review: the first passed every CPU test before the ramp in "A flat image" (only the GPU test
    # caught it); the second and third read outside the image's buffer.
    ('pass: clamped taps', "            if (qx < 0 || qy < 0 || qx >= int(w) || qy >= int(h)) continue;\n            const size_t q = size_t(qy) * w + size_t(qx);", "            const size_t q = size_t(std::clamp(qy, 0, int(h) - 1)) * w + size_t(std::clamp(qx, 0, int(w) - 1));"),
    ('pass: bounds off by one', "qx >= int(w) || qy >= int(h)) continue;", "qx > int(w) || qy > int(h)) continue;"),
    ('pass: no outside check', "            if (qx < 0 || qy < 0 || qx >= int(w) || qy >= int(h)) continue;\n            const size_t q = size_t(qy) * w + size_t(qx);", "            const size_t q = size_t(qy) * w + size_t(qx);"),
    # Added 11 November, with the test checks that close the gaps the reviews found (B_NOTES, FOR THE MAINTAINER).
    ('plan: extent not kept', 'DenoiserPlan d; d.extent = e; d.iterations', 'DenoiserPlan d; d.iterations'),
    ('pass: 3 x 3 taps', '        for (int dy = -2; dy <= 2; ++dy) for (int dx = -2; dx <= 2; ++dx) {\n            const int qx = int(x) + dx * step', '        for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {\n            const int qx = int(x) + dx * step'),
    # Added for the FRG edition (13 November 2026), one for each rule that had none. A name ending "(does not build)"
    # breaks a rule the compiler holds the code to: its verdict is BUILD FAILED, with the compiler's first error lines.
    ("kernel: outside the footprint, the edge's weight", "    if (dx < -2 || dx > 2 || dy < -2 || dy > 2) return 0.0f;\n    return kB3Spline[size_t(dx + 2)] * kB3Spline[size_t(dy + 2)];", "    return kB3Spline[size_t(std::clamp(dx, -2, 2) + 2)] * kB3Spline[size_t(std::clamp(dy, -2, 2) + 2)];"),
    ('kernel: noexcept left off (does not build)', "float ATrousWeight(int dx, int dy) noexcept {", "float ATrousWeight(int dx, int dy) {"),
    ('depth: the difference signed', "std::exp(-std::fabs(zp - zq) / (", "std::exp(-(zp - zq) / ("),
    ('pass: the result written into in (does not build)', "        out[p] = sum / weights;\n    }\n}\nDenoiserPlan", "        in[p] = sum / weights;\n    }\n}\nDenoiserPlan"),
    ('plan: all 8 gaps filled', "for (uint32_t i = 0; i < d.iterations; ++i) d.stepWidths[i]", "for (uint32_t i = 0; i < 8u; ++i) d.stepWidths[i]"),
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
for t in ('TestMain', 'TestCraft', 'Test151Denoiser'):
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
print(f'{"unchanged":52s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')   # 'a|b': run only these, for a quick check
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    if p == 'BUILD FAILED' or p.startswith('TIMED OUT'):
        print(f'{name:52s} {p}  {f}', flush=True)
    else:
        print(f'{name:52s} {"CAUGHT" if f else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
