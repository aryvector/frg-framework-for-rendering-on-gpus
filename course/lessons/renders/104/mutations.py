# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 104's mutations: each one change to the reference implementation's Lesson 104 code; the tests of
Test104ConservativeRasterization.cpp must catch every one not marked "(passes)" or "(does not build)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test104ConservativeRasterization: 4 + 5 = 9 tests) are compiled once, before the loop,
at -O0 as before (the tests' results do not depend on the optimisation); refimpl.cpp is compiled as lessonkit/fastref.py's
pieces, so a mutation recompiles only the piece it changed, then everything is linked and run, one mutation at a time.
ONLY='name|name' runs only those (with "unchanged"). python3 /home/you/frgtools/mutcheck.py 104 counts the search
strings without running anything.
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash, a time-out) and took the
tests after it with it; MISSED when nothing failed; BUILD FAILED when it does not compile.
Each name starts with the build step whose rule it breaks (FRG edition, 13 November 2026); the first twenty-six are the
earlier edition's, renamed. A name ending "(passes)" breaks a rule no test on the course's GPU can see, which has no
VK_EXT_conservative_rasterization: the page says "checked only by reading it", and the run shows that the tests pass.
A name ending "(does not build)" breaks a rule the compiler holds: the run shows BUILD FAILED."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
M = [
    ('6 support: extension never found (passes)', '        if (std::strcmp(e.extensionName, VK_EXT_CONSERVATIVE_RASTERIZATION_EXTENSION_NAME) == 0) support.extension = true;', ''),
    ('6 support: properties without the extension (passes)', '    if (!support.extension) return support;\n    VkPhysicalDeviceConservativeRasterizationPropertiesEXT c{};', '    VkPhysicalDeviceConservativeRasterizationPropertiesEXT c{};'),
    ('7 rules: disabled checked', '    if (mode == VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT) return problems;   // nothing asked of the device', ''),
    ('7 rules: extension not checked', '    if (!support.extension)\n        problems.push_back("the device lacks', '    if (false)\n        problems.push_back("the device lacks'),
    ('7 rules: extra size upper bound only', '    if (!(extraSize >= 0.0f && extraSize <= support.maxExtraPrimitiveOverestimationSize))   // in every mode; NaN fails both', '    if (extraSize > support.maxExtraPrimitiveOverestimationSize)'),
    ('7 rules: extra size only in OVERESTIMATE', '    if (!(extraSize >= 0.0f && extraSize <= support.maxExtraPrimitiveOverestimationSize))   // in every mode; NaN fails both', '    if (mode == VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT && !(extraSize >= 0.0f && extraSize <= support.maxExtraPrimitiveOverestimationSize))'),
    ('7 rules: underestimate not checked', '    if (mode == VK_CONSERVATIVE_RASTERIZATION_MODE_UNDERESTIMATE_EXT && !support.primitiveUnderestimation)', '    if (false)'),
    ('7 rules: lines not checked', '    if (pointsOrLines && !support.conservativePointAndLineRasterization)', '    if (false)'),
    ('7 state: extra size dropped', '    state.extraPrimitiveOverestimationSize = extraSize;', ''),
    ('7 state: no sType', '    state.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_CONSERVATIVE_STATE_CREATE_INFO_EXT;\n    state.conservativeRasterizationMode', '    state.conservativeRasterizationMode'),
    ('8 over: touching separates', '    return tmax < smin || smax < tmin;', '    return tmax <= smin || smax <= tmin;'),
    ('8 over: square axes skipped', '    if (Separated(v, x0, y0, x1, y1, 1.0, 0.0) || Separated(v, x0, y0, x1, y1, 0.0, 1.0)) return false;   // the square\'s axes', ''),
    ('8 over: edge normals skipped', '        if (Separated(v, x0, y0, x1, y1, -ey, ex)) return false;', ''),
    ('8 over: grow ignored', '    const double x0 = double(x) - grow, y0 = double(y) - grow, x1 = double(x) + 1.0 + grow, y1 = double(y) + 1.0 + grow;', '    const double x0 = double(x), y0 = double(y), x1 = double(x) + 1.0, y1 = double(y) + 1.0;'),
    ('8 under: centre only', '    return inside(x, y) && inside(x + 1.0, y) && inside(x, y + 1.0) && inside(x + 1.0, y + 1.0);', '    return inside(x + 0.5, y + 0.5);'),
    ('8 under: one winding', '        return (s[0] >= 0.0 && s[1] >= 0.0 && s[2] >= 0.0) || (s[0] <= 0.0 && s[1] <= 0.0 && s[2] <= 0.0);\n    };\n    return inside(x, y)', '        return s[0] >= 0.0 && s[1] >= 0.0 && s[2] >= 0.0;\n    };\n    return inside(x, y)'),
    ('8 under: edges excluded', '        return (s[0] >= 0.0 && s[1] >= 0.0 && s[2] >= 0.0) || (s[0] <= 0.0 && s[1] <= 0.0 && s[2] <= 0.0);\n    };\n    return inside(x, y)', '        return (s[0] > 0.0 && s[1] > 0.0 && s[2] > 0.0) || (s[0] < 0.0 && s[1] < 0.0 && s[2] < 0.0);\n    };\n    return inside(x, y)'),
    ('8 count: disabled counted', '    if (mode == VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT) return 0u;\n    uint32_t covered', '    uint32_t covered'),
    ('7 rules: NaN let through', '    if (!(extraSize >= 0.0f && extraSize <= support.maxExtraPrimitiveOverestimationSize))   // in every mode; NaN fails both', '    if (extraSize < 0.0f || extraSize > support.maxExtraPrimitiveOverestimationSize)'),
    ('7 rules: point list not checked', 'const bool pointsOrLines = topology == VK_PRIMITIVE_TOPOLOGY_POINT_LIST || topology == VK_PRIMITIVE_TOPOLOGY_LINE_LIST ||', 'const bool pointsOrLines = topology == VK_PRIMITIVE_TOPOLOGY_LINE_LIST ||'),
    ('7 rules: line list not checked', 'const bool pointsOrLines = topology == VK_PRIMITIVE_TOPOLOGY_POINT_LIST || topology == VK_PRIMITIVE_TOPOLOGY_LINE_LIST ||', 'const bool pointsOrLines = topology == VK_PRIMITIVE_TOPOLOGY_POINT_LIST ||'),
    ('7 rules: adjacency not checked', '                               topology == VK_PRIMITIVE_TOPOLOGY_LINE_STRIP ||\n                               topology == VK_PRIMITIVE_TOPOLOGY_LINE_LIST_WITH_ADJACENCY ||\n                               topology == VK_PRIMITIVE_TOPOLOGY_LINE_STRIP_WITH_ADJACENCY;', '                               topology == VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;'),
    ('7 rules: extension problem returns early', '        problems.push_back("the device lacks VK_EXT_conservative_rasterization; layer 1.3.275 does not say so");', '        { problems.push_back("the device lacks VK_EXT_conservative_rasterization; layer 1.3.275 does not say so"); return problems; }'),
    ('8 count: grid one too large', '    for (uint32_t y = 0; y < height; ++y)\n        for (uint32_t x = 0; x < width; ++x)\n            covered += (mode == VK_CONSERVATIVE', '    for (uint32_t y = 0; y <= height; ++y)\n        for (uint32_t x = 0; x <= width; ++x)\n            covered += (mode == VK_CONSERVATIVE'),
    ('6 support: degenerate not copied (passes)', '    support.degenerateTrianglesRasterized = c.degenerateTrianglesRasterized == VK_TRUE;\n', ''),
]
# the model in float: every double of Step 8's code, from Separated to CountCovered, made float
_s = REF.index('bool Separated(const double v[6]')
_e = REF.index('uint32_t CountCovered(std::span<const float, 6> triangle, uint32_t width, uint32_t height,\n                      VkConservativeRasterizationModeEXT mode, float grow) noexcept\n{')
M.append(('8 model: float not double', REF[_s:_e], REF[_s:_e].replace('double', 'float').replace('1e300', '1e30f')))
M += [
    # FRG edition (13 November 2026): one for each rule that had none
    # Step 6, "its absence, which the course's GPU shows, is tested": the extension found on a GPU that lacks it
    ('6 support: extension always found', '    if (!support.extension) return support;\n    VkPhysicalDeviceConservativeRasterizationPropertiesEXT c{};', '    support.extension = true;\n    VkPhysicalDeviceConservativeRasterizationPropertiesEXT c{};'),
    # Step 6, "without the extension, all seven fields stay 0 or false"
    ('6 support: a size without the extension', '    if (!support.extension) return support;\n    VkPhysicalDeviceConservativeRasterizationPropertiesEXT c{};', '    if (!support.extension) { support.maxExtraPrimitiveOverestimationSize = 0.5f; return support; }\n    VkPhysicalDeviceConservativeRasterizationPropertiesEXT c{};'),
    # Step 7, "ConservativeState is noexcept, as the header declares it": the compiler refuses a definition without it
    ('7 state: noexcept dropped (does not build)', 'ConservativeState(VkConservativeRasterizationModeEXT mode,\n                                                                        float extraSize) noexcept\n{', 'ConservativeState(VkConservativeRasterizationModeEXT mode,\n                                                                        float extraSize)\n{'),
    # Step 8, "all three are noexcept": the same, for one of them
    ('8 count: noexcept dropped (does not build)', '                      VkConservativeRasterizationModeEXT mode, float grow) noexcept\n{\n    if (mode == VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT) return 0u;', '                      VkConservativeRasterizationModeEXT mode, float grow)\n{\n    if (mode == VK_CONSERVATIVE_RASTERIZATION_MODE_DISABLED_EXT) return 0u;'),
    # Step 7, "ConservativeState sets ... the mode ... as given" (phase B, 21 November 2026): the mode left at 0
    ('7 state: mode dropped', '    state.conservativeRasterizationMode = mode;\n', ''),
]
for name, a, b in M: assert REF.count(a) == 1, name

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
V = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test104ConservativeRasterization'):
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(W / f'{t}.o')], cwd=V, check=True)
    TESTS.append(str(W / f'{t}.o'))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src):
    try:
        objs = fastref.objects(src, FLAGS, cwd=V)      # only the piece a mutation changed is compiled again
    except subprocess.CalledProcessError as e:
        return 'BUILD FAILED', errors((e.output or '') + (e.stderr or ''))
    b = subprocess.run(['g++', *TESTS, *objs, '-o', str(W / 't'), *LIBS], cwd=V, capture_output=True, text=True)
    if b.returncode: return 'BUILD FAILED', errors(b.stderr)
    try:
        r = subprocess.run([str(W / 't'), '-r=plain'], cwd=V, capture_output=True, text=True, env=env, timeout=600)
    except subprocess.TimeoutExpired:
        return 'TIMED OUT after 600 s', ['(timed out)']
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if 'passing' in l), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith('FAILED')]


p, f = run(REF)
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b))
    if p == 'BUILD FAILED':
        print(f'{name:40s} BUILD FAILED  {f}', flush=True); continue
    m = re.match(r'(\d+) of (\d+) passing', p)
    whole = bool(m) and int(m.group(1)) + len(f) == int(m.group(2))
    print(f'{name:40s} {("CAUGHT" if whole else "CRASHED") if f or not whole else "MISSED"} {p.split(".")[0]}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(V)), ignore_errors=True)   # this run's objects
