# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 134's mutations: each one change to the reference engine's Lesson 134 code; Test134PathTracer.cpp catches
every one it can, and the rest are named on the page (they do not build, or a rule is checked only by reading it).
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test134PathTracer) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run,
one mutation at a time. The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation;
"path: no size check" is measured at -O0, as the page says). Every replacement is padded with blank lines to its search
string's line count (pad), so a mutation changes one piece and every later piece keeps its #line.
ONLY='name|name' runs only those (with "unchanged"); python3 /home/you/frgtools/mutcheck.py 134 counts the search
strings without running anything. KEEP=file keeps the whole test output of the last run in file (use it with ONLY).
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
    ('camera: right not normalised', "    const Vec3 right = Normalize(Cross(camera.forward, camera.up));", "    const Vec3 right = Cross(camera.forward, camera.up);"),
    ('camera: right the other way', "    const Vec3 right = Normalize(Cross(camera.forward, camera.up));", "    const Vec3 right = Normalize(Cross(camera.up, camera.forward));"),
    ('camera: up as given', "    const Vec3 trueUp = Cross(right, camera.forward);", "    const Vec3 trueUp = camera.up;"),
    ('camera: tan of the whole field', "camera.verticalFovDegrees * 3.14159265358979f / 360.0f", "camera.verticalFovDegrees * 3.14159265358979f / 180.0f"),
    ('camera: no aspect ratio', " * t * float(extent.width) / float(extent.height);", " * t;"),
    ('camera: row 0 at the bottom', "    const float v = (1.0f - 2.0f * (float(y) + jitterY) / float(extent.height)) * t;", "    const float v = (2.0f * (float(y) + jitterY) / float(extent.height) - 1.0f) * t;"),
    ('camera: jitter ignored', "(2.0f * (float(x) + jitterX) / float(extent.width) - 1.0f)", "(2.0f * (float(x) + 0.5f) / float(extent.width) - 1.0f)"),
    ('camera: not normalised', "    return {camera.position, Normalize(Add(camera.forward, Add(Scale(right, u), Scale(trueUp, v))))};", "    return {camera.position, Add(camera.forward, Add(Scale(right, u), Scale(trueUp, v)))};"),
    ('camera: from the origin', "    return {camera.position, Normalize(", "    return {Vec3{0.0f, 0.0f, 0.0f}, Normalize("),
    ('path: one step short', "std::min<size_t>(steps.size(), size_t(maxBounces) + 1u);", "std::min<size_t>(steps.size(), size_t(maxBounces));"),
    ('path: no limit', "std::min<size_t>(steps.size(), size_t(maxBounces) + 1u);", "steps.size();"),
    ('path: no size check', "std::min<size_t>(steps.size(), size_t(maxBounces) + 1u);", "size_t(maxBounces) + 1u;"),
    ('path: emission after the albedo', "        radiance = Add(radiance, Multiply(throughput, steps[i].emission));\n        throughput = Multiply(throughput, steps[i].albedo);", "        throughput = Multiply(throughput, steps[i].albedo);\n        radiance = Add(radiance, Multiply(throughput, steps[i].emission));"),
    ('path: a miss does not end it', "            radiance = Add(radiance, Multiply(throughput, sky));        // the path escapes: the sky, and it is over\n            break;", "            radiance = Add(radiance, Multiply(throughput, sky));        // the path escapes: the sky, and it is over\n            continue;"),
    ('path: a miss adds nothing', "            radiance = Add(radiance, Multiply(throughput, sky));        // the path escapes: the sky, and it is over\n", ""),
    ('path: the sky not weighted', "            radiance = Add(radiance, Multiply(throughput, sky));", "            radiance = Add(radiance, sky);"),
    ('path: emission not weighted', "        radiance = Add(radiance, Multiply(throughput, steps[i].emission));", "        radiance = Add(radiance, steps[i].emission);"),
    ('path: throughput one number', "        throughput = Multiply(throughput, steps[i].albedo);", "        throughput = Scale(throughput, steps[i].albedo[0]);"),
    ('path: throughput not kept', "        throughput = Multiply(throughput, steps[i].albedo);", "        throughput = steps[i].albedo;"),
    ('furnace: one power short', "std::pow(albedo[k], steps)", "std::pow(albedo[k], steps - 1.0f)"),
    ('furnace: albedo 1 as n', "albedo[k] == 1.0f ? emission[k] * steps", "albedo[k] == 1.0f ? emission[k] * (steps - 1.0f)"),
    ('furnace: no albedo 1 case', "albedo[k] == 1.0f ? emission[k] * steps", "false ? emission[k] * steps"),
    ('furnace: steps in 32 bits', "    const float steps = float(maxBounces) + 1.0f;", "    const float steps = float(maxBounces + 1u);"),
    ('plan: rays in 32 bits', "    plan.maxRaysPerFrame = uint64_t(extent.width) * extent.height * samplesPerPixel * (uint64_t(maxBounces) + 1u);", "    plan.maxRaysPerFrame = extent.width * extent.height * samplesPerPixel * (maxBounces + 1u);"),
    ('plan: one ray a path', "    plan.maxRaysPerFrame = uint64_t(extent.width) * extent.height * samplesPerPixel * (uint64_t(maxBounces) + 1u);", "    plan.maxRaysPerFrame = uint64_t(extent.width) * extent.height * samplesPerPixel;"),
    ('plan: bounces not plus one', "samplesPerPixel * (uint64_t(maxBounces) + 1u);", "samplesPerPixel * uint64_t(maxBounces);"),
    ('plan: samples ignored', "    plan.maxRaysPerFrame = uint64_t(extent.width) * extent.height * samplesPerPixel * (uint64_t(maxBounces) + 1u);", "    plan.maxRaysPerFrame = uint64_t(extent.width) * extent.height * (uint64_t(maxBounces) + 1u);"),
    ('plan: 4 bytes a pixel', "    plan.accumulationBytes = uint64_t(extent.width) * extent.height * 16u;", "    plan.accumulationBytes = uint64_t(extent.width) * extent.height * 4u;"),
    ('plan: a group a pixel', "    plan.groups = DispatchFor({extent.width, extent.height, 1u}, local);", "    plan.groups = {extent.width, extent.height, 1u};"),
    ('plan: groups rounded down', "    plan.groups = DispatchFor({extent.width, extent.height, 1u}, local);", "    plan.groups = {extent.width / local.x, extent.height / local.y, 1u};"),
    # added for the FRG edition (13 November 2026): one for each rule of Steps 8 to 10 that had none
    ('camera: aspect in integers', " * t * float(extent.width) / float(extent.height);", " * t * float(extent.width / extent.height);"),
    ('camera: noexcept left out (does not compile)', "Ray CameraRay(const PathCamera& camera, uint32_t x, uint32_t y, VkExtent2D extent, float jitterX, float jitterY) noexcept\n{", "Ray CameraRay(const PathCamera& camera, uint32_t x, uint32_t y, VkExtent2D extent, float jitterX, float jitterY)\n{"),
    ('path: throughput starts at a half', "    Vec3 throughput{1.0f, 1.0f, 1.0f}, radiance{0.0f, 0.0f, 0.0f};", "    Vec3 throughput{0.5f, 0.5f, 0.5f}, radiance{0.0f, 0.0f, 0.0f};"),
    ('path: count in 32 bits', "std::min<size_t>(steps.size(), size_t(maxBounces) + 1u);", "std::min<size_t>(steps.size(), size_t(maxBounces + 1u));"),
    ('path: noexcept left out (does not compile)', "Vec3 PathRadiance(std::span<const Bounce> steps, Vec3 sky, uint32_t maxBounces) noexcept\n{", "Vec3 PathRadiance(std::span<const Bounce> steps, Vec3 sky, uint32_t maxBounces)\n{"),
    ('plan: inputs not copied', "    plan.extent = extent;\n    plan.samplesPerPixel = samplesPerPixel;\n    plan.maxBounces = maxBounces;\n", ""),
    ('plan: bounces + 1 in 32 bits', "samplesPerPixel * (uint64_t(maxBounces) + 1u);", "samplesPerPixel * uint64_t(maxBounces + 1u);"),
    ('plan: bytes in 32 bits', "    plan.accumulationBytes = uint64_t(extent.width) * extent.height * 16u;", "    plan.accumulationBytes = extent.width * extent.height * 16u;"),
    ('plan: noexcept left out (does not compile)', "PathTracerPlan PlanPathTracer(VkExtent2D extent, uint32_t samplesPerPixel, uint32_t maxBounces, DispatchSize local) noexcept\n{", "PathTracerPlan PlanPathTracer(VkExtent2D extent, uint32_t samplesPerPixel, uint32_t maxBounces, DispatchSize local)\n{"),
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
KEEP = os.environ.get('KEEP', '')   # KEEP=file (with ONLY=name): the whole test output of the last run, kept in file
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test134PathTracer'):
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
    if KEEP: Path(KEEP).write_text(r.stdout + r.stderr)   # the last run's whole output, to see why a test failed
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
