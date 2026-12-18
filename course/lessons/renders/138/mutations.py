# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 138's mutations: each one change to the reference engine's Lesson 138 code (refimpl.cpp), a mistake against
one of the page's rules of Steps 8 to 10. Test138Accumulation.cpp must catch every one, except the three the page says
are checked only by reading ("valid: one number of the camera", "next: the weight in float", "frames: if, not while")
and the three "noexcept left out", which must not compile (a definition repeats its declaration's noexcept).
    python mutations.py <your course folder> > mutations.out      (in a shell where cl runs: a VS Developer prompt)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357,
shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the one test that needs a GPU.
The tests (TestMain.cpp, TestCraft.cpp and Test138Accumulation.cpp: 4 + 11 = 15 tests) are compiled once, before the
loop, with TestEngine.bat's flags, against the reference's headers copied over the course's; each mutation compiles
the changed refimpl.cpp again, links, and runs the tests.
In cmd, `set "ONLY=name|name"` first runs only those (with "unchanged"); `set KEEP=file` keeps the whole test output
of the last run in that file; `set DRYRUN=1` only checks the search strings.
Verdicts: CAUGHT when a test fails or crashes, or the whole program ends before the tests' summary (its exit code and
last line printed); MISSED when every test passed; BUILD FAILED when it does not compile, with cl's first error.
The first line names the validation layer that ran."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
M = [
    ('valid: the camera ignored', "    return a.viewProjection == b.viewProjection && a.sceneVersion == b.sceneVersion", "    return a.sceneVersion == b.sceneVersion"),
    ('valid: the scene version ignored', "a.viewProjection == b.viewProjection && a.sceneVersion == b.sceneVersion && a.extent.width", "a.viewProjection == b.viewProjection && a.extent.width"),
    ('valid: the width ignored', " && a.extent.width == b.extent.width &&\n", " &&\n"),
    ('valid: the bounces ignored', " && a.maxBounces == b.maxBounces;", ";"),
    ('next: an empty state not a reset', "    step.reset = s.frames == 0u || !AccumulationStillValid(s.key, now);", "    step.reset = !AccumulationStillValid(s.key, now);"),
    ('next: samples kept on a reset', "    if (step.reset) { s.frames = 0u; s.samples = 0u; s.key = now; }", "    if (step.reset) { s.frames = 0u; s.key = now; }"),
    ('next: the key not kept', "    if (step.reset) { s.frames = 0u; s.samples = 0u; s.key = now; }", "    if (step.reset) { s.frames = 0u; s.samples = 0u; }"),
    ('next: frames not reset', "    if (step.reset) { s.frames = 0u; s.samples = 0u; s.key = now; }", "    if (step.reset) { s.samples = 0u; s.key = now; }"),
    ('next: weighted by frames', "    step.weight = float(double(spp) / double(s.samples + spp));", "    step.weight = float(1.0 / double(s.frames + 1u));"),
    ('next: weight after counting', "    step.weight = float(double(spp) / double(s.samples + spp));\n    s.frames += 1u; s.samples += spp;", "    s.frames += 1u; s.samples += spp;\n    step.weight = float(double(spp) / double(s.samples + spp));"),
    ('next: frame after counting', "    step.frame = s.frames;", "    step.frame = s.frames + 1u;"),
    ('next: samples not counted', "    s.frames += 1u; s.samples += spp;", "    s.frames += 1u;"),
    ('accumulate: green from red', "a[1] + (x[1] - a[1]) * w", "a[1] + (x[0] - a[1]) * w"),
    ('accumulate: the sample, not the change', "return {a[0] + (x[0] - a[0]) * w,", "return {a[0] + x[0] * w,"),
    ('noise: frames only', "    return sigma / std::sqrt(double(frames) * double(spp));", "    return sigma / std::sqrt(double(frames));"),
    ('frames: no step back', "    while (n > 1u && ExpectedNoise(sigma, spp, n - 1u) <= target * (1.0 + 1e-12)) --n;", ""),
    ('frames: rounded down', "    uint64_t n = r <= 1.0 ? 1u : uint64_t(std::ceil(r));", "    uint64_t n = r <= 1.0 ? 1u : uint64_t(std::floor(r));"),
    ('frames: no allowance', "<= target * (1.0 + 1e-12)) --n;", "<= target) --n;"),
    ('moving: 1 - alpha', "return sigma * std::sqrt(alpha / (2.0 - alpha));", "return sigma * std::sqrt(alpha / (1.0 - alpha));"),
    ('moving: no root', "return sigma * std::sqrt(alpha / (2.0 - alpha));", "return sigma * alpha / (2.0 - alpha);"),
    ('valid: the height ignored', " &&\n           a.extent.height == b.extent.height &&", " &&\n          "),
    ('noise: no infinity branch', "    if (frames == 0u || spp == 0u) return std::numeric_limits<double>::infinity();\n    return sigma / std::sqrt(double(frames) * double(spp));",
     "    return sigma / std::sqrt(double(frames) * double(spp));"),
    ('noise: no samples not infinite', "    if (frames == 0u || spp == 0u) return std::numeric_limits<double>::infinity();",
     "    if (frames == 0u) return std::numeric_limits<double>::infinity();"),
    ('frames: no at-least-1', "    uint64_t n = r <= 1.0 ? 1u : uint64_t(std::ceil(r));", "    uint64_t n = uint64_t(std::ceil(r));"),
    # added for the FRG edition (13 November 2026): one for each rule of Steps 8 to 10 that had none, and two for the
    # page's "checked only by reading it" (one number of the camera, the step back as an if)
    ('valid: one number of the camera', "    return a.viewProjection == b.viewProjection && a.sceneVersion == b.sceneVersion", "    return a.viewProjection[12] == b.viewProjection[12] && a.sceneVersion == b.sceneVersion"),
    ('next: a changed key not a reset', "    step.reset = s.frames == 0u || !AccumulationStillValid(s.key, now);", "    step.reset = s.frames == 0u;"),
    ('next: the weight in float', "    step.weight = float(double(spp) / double(s.samples + spp));", "    step.weight = float(spp) / float(s.samples + spp);"),
    ('next: noexcept left out (does not compile)', "AccumulationStep NextAccumulationFrame(AccumulationState& s, const AccumulationKey& now, uint32_t spp) noexcept {", "AccumulationStep NextAccumulationFrame(AccumulationState& s, const AccumulationKey& now, uint32_t spp) {"),
    ('noise: noexcept left out (does not compile)', "double ExpectedNoise(double sigma, uint32_t spp, uint64_t frames) noexcept {", "double ExpectedNoise(double sigma, uint32_t spp, uint64_t frames) {"),
    ('frames: if, not while', "    while (n > 1u && ExpectedNoise(sigma, spp, n - 1u) <= target * (1.0 + 1e-12)) --n;", "    if (n > 1u && ExpectedNoise(sigma, spp, n - 1u) <= target * (1.0 + 1e-12)) --n;"),
    ('frames: noexcept left out (does not compile)', "uint64_t FramesToReach(double sigma, uint32_t spp, double target) noexcept {", "uint64_t FramesToReach(double sigma, uint32_t spp, double target) {"),
]

for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='mut138-'))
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
for t in ('TestMain', 'TestCraft', 'Test138Accumulation'):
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
