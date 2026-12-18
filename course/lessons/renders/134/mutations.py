# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 134's mutations: each one change to the reference engine's Lesson 134 code (refimpl.cpp), a mistake against
one of the page's rules of Steps 8 to 10. Test134PathTracer.cpp must catch every one not marked "(passes)" or
"(does not compile)".
    python mutations.py <your course folder> > mutations.out      (in a shell where cl runs: a VS Developer prompt)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357,
shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the one test that needs a GPU.
The tests (TestMain.cpp, TestCraft.cpp and Test134PathTracer.cpp: 4 + 16 = 20 tests) are compiled once, before the
loop, with TestEngine.bat's flags, against the reference's headers copied over the course's; each mutation compiles
the changed refimpl.cpp again, links, and runs the tests.
In cmd, `set "ONLY=name|name"` first runs only those (with "unchanged"); `set PART=k/n` runs every n-th mutation from
the k-th (part 1 also runs "unchanged"); `set KEEP=file` keeps the whole test output of the last run in that file;
`set DRYRUN=1` only checks the search strings.
Verdicts: CAUGHT when a test fails or crashes, or the whole program ends before the tests' summary (its exit code and
last line printed); MISSED when every test passed; BUILD FAILED when it does not compile.
A name ending "(passes)" breaks a rule no test of this lesson can see: the page says "checked only by reading", and the
run shows that the tests pass. A name ending "(does not compile)" leaves out the noexcept the header declares: cl
refuses it. The first line names the validation layer that ran."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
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
    ('camera: aspect in integers (passes)', " * t * float(extent.width) / float(extent.height);", " * t * float(extent.width / extent.height);"),
    ('camera: noexcept left out (does not compile)', "Ray CameraRay(const PathCamera& camera, uint32_t x, uint32_t y, VkExtent2D extent, float jitterX, float jitterY) noexcept\n{", "Ray CameraRay(const PathCamera& camera, uint32_t x, uint32_t y, VkExtent2D extent, float jitterX, float jitterY)\n{"),
    ('path: throughput starts at a half', "    Vec3 throughput{1.0f, 1.0f, 1.0f}, radiance{0.0f, 0.0f, 0.0f};", "    Vec3 throughput{0.5f, 0.5f, 0.5f}, radiance{0.0f, 0.0f, 0.0f};"),
    ('path: count in 32 bits (passes)', "std::min<size_t>(steps.size(), size_t(maxBounces) + 1u);", "std::min<size_t>(steps.size(), size_t(maxBounces + 1u));"),
    ('path: noexcept left out (does not compile)', "Vec3 PathRadiance(std::span<const Bounce> steps, Vec3 sky, uint32_t maxBounces) noexcept\n{", "Vec3 PathRadiance(std::span<const Bounce> steps, Vec3 sky, uint32_t maxBounces)\n{"),
    ('plan: inputs not copied (passes)', "    plan.extent = extent;\n    plan.samplesPerPixel = samplesPerPixel;\n    plan.maxBounces = maxBounces;\n", ""),
    ('plan: bounces + 1 in 32 bits (passes)', "samplesPerPixel * (uint64_t(maxBounces) + 1u);", "samplesPerPixel * uint64_t(maxBounces + 1u);"),
    ('plan: bytes in 32 bits (passes)', "    plan.accumulationBytes = uint64_t(extent.width) * extent.height * 16u;", "    plan.accumulationBytes = extent.width * extent.height * 16u;"),
    ('plan: noexcept left out (does not compile)', "PathTracerPlan PlanPathTracer(VkExtent2D extent, uint32_t samplesPerPixel, uint32_t maxBounces, DispatchSize local) noexcept\n{", "PathTracerPlan PlanPathTracer(VkExtent2D extent, uint32_t samplesPerPixel, uint32_t maxBounces, DispatchSize local)\n{"),
]
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='mut134-'))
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
for t in ('TestMain', 'TestCraft', 'Test134PathTracer'):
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
