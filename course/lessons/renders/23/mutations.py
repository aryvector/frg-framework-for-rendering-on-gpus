# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 23's mutations: each one change to the reference engine's Lesson 23 code (refimpl.cpp), a mistake a learner
could make, aimed at one rule of the page. Test23Lines.cpp must catch each, except those marked "(passes)": a rule no test
can see, which the page calls "checked only by reading it" (the run measures that it passes). Under a mutation's line,
indented, the lines that say why a test crashed.
    python mutations.py <course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 23 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). TestEngine.bat
builds every file again on each run. A run still going after LIMIT seconds is ended with taskkill /T /F, and what it
printed up to then is reported. ONLY='name|name' runs only those (a name that matches none runs only "unchanged").
PART=k/n runs every n-th mutation from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string
and stops before any compile. Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
The first four are the ones REVIEW1 ran (7 November 2026); the rest were added 13 November, one or more for each rule
of Steps 9 to 15; the driver moved to Windows on 4 December.
In refimpl.cpp, Build has MissingDeviceFeatures' checks written out (an earlier lesson's function must not call a later
one's), so the "build:" mutations change that copy and the "missing:" ones MissingDeviceFeatures itself."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900                     # seconds: a run builds every file again first; no mutation here hangs
CRASH = r'(?i)divide|violation|exception|0xc0'   # the lines that say why a test crashed
VALIDATE = ('    if (const auto problems = Validate(); !problems.empty()) {\n'
            '        std::string all; for (const auto& p : problems) all += "\\n  " + p;\n'
            '        return fail(Error(ErrorCode::InvalidArgument, "the pipeline description is not valid:" + all));\n'
            '    }\n')
FEATURES_END = ('        if (!all.empty()) return fail(Error(ErrorCode::FeatureUnsupported, "the device lacks what the pipeline needs:" + all));\n'
                '    }\n')
# (name, [(search, replacement), ...])
M = [
    # ---- Step 9, the setters
    ('setters: SetWideLines writes fillModeNonSolid',
     [('DeviceBuilder& DeviceBuilder::SetWideLines(bool e) { desc_.features.wideLines = e; return *this; }',
       'DeviceBuilder& DeviceBuilder::SetWideLines(bool e) { desc_.features.fillModeNonSolid = e; return *this; }')]),
    ('setters: SetWideLines can only turn it on',
     [('DeviceBuilder& DeviceBuilder::SetWideLines(bool e) { desc_.features.wideLines = e; return *this; }',
       'DeviceBuilder& DeviceBuilder::SetWideLines(bool e) { desc_.features.wideLines = desc_.features.wideLines || e; return *this; }')]),
    ('setters: SetLargePoints returns another builder',
     [('DeviceBuilder& DeviceBuilder::SetLargePoints(bool e) { desc_.features.largePoints = e; return *this; }',
       'DeviceBuilder& DeviceBuilder::SetLargePoints(bool e) { desc_.features.largePoints = e; return *new DeviceBuilder(); }')]),
    # ---- Step 10, Create
    ('device: your FEATURES_2 alone never chained',
     [("|| want.sampleRateShading || want.alphaToOne || merged10)\n        chain.Add(reinterpret_cast<ChainNode*>(&e10));",
       "|| want.sampleRateShading || want.alphaToOne)\n        chain.Add(reinterpret_cast<ChainNode*>(&e10));")]),
    ('device: fillModeNonSolid not checked (passes)',
     [('need(want.fillModeNonSolid, h10.fillModeNonSolid, "fillModeNonSolid"); ', '')]),
    ('device: a merged structure with a pNext used',
     [('             t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES || t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES) &&\n            static_cast<VkBaseOutStructure*>(x)->pNext != nullptr)',
       '             t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES || t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES) &&\n            false)')]),
    ('device: fillModeNonSolid not given to the device',
     [('e10.features.fillModeNonSolid = want.fillModeNonSolid; ', '')]),
    ('device: pEnabledFeatures set beside the chain',
     [('ci.queueCreateInfoCount = 1; ci.pQueueCreateInfos = &qi;',
       'ci.queueCreateInfoCount = 1; ci.pQueueCreateInfos = &qi; ci.pEnabledFeatures = &e10.features;')]),
    ('device: your FEATURES_2 chained, not merged',
     [('if (t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2) { const size_t f', 'if (false) { const size_t f')]),
    ('device: the last Vulkan 1.0 field not merged',
     [('f + offsetof(VkPhysicalDeviceFeatures, inheritedQueries) + sizeof(VkBool32)', 'f + offsetof(VkPhysicalDeviceFeatures, inheritedQueries)')]),
    ('device: Vulkan 1.0 fields numbered from 1',
     [('merge(&e10, x, &have, f + offsetof(VkPhysicalDeviceFeatures, robustBufferAccess),',
       'merge(&e10, x, &have, f + offsetof(VkPhysicalDeviceFeatures, robustBufferAccess) + sizeof(VkBool32),')]),
    ('device: the label without "(0 is robustBufferAccess)" (passes)',
     [('"Vulkan 1.0 (0 is robustBufferAccess)"', '"Vulkan 1.0"')]),
    ('device: only FEATURES_2 refused with a pNext',
     [('(t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 || t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES ||\n'
       '             t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES || t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES) &&',
       '(t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2) &&')]),
    ('device: 1.1 and 1.3 not refused with a pNext (passes)',
     [('(t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 || t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES ||\n'
       '             t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES || t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES) &&',
       '(t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 ||\n'
       '             t == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES) &&')]),
    ('device: the refusal does not name AddExtensionStruct',
     [('reach the device: give each to AddExtensionStruct on its own"', 'reach the device"')]),
    ('device: chained even when nothing asks (passes)',
     [("|| want.sampleRateShading || want.alphaToOne || merged10)\n        chain.Add(reinterpret_cast<ChainNode*>(&e10));",
       "|| want.sampleRateShading || want.alphaToOne || merged10 || true)\n        chain.Add(reinterpret_cast<ChainNode*>(&e10));")]),
    ('device: wideLines reported from the setters only',
     [('    out.enabledFeatures_.wideLines = e10.features.wideLines == VK_TRUE;\n', '')]),
    # ---- Step 11, MissingDeviceFeatures and Build
    ('missing: POINT mode not checked',
     [("if ((mode == VK_POLYGON_MODE_LINE || mode == VK_POLYGON_MODE_POINT) && !on.fillModeNonSolid)\n        missing.push_back(std::string(\"polygon mode \")",
       "if ((mode == VK_POLYGON_MODE_LINE) && !on.fillModeNonSolid)\n        missing.push_back(std::string(\"polygon mode \")")]),
    ('missing: a dynamic line width still needs wideLines',
     [('    if (desc.rasterization.lineWidth != 1.0f && !dynamicWidth && !on.wideLines) {',
       '    if (desc.rasterization.lineWidth != 1.0f && !on.wideLines) {')]),
    ('missing: the message does not name the setter',
     [('" needs the fillModeNonSolid feature: DeviceBuilder::SetFillModeNonSolid(true)");', '" needs the fillModeNonSolid feature");')]),
    ('missing: the width printed with %f',
     [('std::snprintf(w, sizeof w, "%g", double(desc.rasterization.lineWidth));', 'std::snprintf(w, sizeof w, "%f", double(desc.rasterization.lineWidth));')]),
    ('missing: stops at the first missing feature',
     [('    const bool dynamicWidth = std::find(desc.dynamicStates.begin(), desc.dynamicStates.end(), VK_DYNAMIC_STATE_LINE_WIDTH) != desc.dynamicStates.end();',
       '    if (!missing.empty()) return missing;\n'
       '    const bool dynamicWidth = std::find(desc.dynamicStates.begin(), desc.dynamicStates.end(), VK_DYNAMIC_STATE_LINE_WIDTH) != desc.dynamicStates.end();')]),
    ('missing: largePoints asked of every pipeline',
     [('    if (desc.rasterization.depthClampEnable && !on.depthClamp)                     // Lesson 24',
       '    if (!on.largePoints) missing.push_back("large points need the largePoints feature: DeviceBuilder::SetLargePoints(true)");\n'
       '    if (desc.rasterization.depthClampEnable && !on.depthClamp)                     // Lesson 24')]),
    ('build: the device\'s features not checked',
     [(FEATURES_END, FEATURES_END.replace('if (!all.empty())', 'if (false)'))]),
    ('build: refused as InvalidArgument',
     [(FEATURES_END, FEATURES_END.replace('ErrorCode::FeatureUnsupported', 'ErrorCode::InvalidArgument'))]),
    ('build: refused without the messages',
     [(FEATURES_END, FEATURES_END.replace('"the device lacks what the pipeline needs:" + all', '"the device lacks what the pipeline needs"'))]),
    ('build: the features asked before Validate (passes)',
     [(VALIDATE + '    // MissingDeviceFeatures (Lesson 23)', '    // MissingDeviceFeatures (Lesson 23)'),
      (FEATURES_END, FEATURES_END + VALIDATE)]),
    # ---- Step 12, points
    ('points: OnEdge only by x',
     [('    if (dx == half || dy == half) return PointCoverage::OnEdge;', '    if (dx == half) return PointCoverage::OnEdge;')]),
    ('points: OnEdge asked before Outside (passes)',
     [('    if (dx > half || dy > half) return PointCoverage::Outside;\n    if (dx == half || dy == half) return PointCoverage::OnEdge;',
       '    if (dx == half || dy == half) return PointCoverage::OnEdge;\n    if (dx > half || dy > half) return PointCoverage::Outside;')]),
    ('point coordinate: y runs upwards',
     [('    return PointCoordinate{0.5f + (x - px) / size, 0.5f + (y - py) / size};',
       '    return PointCoordinate{0.5f + (x - px) / size, 0.5f - (y - py) / size};')]),
    ('point coordinate: s and t swapped',
     [('    return PointCoordinate{0.5f + (x - px) / size, 0.5f + (y - py) / size};',
       '    return PointCoordinate{0.5f + (y - py) / size, 0.5f + (x - px) / size};')]),
    # ---- Step 13, BresenhamLine
    ('bresenham: every tie takes the larger y', [('            if (tie && dx * dy > 0) y += 1;', '            if (tie) y += 1;')]),
    ('bresenham: the last pixel drawn',
     [('        for (int64_t k = 0; k < std::llabs(dx); ++k) {', '        for (int64_t k = 0; k <= std::llabs(dx); ++k) {')]),
    ('bresenham: rounded down, not to the nearest', [('return int32_t(2 * r > den ? q + 1 : q);', 'return int32_t(q);')]),
    ('bresenham: y-major tie takes the larger x',
     [('            out.push_back(Pixel{x, int32_t(y)});', '            out.push_back(Pixel{x + (tie ? 1 : 0), int32_t(y)});')]),
    ('bresenham: y in float, slope first',
     [('            int32_t y = NearestOf(num, den, tie);',
       '            (void)num; const float v = float(from.y) + float(x - from.x) * (float(dy) / float(dx));\n'
       '            int32_t y = int32_t(std::floor(v)); tie = v - std::floor(v) == 0.5f; if (v - std::floor(v) > 0.5f) y += 1;')]),
    ('bresenham: no floor for a negative remainder (passes)', [('    if (r < 0) { q -= 1; r += den; }', '')]),
    ('bresenham: a diagonal taken as y-major (passes)',
     [('    if (std::llabs(dy) <= std::llabs(dx)) {', '    if (std::llabs(dy) < std::llabs(dx)) {')]),
    ('bresenham: 32-bit arithmetic (passes)',
     [('            int64_t num = int64_t(from.y) * dx + (x - from.x) * dy, den = dx;',
       '            int64_t num = int32_t(from.y * int32_t(dx) + int32_t(x - from.x) * int32_t(dy)), den = dx;')]),
    # ---- Step 14, CheckBresenhamLine
    ('check: one pixel too few is refused', [('    if (diff > 1 || diff < -1)', '    if (diff > 1 || diff < 0)')]),
    ('check: the count difference unsigned',
     [('    const int64_t diff = int64_t(drawn.size()) - int64_t(ref.size());', '    const size_t diff = drawn.size() - ref.size();')]),
    ('check: a y-major line judged by column',
     [('    const auto major = [&](const Pixel& p) { return xMajor ? p.x : p.y; };', '    const auto major = [&](const Pixel& p) { return p.x; };')]),
    ('check: two units allowed in y',
     [('std::llabs(int64_t(r.y) - p.y) <= 1) near = true;', 'std::llabs(int64_t(r.y) - p.y) <= 2) near = true;')]),
    # ---- Step 15, BresenhamWidth and StippleKeeps
    ('width: no less than 1 dropped', [('    return w < 1.0f ? 1u : uint32_t(w);', '    return uint32_t(w);')]),
    ('width: the range not rounded',
     [('    w = std::clamp(w, std::round(rangeMin), std::round(rangeMax));', '    w = std::clamp(w, rangeMin, rangeMax);')]),
    ('width: the width not rounded', [('    float w = std::round(width);', '    float w = width;')]),
    ('width: a half rounded down', [('    float w = std::round(width);', '    float w = std::ceil(width - 0.5f);')]),
    ('stipple: the factor not applied',
     [('    return ((pattern >> ((counter / factor) % 16u)) & 1u) != 0u;', '    return ((pattern >> (counter % 16u)) & 1u) != 0u;')]),
    ('stipple: the factor\'s range not checked', [('    if (factor < 1u || factor > 256u) return false;', '')]),
    ('stipple: bit 0 the highest',
     [('    return ((pattern >> ((counter / factor) % 16u)) & 1u) != 0u;', '    return ((pattern >> (15u - (counter / factor) % 16u)) & 1u) != 0u;')]),
    ('stipple: no mod 16',
     [('    return ((pattern >> ((counter / factor) % 16u)) & 1u) != 0u;', '    return ((pattern >> (counter / factor)) & 1u) != 0u;')]),
]
for name, pairs in M:
    for a, b in pairs: assert REF.count(a) == 1, (name, REF.count(a), a[:60])
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)
W = Path(tempfile.mkdtemp(prefix='mut23-'))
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


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '23'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
    v, p, f, _ = run(REF)
    print(f'{"unchanged":56s} {p}  {f}', flush=True)
for name, pairs in JOBS:
    text = REF
    for a, b in pairs: text = text.replace(a, b)
    v, p, f, lines = run(text)
    print(f'{name:56s} {v} {p}  {f}', flush=True)
    show = '.' if v == 'NO COUNT' else r'they crashed' if p.startswith('the run crashed') else \
           CRASH if any(x.startswith('CRASHED') for x in f) else None
    if show:
        for l in lines:
            if re.search(show, l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
