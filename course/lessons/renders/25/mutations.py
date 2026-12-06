# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 25's mutations: each one a change to the reference engine's Lesson 25 code (refimpl.cpp), a mistake a learner
could make or a rule on the page names. Test25Rasterization.cpp must catch every one, except those marked (passes),
which the page names as "checked only by reading it", each with its reason.
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 25 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). TestEngine.bat
builds every file again on each run. A run still going after LIMIT seconds is ended with taskkill /T /F, and what it
printed up to then is reported. ONLY='name|name' runs only those (a name that matches none runs only "unchanged").
PART=k/n runs every n-th mutation from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string
and stops before any compile. Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count). Under a
mutation whose test crashed, indented, the lines that say how.
The mutations are grouped by the build step whose rules they break (FRG edition, 13 November 2026), each name starting
with the step's number; 23 are the earlier edition's (the last added 12 November), the rest were added for the FRG
edition's rules. Moved to Windows on 4 December 2026, the list of mutations unchanged.
Note on Step 12: the reference's Build has its own copy of MissingDeviceFeatures' rules (an earlier lesson's function
must not call a later one's), so a mutation of MissingDeviceFeatures alone leaves the Build test passing; the learner's
Build calls MissingDeviceFeatures, so "12 features: the rule left out" removes the rule from both copies."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
SRC = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
FEATURE_IF = ('    if (desc.rasterization.depthBiasEnable && desc.rasterization.depthBiasClamp != 0.0f && !dynamicBias && '
              '!on.depthBiasClamp) {')
SNAP_RETURN = 'return {std::llrint(double(x) * scale), std::llrint(double(y) * scale)};'
COVERS_TEST = '        if (e < 0 || (e == 0 && !IsTopLeftEdge(v[i], v[(i + 1) % 3]))) return false;'
SAMPLE_SNAP = '    const SubpixelPosition p = SnapToSubpixel(x, y, bits);'
FLOORED = ('    const SubpixelPosition p{int64_t(std::floor(double(x) * std::ldexp(1.0, int(bits)))), '
           'int64_t(std::floor(double(y) * std::ldexp(1.0, int(bits))))};')
CEILED = FLOORED.replace('std::floor', 'std::ceil')
ROW_NEED = '    need(want.depthBiasClamp, h10.depthBiasClamp, "depthBiasClamp");                       // Lesson 25\n'
ROW_ENABLE = '    e10.features.depthBiasClamp = want.depthBiasClamp;\n'
# (name, [(search, replacement), ...])
M = [
    # ---- Step 11: the setter and the row
    ('11 setter: SetDepthBiasClamp sets nothing',
     [('DeviceBuilder& DeviceBuilder::SetDepthBiasClamp(bool e) { desc_.features.depthBiasClamp = e; return *this; }',
       'DeviceBuilder& DeviceBuilder::SetDepthBiasClamp(bool e) { (void)e; return *this; }')]),
    # added 12 November (B_NOTES 25): the row left out, the check and the enable together
    ('11 row: depthBiasClamp row left out',
     [(ROW_NEED, ''), (ROW_ENABLE, '')]),
    ('11 row: the wrong Vulkan field enabled',
     [(ROW_ENABLE, '    e10.features.depthClamp = e10.features.depthClamp || want.depthBiasClamp;\n')]),
    ('11 row: its name misspelt (passes)',
     [(ROW_NEED, ROW_NEED.replace('"depthBiasClamp"', '"depthBiasclamp"'))]),
    # ---- Step 12: the rule in MissingDeviceFeatures
    ('12 features: a clamp above 0 only',
     [(FEATURE_IF, FEATURE_IF.replace('depthBiasClamp != 0.0f', 'depthBiasClamp > 0.0f'))]),
    ('12 features: dynamic depth bias not left out',
     [(FEATURE_IF, FEATURE_IF.replace(' && !dynamicBias', ''))]),
    ('12 features: the clamp checked with the bias off',
     [(FEATURE_IF, FEATURE_IF.replace('desc.rasterization.depthBiasEnable && ', ''))]),
    ('12 features: the device\'s feature not looked at',
     [(FEATURE_IF, FEATURE_IF.replace(' && !on.depthBiasClamp', ''))]),
    ('12 features: a clamp of 0 named too',
     [(FEATURE_IF, FEATURE_IF.replace(' && desc.rasterization.depthBiasClamp != 0.0f', ''))]),
    ('12 features: the value left out of the message',
     [('missing.push_back(std::string("a depth bias clamp of ") + c + " needs the depthBiasClamp feature: ',
       'missing.push_back(std::string("a depth bias clamp of the pipeline") + " needs the depthBiasClamp feature: ')]),
    ('12 features: the value printed with %f (passes)',
     [('char c[32]; std::snprintf(c, sizeof c, "%g", double(desc.rasterization.depthBiasClamp));',
       'char c[32]; std::snprintf(c, sizeof c, "%f", double(desc.rasterization.depthBiasClamp));')]),
    ('12 features: the rule left out (both copies)',
     [(FEATURE_IF, '    if (false && !dynamicBias) {'),
      ('if (desc_.rasterization.depthBiasEnable && desc_.rasterization.depthBiasClamp != 0.0f && !dynamicBias && !on.depthBiasClamp) {',
       'if (false && !dynamicBias) {')]),
    # ---- Step 13: the grid and the edge function
    ('13 snap: llround, half-way away from 0',
     [(SNAP_RETURN, 'return {std::llround(double(x) * scale), std::llround(double(y) * scale)};')]),
    ('13 snap: truncated, not rounded',
     [(SNAP_RETURN, 'return {int64_t(double(x) * scale), int64_t(double(y) * scale)};')]),
    ('13 snap: the bits ignored, always 8',
     [('    const double scale = std::ldexp(1.0, int(bits));\n    return {std::llrint(',
       '    (void)bits; const double scale = 256.0;\n    return {std::llrint(')]),
    ('13 snap: a float scale (passes)',
     [('    const double scale = std::ldexp(1.0, int(bits));\n    ' + SNAP_RETURN,
       '    const float scale = std::ldexp(1.0f, int(bits));\n    return {std::llrint(x * scale), std::llrint(y * scale)};')]),
    ('13 edge: the sign turned round',
     [('    return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);',
       '    return (b.y - a.y) * (p.x - a.x) - (b.x - a.x) * (p.y - a.y);')]),
    ('13 edge: in float',
     [('    return (b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x);',
       '    return int64_t(float(b.x - a.x) * float(p.y - a.y) - float(b.y - a.y) * float(p.x - a.x));')]),
    # ---- Step 14: inside, outside, on an edge
    ('14 classify: the sample floored, not rounded',
     [('    if (!SnappedClockwise(t, bits, v)) return SampleCoverage::Outside;\n' + SAMPLE_SNAP,
       '    if (!SnappedClockwise(t, bits, v)) return SampleCoverage::Outside;\n' + FLOORED)]),
    ('14 classify: the sample rounded up',
     [('    if (!SnappedClockwise(t, bits, v)) return SampleCoverage::Outside;\n' + SAMPLE_SNAP,
       '    if (!SnappedClockwise(t, bits, v)) return SampleCoverage::Outside;\n' + CEILED)]),
    ('14 classify: the vertices snapped at 8 bits always',
     [('    for (size_t i = 0; i < 3; ++i) v[i] = SnapToSubpixel(t[i].x, t[i].y, bits);',
       '    for (size_t i = 0; i < 3; ++i) v[i] = SnapToSubpixel(t[i].x, t[i].y, 8u);')]),
    ('14 classify: not turned clockwise',
     [('    if (area < 0) std::swap(v[1], v[2]);', '    if (false) std::swap(v[1], v[2]);')]),
    ('14 classify: area 0 not refused',
     [('    return area != 0;\n}', '    return true;\n}')]),
    ('14 classify: OnEdge never said',
     [('        if (e == 0) onEdge = true;', '        if (e == 0) onEdge = false;')]),
    # ---- Step 15: the top-left rule
    ('15 topleft: a level edge to the left is top',
     [('    return dy < 0 || (dy == 0 && dx > 0);', '    return dy < 0 || dy == 0;')]),
    ('15 topleft: running down taken as left (y up)',
     [('    return dy < 0 || (dy == 0 && dx > 0);', '    return dy > 0 || (dy == 0 && dx > 0);')]),
    ('15 covers: the sample floored, not rounded',
     [('    if (!SnappedClockwise(t, bits, v)) return false;\n' + SAMPLE_SNAP,
       '    if (!SnappedClockwise(t, bits, v)) return false;\n' + FLOORED)]),
    ('15 covers: true at the first top or left edge',
     [(COVERS_TEST, COVERS_TEST + '\n        if (e == 0) return true;')]),
    ('15 covers: a sample on any edge covered',
     [(COVERS_TEST, '        if (e < 0) return false;')]),
    # ---- Step 16: the standard sample locations
    ('16 samples: two of the 4-sample entries swapped',
     [('{{0.375f, 0.125f}, {0.875f, 0.375f}, {0.125f, 0.625f}, {0.625f, 0.875f}}',
       '{{0.375f, 0.125f}, {0.125f, 0.625f}, {0.875f, 0.375f}, {0.625f, 0.875f}}')]),
    ('16 samples: anything else gets the 1-sample table',
     [('    case VK_SAMPLE_COUNT_16_BIT: return k16;\n    default: return {};',
       '    case VK_SAMPLE_COUNT_16_BIT: return k16;\n    default: return k1;')]),
    # ---- Step 17: the depth slope
    ('17 slope: dz/dx and dz/dy swapped',
     [('    return DepthSlope{float((z1 * y2 - z2 * y1) / det), float((x1 * z2 - x2 * z1) / det)};',
       '    return DepthSlope{float((x1 * z2 - x2 * z1) / det), float((z1 * y2 - z2 * y1) / det)};')]),
    ('17 slope: no area gives a slope of 0',
     [('    if (det == 0.0) return std::nullopt;', '    if (det == 0.0) return DepthSlope{};')]),
    ('17 slope: in float (passes)',
     [('    const double x1 = double(t[1].x) - t[0].x, y1 = double(t[1].y) - t[0].y, z1 = double(t[1].z) - t[0].z;\n'
       '    const double x2 = double(t[2].x) - t[0].x, y2 = double(t[2].y) - t[0].y, z2 = double(t[2].z) - t[0].z;\n'
       '    const double det = x1 * y2 - x2 * y1;\n    if (det == 0.0) return std::nullopt;\n'
       '    return DepthSlope{float((z1 * y2 - z2 * y1) / det), float((x1 * z2 - x2 * z1) / det)};',
       '    const float x1 = t[1].x - t[0].x, y1 = t[1].y - t[0].y, z1 = t[1].z - t[0].z;\n'
       '    const float x2 = t[2].x - t[0].x, y2 = t[2].y - t[0].y, z2 = t[2].z - t[0].z;\n'
       '    const float det = x1 * y2 - x2 * y1;\n    if (det == 0.0f) return std::nullopt;\n'
       '    return DepthSlope{(z1 * y2 - z2 * y1) / det, (x1 * z2 - x2 * z1) / det};')]),
    ('17 max slope: |dzdx| + |dzdy|',
     [('    if (approximate) return std::max(std::fabs(s.dzdx), std::fabs(s.dzdy));',
       '    if (approximate) return std::fabs(s.dzdx) + std::fabs(s.dzdy);')]),
    ('17 max slope: approximate ignored',
     [('    if (approximate) return std::max(std::fabs(s.dzdx), std::fabs(s.dzdy));', '    (void)approximate;')]),
    # ---- Step 18: r, and the bias
    ('18 r: std::frexp exponent',
     [('        return std::ldexp(1.0f, std::ilogb(maxDepth) - 23);',
       '        { int e = 0; std::frexp(maxDepth, &e); return std::ldexp(1.0f, e - 23); }')]),
    ('18 r: 2^(e - 24), the hidden bit counted',
     [('        return std::ldexp(1.0f, std::ilogb(maxDepth) - 23);', '        return std::ldexp(1.0f, std::ilogb(maxDepth) - 24);')]),
    ('18 r: maxDepth == 0 in place of !isnormal',
     [('        if (!std::isnormal(maxDepth)) return 0.0f;', '        if (maxDepth == 0.0f) return 0.0f;')]),
    ('18 r: D24 with the stencil counted, 2^-32',
     [('case VK_FORMAT_X8_D24_UNORM_PACK32: case VK_FORMAT_D24_UNORM_S8_UINT: return std::ldexp(1.0f, -24);',
       'case VK_FORMAT_X8_D24_UNORM_PACK32: return std::ldexp(1.0f, -24); case VK_FORMAT_D24_UNORM_S8_UINT: return std::ldexp(1.0f, -32);')]),
    ('18 r: D16_UNORM_S8_UINT left out',
     [('case VK_FORMAT_D16_UNORM: case VK_FORMAT_D16_UNORM_S8_UINT: return std::ldexp(1.0f, -16);',
       'case VK_FORMAT_D16_UNORM: return std::ldexp(1.0f, -16);')]),
    ('18 r: a format with no depth given 2^-24',
     [('    default: return 0.0f;\n    }\n}\nfloat DepthBias(', '    default: return std::ldexp(1.0f, -24);\n    }\n}\nfloat DepthBias(')]),
    ('18 bias: a floor not applied',
     [('    if (clamp < 0.0f) return std::max(o, clamp);', '    if (false) return std::max(o, clamp);')]),
    ('18 bias: a ceiling not applied',
     [('    if (clamp > 0.0f) return std::min(o, clamp);', '    if (false) return std::min(o, clamp);')]),
    ('18 bias: a clamp of 0 taken as a ceiling',
     [('    if (clamp > 0.0f) return std::min(o, clamp);', '    if (clamp >= 0.0f) return std::min(o, clamp);')]),
    ('18 bias: the clamp on the slope part only',
     [('    const float o = maxSlope * slopeFactor + r * constantFactor;\n    if (clamp > 0.0f) return std::min(o, clamp);\n    if (clamp < 0.0f) return std::max(o, clamp);\n    return o;',
       '    const float m = maxSlope * slopeFactor, o = m + r * constantFactor;\n    if (clamp > 0.0f) return std::min(m, clamp) + r * constantFactor;\n'
       '    if (clamp < 0.0f) return std::max(m, clamp) + r * constantFactor;\n    return o;')]),
]
for name, pairs in M:
    for a, b in pairs: assert SRC.count(a) == 1, (name, SRC.count(a), a[:60])
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)
W = Path(tempfile.mkdtemp(prefix='mut25-'))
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
CRASH = re.compile(r'(?i)crash|exception|violation|divide|0xc0')


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '25'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
    verdict = 'CAUGHT' if failed else 'WAITS' if any('waiting for functions' in l for l in lines) else \
              'MISSED' if passing != 'no summary' else 'NO COUNT'
    return verdict, passing.split('.')[0], failed, lines


ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
JOBS = [(name, pairs) for i, (name, pairs) in enumerate(M) if i % n == k - 1 and (not ONLY or name in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(SRC)
    print(f'{"unchanged":48s} {p}  {f}', flush=True)
for name, pairs in JOBS:
    text = SRC
    for a, b in pairs: text = text.replace(a, b)
    v, p, f, lines = run(text)
    print(f'{name:48s} {v} {p}  {f}', flush=True)
    show = '.' if os.environ.get('SHOWALL') or v == 'NO COUNT' else \
           CRASH if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f) else None
    if show:
        for l in lines:
            if re.search(show, l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
