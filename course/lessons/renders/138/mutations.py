# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 138's mutations: each one change to the reference engine's Lesson 138 code; Test138Accumulation.cpp must catch
every one.
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test138Accumulation) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run,
one mutation at a time. The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation).
Every replacement is padded with blank lines to its search string's line count (pad), so a mutation changes one piece
and every later piece keeps its #line.
ONLY='name|name' runs only those (with "unchanged").
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died and took the tests after it with it; MISSED
when nothing failed; BUILD FAILED when it does not compile (the three "noexcept left out" are meant to: a definition
must repeat its declaration's noexcept). Every rule of the page's Steps 8 to 10 has at least one mutation below."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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
for name, a, b in M: assert REF.count(a) == 1, name


def pad(a, b):
    """b, with blank lines added so that it has as many lines as a: the pieces after the mutated one keep their #line."""
    return b + '\n' * max(0, a.count('\n') - b.count('\n'))


W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test138Accumulation'):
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
    p, f = run(REF.replace(a, pad(a, b)))
    v = verdict(p, f)
    shown = p.split(".")[0] if v in ('CAUGHT', 'MISSED', 'CRASHED') else ''
    print(f'{name:40s} {v} {shown}  {f}', flush=True)
shutil.rmtree(W)
