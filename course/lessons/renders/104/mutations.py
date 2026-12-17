# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 104's mutations: each one change to the reference engine's Lesson 104 code (refimpl.cpp), a mistake against
one rule of Steps 6 to 8. Test104ConservativeRasterization.cpp must catch every one not marked "(passes)" or
"(does not build)".
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3, and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, for the test that needs a GPU, with validation layer 1.4.357.
A name ending "(passes)" breaks a rule no test on the course's GPU can see, which has no
VK_EXT_conservative_rasterization: the page says "checked only by reading it". A name ending "(does not build)" breaks
a rule the compiler holds: the run shows NOT BUILT and cl's first error.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 104 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt. BASE='FAILED   name|...' gives the unchanged run's failures
to a part that does not run it.
Each search string must occur exactly once in refimpl.cpp.
A mutation is CAUGHT when a test fails or crashes that the unchanged run passed, or the whole run crashes; MISSED when
its failures are only the unchanged run's, or none; WAITS (a function is still to write), NOT BUILT (the mutation
does not compile), NO COUNT (no summary line: nothing to count).
Each name starts with the build step whose rule it breaks.
Moved to Windows on 17 December 2026, the list of mutations unchanged."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
# the extension's problem, as the reference words it: the whole line, whatever its sentence says after the name
EXT = next(l for l in REF.splitlines() if l.startswith('        problems.push_back("the device lacks VK_EXT_conservative_rasterization'))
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
    ('7 rules: extension problem returns early', EXT, '        { ' + EXT.strip() + ' return problems; }'),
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
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut104-'))
shutil.copytree(C / 'frg', W / 'frg', ignore=shutil.ignore_patterns('build'))
for d in ('lessons', 'apps', 'progress'): (W / d).mkdir()
shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')
for f in (C / 'lessons').glob('*.html'): (W / 'lessons' / f.name).touch()
for f in (W / 'frg' / 'src').rglob('*.cpp'): f.unlink()
for f in (H / 'include').rglob('*.hpp'):                       # the reference's headers, its templates written in
    (W / 'frg' / 'include' / f.relative_to(H / 'include')).parent.mkdir(parents=True, exist_ok=True)
    shutil.copy(f, W / 'frg' / 'include' / f.relative_to(H / 'include'))
# As from a Windows prompt: Git's Unix folders off PATH, or `find` and `sort` in the .bat resolve to the Unix tools.
PATH = [p for p in os.environ['PATH'].split(os.pathsep)
        if not any(s in p.lower().replace('\\', '/') + '/' for s in ('/git/usr/', '/git/mingw64/', '/git/bin/'))]
env = {**os.environ, 'PATH': os.pathsep.join(PATH), 'FRG_NO_RECORD': '1'}
KEEP = Path(os.environ['KEEP']) if os.environ.get('KEEP') else None
if KEEP: KEEP.mkdir(parents=True, exist_ok=True)
CRASH = re.compile(r'(?i)crash|exception|violation|divide|0xc0')


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '104'], cwd=W / 'frg', stdout=subprocess.PIPE,
                         stderr=subprocess.STDOUT, text=True, errors='replace', env=env)
    stopped = False
    try:
        out, _ = p.communicate(timeout=LIMIT)
    except subprocess.TimeoutExpired:
        subprocess.run(['taskkill', '/T', '/F', '/PID', str(p.pid)], capture_output=True)   # the run and every process it started
        stopped = True
        out, _ = p.communicate()
    lines = out.splitlines()
    failed = [l.strip() for l in lines if l.startswith('  FAILED') or l.startswith('  CRASHED')]
    if 'BUILD FAILED' in lines:      # cl's first error, without its folder: "file(line): error Cnnnn: ..."
        err = next((re.sub(r'^.*\\frg\\', '', l.strip()) for l in lines if re.search(r'error C\d', l)), 'see build.log')
        return 'NOT BUILT', 'BUILD FAILED', [err[:200]], lines
    passing = next((l.strip() for l in lines if re.match(r'^\s+\d+ of \d+ passing', l)), 'no summary')
    if passing == 'no summary' and any('they crashed' in l for l in lines):   # the whole run died: TestEngine.bat says so
        return 'CAUGHT', 'the run crashed, no summary', failed, lines
    if stopped: passing = f'stopped with taskkill after {LIMIT} s; {passing}'
    verdict = 'CAUGHT' if set(failed) - BASE else 'WAITS' if any('waiting for functions' in l for l in lines) else \
              'MISSED' if passing != 'no summary' else 'NO COUNT'
    return verdict, passing.split('.')[0], failed, lines


BASE = {x for x in os.environ.get('BASE', '').split('|') if x}   # the unchanged run's failures
ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
JOBS = [(name, a, b) for i, (name, a, b) in enumerate(M) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(REF)
    BASE = set(f)
    print(f'{"unchanged":44s} {p}  {f}', flush=True)
for name, a, b in JOBS:
    v, p, f, lines = run(REF.replace(a, b))
    if KEEP:
        (KEEP / (re.sub(r'[^A-Za-z0-9]+', '_', name).strip('_') + '.txt')).write_text(
            ''.join(l.replace(str(W), '<copy>') + '\n' for l in lines), encoding='utf-8')
    print(f'{name:44s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
