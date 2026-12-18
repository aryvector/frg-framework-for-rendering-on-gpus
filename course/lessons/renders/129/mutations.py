# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 129's mutations: each one change to the reference engine's Lesson 129 code (refimpl.cpp), a mistake against
one of the page's rules of Steps 8 to 10. Test129ShadowRays.cpp must catch every one not marked "(passes)".
    python mutations.py <your course folder> > mutations.out      (in a shell where cl runs: a VS Developer prompt)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357,
shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the one test that needs a GPU.
The tests (TestMain.cpp, TestCraft.cpp and Test129ShadowRays.cpp: 4 + 17 = 21 tests) are compiled once, before the
loop, with TestEngine.bat's flags, against the reference's headers copied over the course's; each mutation compiles
the changed refimpl.cpp again, links, and runs the tests.
In cmd, `set "ONLY=name|name"` first runs only those (with "unchanged"); `set PART=k/n` runs every n-th mutation from
the k-th (part 1 also runs "unchanged"); `set KEEP=file` keeps the whole test output of the last run in that file;
`set DRYRUN=1` only checks the search strings.
Verdicts: CAUGHT when a test fails or crashes, or the whole program ends before the tests' summary (its exit code and
last line printed); MISSED when every test passed; BUILD FAILED when it does not compile.
A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading", and the
run shows that the tests pass. The first line names the validation layer that ran."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
M = [
    ('offset: sign of the coordinate ignored', "uint32_t(p[k] < 0.0f ? -of : of)", "uint32_t(of)"),
    ('offset: 128 steps', "const int32_t of = int32_t(kOffsetIntScale * n[k]);", "const int32_t of = int32_t(128.0f * n[k]);"),
    ('offset: branches swapped', "r[k] = std::fabs(p[k]) < kOffsetOrigin ?", "r[k] = std::fabs(p[k]) > kOffsetOrigin ?"),
    ('offset: near branch without n', "p[k] + kOffsetFloatScale * n[k] : stepped", "p[k] + kOffsetFloatScale : stepped"),
    ('offset: always steps', "r[k] = std::fabs(p[k]) < kOffsetOrigin ? p[k] + kOffsetFloatScale * n[k] : stepped;", "r[k] = stepped;"),
    ('lift: 256 times the spacing', "    return std::bit_cast<float>(std::bit_cast<uint32_t>(m) + uint32_t(kOffsetIntScale)) - m;", "    return kOffsetIntScale * (std::nextafter(m, 2.0f * m) - m);"),
    ('lift: sign kept', "    const float m = std::fabs(magnitude);\n    if (m < kOffsetOrigin)", "    const float m = magnitude;\n    if (m < kOffsetOrigin)"),
    ('lift: zero near the origin', "    if (m < kOffsetOrigin) return kOffsetFloatScale;", "    if (m < kOffsetOrigin) return 0.0f;"),
    ('largest: lift at the power, not under it', "OffsetLift(std::nextafter(2.0f * p, 0.0f)) < gap", "OffsetLift(2.0f * p) < gap"),
    ('largest: equal to the gap allowed', "OffsetLift(std::nextafter(2.0f * p, 0.0f)) < gap", "OffsetLift(std::nextafter(2.0f * p, 0.0f)) <= gap"),
    ('largest: no zero for a tiny gap', "    if (!(kOffsetFloatScale < gap)) return 0.0f;\n", ""),
    ('offset: at kOffsetOrigin still fixed', "r[k] = std::fabs(p[k]) < kOffsetOrigin ?", "r[k] = std::fabs(p[k]) <= kOffsetOrigin ?"),
    ('lift: at kOffsetOrigin still fixed', "    if (m < kOffsetOrigin) return kOffsetFloatScale;", "    if (m <= kOffsetOrigin) return kOffsetFloatScale;"),
    ('largest: a NaN gap not refused', "    if (!(kOffsetFloatScale < gap)) return 0.0f;\n", "    if (gap <= kOffsetFloatScale) return 0.0f;\n"),
    ('ray: flipped for a light in the plane', "n[2] * toLight[2] < 0.0f) n = {", "n[2] * toLight[2] <= 0.0f) n = {"),
    ('ray: direction from p, distance from the origin', "    ray.direction = distance > 0.0f ? Vec3{d[0] / distance, d[1] / distance, d[2] / distance} : n;", "    { const float L = std::sqrt(toLight[0] * toLight[0] + toLight[1] * toLight[1] + toLight[2] * toLight[2]); ray.direction = L > 0.0f ? Vec3{toLight[0] / L, toLight[1] / L, toLight[2] / L} : n; }"),
    ('ray: no normal at distance 0', "    ray.direction = distance > 0.0f ? Vec3{d[0] / distance, d[1] / distance, d[2] / distance} : n;", "    ray.direction = Vec3{d[0] / distance, d[1] / distance, d[2] / distance};"),
    ('ray: never flipped', "    if (n[0] * toLight[0] + n[1] * toLight[1] + n[2] * toLight[2] < 0.0f) n = {-n[0], -n[1], -n[2]};", ""),
    ('ray: origin not offset', "    ray.origin = OffsetRayOrigin(p, n);", "    ray.origin = p;"),
    ('ray: direction from p', "    const Vec3 d{light[0] - ray.origin[0], light[1] - ray.origin[1], light[2] - ray.origin[2]};", "    const Vec3 d = toLight;"),
    ('ray: tmin 0.001', "    ray.tmin = 0.0f;", "    ray.tmin = 0.001f;"),
    ('ray: tmax the whole distance', "    ray.tmax = distance * (1.0f - 1e-4f);", "    ray.tmax = distance;"),
    ('ray: direction not normalised', "Vec3{d[0] / distance, d[1] / distance, d[2] / distance} : n;", "d : n;"),
    ('lights: distance not squared', "lights[i].intensity / d2 :", "lights[i].intensity / std::sqrt(d2) :"),
    ('lights: at the point scores 0', "std::numeric_limits<float>::infinity(), i});", "0.0f, i});"),
    ('lights: smallest first', "return a.first > b.first; });", "return a.first < b.first; });"),
    # MSVC 19.51's std::sort keeps forty equal lights in index order, but not forty of two scores (renders/cpu.out,
    # part 8): the test's forty lights of two scores catch it.
    ('lights: unstable sort', "    std::stable_sort(scored.begin(), scored.end(),", "    std::sort(scored.begin(), scored.end(),"),
    ('lights: budget ignored', "for (uint32_t k = 0; k < scored.size() && k < budget; ++k)", "for (uint32_t k = 0; k < scored.size(); ++k)"),
    ('lights: one past the budget', "for (uint32_t k = 0; k < scored.size() && k < budget; ++k)", "for (uint32_t k = 0; k < scored.size() && k <= budget; ++k)"),
    # Added 11 November, with the test checks that close the gaps the reviews found.
    ('offset: rounded', 'const int32_t of = int32_t(kOffsetIntScale * n[k]);', 'const int32_t of = int32_t(std::lround(kOffsetIntScale * n[k]));'),
    # FRG edition (13 November 2026), one for each rule of Steps 8 and 9 that had none: each coordinate on its own
    # (Step 8); where the doubling starts, and where it stops (Step 9). The start is caught since the test asks
    # LargestMagnitudeFor(2e-5f) == 0.5f (a start at 1 says 1); the stop is expected to pass: no test asks for a gap
    # near 1e30.
    ("offset: z's steps on every axis", "const int32_t of = int32_t(kOffsetIntScale * n[k]);", "const int32_t of = int32_t(kOffsetIntScale * n[2]);"),
    ('largest: starts at 1', "    float p = kOffsetOrigin;\n", "    float p = 1.0f;\n"),
    ('largest: no stop at 1e30 (passes)', "while (p < 1e30f && OffsetLift(", "while (OffsetLift("),
    # 22 November 2026, with the sum made unsigned: the signed sum gives the same floats wherever it does not overflow,
    # and no test can ask for an overflow's result, so this one is expected to pass (renders/cpu.out, part 7).
    ('offset: the sum as int32_t (passes)', "std::bit_cast<uint32_t>(p[k]) + uint32_t(p[k] < 0.0f ? -of : of)", "std::bit_cast<int32_t>(p[k]) + (p[k] < 0.0f ? -of : of)"),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='mut129-'))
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
for t in ('TestMain', 'TestCraft', 'Test129ShadowRays'):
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
