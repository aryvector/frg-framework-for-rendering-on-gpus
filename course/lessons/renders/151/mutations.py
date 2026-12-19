# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 151's mutations: each one change to the reference engine's Lesson 151 code (refimpl.cpp), a mistake against
one of the page's rules, named with what it changes. Test151Denoiser.cpp must catch every one not marked "(does not
build)", and the compiler must refuse every one that is.
    python mutations.py <your course folder> > mutations.out      (in a shell where cl runs: a VS Developer prompt)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357,
shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the test that runs a compute shader.
The tests (TestMain.cpp, TestCraft.cpp and Test151Denoiser.cpp: 4 + 9 = 13 tests) are compiled once, before the loop,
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
    # added by the review of 8 November: the first passed every CPU test before the ramp in "A flat image" (only the
    # GPU test caught it); the second and third read outside the image's buffer
    ('pass: clamped taps', "            if (qx < 0 || qy < 0 || qx >= int(w) || qy >= int(h)) continue;\n            const size_t q = size_t(qy) * w + size_t(qx);", "            const size_t q = size_t(std::clamp(qy, 0, int(h) - 1)) * w + size_t(std::clamp(qx, 0, int(w) - 1));"),
    ('pass: bounds off by one', "qx >= int(w) || qy >= int(h)) continue;", "qx > int(w) || qy > int(h)) continue;"),
    ('pass: no outside check', "            if (qx < 0 || qy < 0 || qx >= int(w) || qy >= int(h)) continue;\n            const size_t q = size_t(qy) * w + size_t(qx);", "            const size_t q = size_t(qy) * w + size_t(qx);"),
    # added 11 November, with the test checks that close the gaps the reviews found
    ('plan: extent not kept', 'DenoiserPlan d; d.extent = e; d.iterations', 'DenoiserPlan d; d.iterations'),
    ('pass: 3 x 3 taps', '        for (int dy = -2; dy <= 2; ++dy) for (int dx = -2; dx <= 2; ++dx) {\n            const int qx = int(x) + dx * step', '        for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {\n            const int qx = int(x) + dx * step'),
    # one for each rule that had none. A name ending "(does not build)" breaks a rule the compiler holds the code to.
    ("kernel: outside the footprint, the edge's weight", "    if (dx < -2 || dx > 2 || dy < -2 || dy > 2) return 0.0f;\n    return kB3Spline[size_t(dx + 2)] * kB3Spline[size_t(dy + 2)];", "    return kB3Spline[size_t(std::clamp(dx, -2, 2) + 2)] * kB3Spline[size_t(std::clamp(dy, -2, 2) + 2)];"),
    ('kernel: noexcept left off (does not build)', "float ATrousWeight(int dx, int dy) noexcept {", "float ATrousWeight(int dx, int dy) {"),
    ('depth: the difference signed', "std::exp(-std::fabs(zp - zq) / (", "std::exp(-(zp - zq) / ("),
    ('pass: the result written into in (does not build)', "        out[p] = sum / weights;\n    }\n}\nDenoiserPlan", "        in[p] = sum / weights;\n    }\n}\nDenoiserPlan"),
    ('plan: all 8 gaps filled', "for (uint32_t i = 0; i < d.iterations; ++i) d.stepWidths[i]", "for (uint32_t i = 0; i < 8u; ++i) d.stepWidths[i]"),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='mut151-'))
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
for t in ('TestMain', 'TestCraft', 'Test151Denoiser'):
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
    print(f'{"unchanged":52s} {p.split(".")[0]}  {f}', flush=True)
for i, (name, a, b) in enumerate(M):
    if i % n != k - 1 or (ONLY and name not in ONLY.split('|')): continue
    p, f = run(REF.replace(a, b))
    if p == 'BUILD FAILED':
        print(f'{name:52s} BUILD FAILED  {f}', flush=True); continue
    if p.startswith('TIMED OUT'):
        print(f'{name:52s} {p}', flush=True); continue
    caught = f or p.startswith('no summary')
    print(f'{name:52s} {"CAUGHT" if caught else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W, ignore_errors=True)
