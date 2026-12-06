# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 129's mutations: each one change to the reference engine's Lesson 129 code; Test129ShadowRays.cpp must catch
every one, except those the page calls checked only by reading them.
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test129ShadowRays) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run,
one mutation at a time. The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation).
ONLY='name|name' runs only those (with "unchanged"); python3 /home/you/frgtools/mutcheck.py 129 counts the search
strings without running anything.
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died and took the tests after it with it; MISSED
when nothing failed; BUILD FAILED when it does not compile. Every rule of the page's Steps 8 to 10 has at least one
mutation below; three were added for the FRG edition (13 November 2026), the last on 22 November."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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
    ('lights: unstable sort', "    std::stable_sort(scored.begin(), scored.end(),", "    std::sort(scored.begin(), scored.end(),"),
    ('lights: budget ignored', "for (uint32_t k = 0; k < scored.size() && k < budget; ++k)", "for (uint32_t k = 0; k < scored.size(); ++k)"),
    ('lights: one past the budget', "for (uint32_t k = 0; k < scored.size() && k < budget; ++k)", "for (uint32_t k = 0; k < scored.size() && k <= budget; ++k)"),
    # Added 11 November, with the test checks that close the gaps the reviews found (B_NOTES, FOR THE MAINTAINER).
    ('offset: rounded', 'const int32_t of = int32_t(kOffsetIntScale * n[k]);', 'const int32_t of = int32_t(std::lround(kOffsetIntScale * n[k]));'),
    # added for the FRG edition (13 November 2026), one for each rule of Steps 8 and 9 that had none: each coordinate on
    # its own (Step 8); where the doubling starts, and where it stops (Step 9). The start is caught since the test asks
    # LargestMagnitudeFor(2e-5f) == 0.5f (a start at 1 says 1; 21 November); the stop is expected to pass: no test asks
    # for a gap near 1e30.
    ("offset: z's steps on every axis", "const int32_t of = int32_t(kOffsetIntScale * n[k]);", "const int32_t of = int32_t(kOffsetIntScale * n[2]);"),
    ('largest: starts at 1', "    float p = kOffsetOrigin;\n", "    float p = 1.0f;\n"),
    ('largest: no stop at 1e30 (passes)', "while (p < 1e30f && OffsetLift(", "while (OffsetLift("),
    # added 22 November 2026 with the sum made unsigned (review E3): the signed sum gives the same floats wherever it
    # does not overflow, and no test can ask for an overflow's result, so this one is expected to pass (renders/ub129.cpp).
    ('offset: the sum as int32_t (passes)', "std::bit_cast<uint32_t>(p[k]) + uint32_t(p[k] < 0.0f ? -of : of)", "std::bit_cast<int32_t>(p[k]) + (p[k] < 0.0f ? -of : of)"),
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
for t in ('TestMain', 'TestCraft', 'Test129ShadowRays'):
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
    passing = next((l.strip() for l in lines if re.match(r'^\s*\d+ of \d+ passing', l)), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith('FAILED')]


def verdict(p, f):
    if p == 'BUILD FAILED': return 'BUILD FAILED'
    if p.startswith('TIMED OUT'): return p
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2))
    if not whole: return 'CRASHED'
    return 'CAUGHT' if f else 'MISSED'


p, f = run(REF)
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')   # 'a|b': run only these, for a quick check
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    v = verdict(p, f)
    shown = p.split(".")[0] if v in ('CAUGHT', 'MISSED', 'CRASHED') else ''
    print(f'{name:40s} {v} {shown}  {f}', flush=True)
shutil.rmtree(W)
