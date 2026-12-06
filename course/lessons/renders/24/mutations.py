# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 24's mutations: each one a change to the reference engine's Lesson 24 code (refimpl.cpp), a mistake a learner
could make, aimed at one rule of the page. Test24Clipping.cpp must catch each, except those marked "(passes)": a rule no
test can see, which the page calls "checked only by reading" (the run measures that it passes).
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357) and
Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, as TestEngine.bat builds: cl, /W3.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and runs
TestEngine.bat 24 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). TestEngine.bat builds
every file again on each run. A run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up
to then is reported. ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs
every n-th mutation from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before
any compile. FULL=1 also prints every line of each run (renders/mutations-rows.out: FULL=1 ONLY='features:
shaderClipDistance row left out|features: shaderCullDistance row left out|features: depthClamp row left out').
NOLAYER=1 hides the validation layer from the Vulkan loader (VK_LAYER_PATH names an empty folder, so the loader finds no
explicit layer; renders/mutations-nolayer.out: NOLAYER=1 FULL=1 ONLY='features: shaderClipDistance row left out|features:
shaderCullDistance row left out'). Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes), MISSED (every test passes), WAITS (a function is
still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
The first 22 are the earlier runs'; the rest were added 13 November, for the rules of Steps 9 to 14 that had none.
In refimpl.cpp, Build has MissingDeviceFeatures' checks written out (an earlier lesson's function must not call a later
one's), so "build:" changes that copy and "features:" MissingDeviceFeatures itself. Moved to Windows on 4 December."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first


def pad(a, b):
    """b, with blank lines added so it has as many lines as a: the lines after it keep their numbers."""
    return b + '\n' * max(0, a.count('\n') - b.count('\n'))


KEEP = '            if (da >= 0.0f)\n                out.push_back(a);\n'
CROSS = ('            if ((da > 0.0f && db < 0.0f) || (da < 0.0f && db > 0.0f))   // the edge crosses the plane: a new vertex on it\n'
         '            {\n'
         '                const float t = da / (da - db);\n'
         '                out.push_back(ClipPosition{a.x + t * (b.x - a.x), a.y + t * (b.y - a.y), a.z + t * (b.z - a.z), a.w + t * (b.w - a.w)});\n'
         '            }\n')
# (name, [(search, replacement), ...])
M = [
    ('near: z <= 0 counts as outside',
     [('        if (p.z < 0.0f) outside |= ClipPlane::Near;', '        if (p.z <= 0.0f) outside |= ClipPlane::Near;')]),
    ('far: z > 1 instead of z > w',
     [('        if (p.z > p.w)  outside |= ClipPlane::Far;', '        if (p.z > 1.0f)  outside |= ClipPlane::Far;')]),
    ('outside: compared with |w|',
     [('    if (p.x < -p.w) outside |= ClipPlane::MinusX;\n    if (p.x > p.w)  outside |= ClipPlane::PlusX;',
       '    if (p.x < -std::fabs(p.w)) outside |= ClipPlane::MinusX;\n    if (p.x > std::fabs(p.w))  outside |= ClipPlane::PlusX;')]),
    ('clamp: low = minDepth (no min/max)',
     [('    const float low = std::min(viewport.minDepth, viewport.maxDepth);    // the range may run either way',
       '    const float low = viewport.minDepth;')]),
    ('transform: z not divided by w',
     [('const float xd = p.x / p.w, yd = p.y / p.w, zd = p.z / p.w;', 'const float xd = p.x / p.w, yd = p.y / p.w, zd = p.z;')]),
    ('flipped: y = 0 instead of the bottom edge',
     [('    return VkViewport{0.0f, height, width, -height, minDepth, maxDepth};',
       '    return VkViewport{0.0f, 0.0f, width, -height, minDepth, maxDepth};')]),
    ('clip: OpenGL near plane p.w + p.z',
     [('    case 4: return p.z;                                         //  0 <= z', '    case 4: return p.w + p.z;')]),
    ('clip: no closing edge',
     [('            const ClipPosition& b = in[(i + 1) % in.size()];        // the edge from a to the next vertex, the last to the first',
       '            if (i + 1 == in.size()) { if (ClipDistanceTo(a, plane) >= 0.0f) out.push_back(a); continue; }\n'
       '            const ClipPosition& b = in[i + 1];')]),
    ('clip: crossing (da >= 0) != (db >= 0)',
     [('            if ((da > 0.0f && db < 0.0f) || (da < 0.0f && db > 0.0f))   // the edge crosses the plane: a new vertex on it',
       '            if ((da >= 0.0f) != (db >= 0.0f))')]),
    ('clip: keeps only da > 0',
     [('            if (da >= 0.0f)\n                out.push_back(a);', '            if (da > 0.0f)\n                out.push_back(a);')]),
    ('clip: w not mixed (kept from a)',
     [('a.z + t * (b.z - a.z), a.w + t * (b.w - a.w)});', 'a.z + t * (b.z - a.z), a.w});')]),
    ('viewport: v.width <= 0 (NaN passes)',
     [('    if (!(v.width > 0.0f)) problems.push_back(', '    if (v.width <= 0.0f) problems.push_back(')]),
    ('viewport: minDepth > 1 not refused',
     [('    if (v.minDepth < 0.0f || v.minDepth > 1.0f)', '    if (v.minDepth < 0.0f)')]),
    ('viewport: maxDepth < 0 not refused',
     [('    if (v.maxDepth < 0.0f || v.maxDepth > 1.0f)', '    if (v.maxDepth > 1.0f)')]),
    ('viewport: negative height refused',
     [('    if (std::fabs(v.height) > maxH)', '    if (v.height <= 0.0f) problems.push_back("height not above 0");\n    if (std::fabs(v.height) > maxH)')]),
    ('viewport: height compared, not |height|',
     [('    if (std::fabs(v.height) > maxH)', '    if (v.height > maxH)')]),
    ('viewport: y + height below the bounds not checked',
     [('    if (v.y + v.height < lo) problems.push_back(', '    if (false) problems.push_back(')]),
    ('features: depthClamp rule left out',
     [('    if (desc.rasterization.depthClampEnable && !on.depthClamp)                     // Lesson 24',
       '    if (false)                     // Lesson 24')]),
    ('features: SetShaderCullDistance sets clip',
     [('DeviceBuilder& DeviceBuilder::SetShaderCullDistance(bool e) { desc_.features.shaderCullDistance = e; return *this; }',
       'DeviceBuilder& DeviceBuilder::SetShaderCullDistance(bool e) { desc_.features.shaderClipDistance = e; return *this; }')]),
    # added 12 November (B_NOTES 24, item 3): a row of the feature table left out, the check and the enable together
    ('features: depthClamp row left out',
     [('    need(want.depthClamp, h10.depthClamp, "depthClamp"); need(want.shaderClipDistance', '    need(want.shaderClipDistance'),
      ('    e10.features.depthClamp = want.depthClamp; e10.features.shaderClipDistance', '    e10.features.shaderClipDistance')]),
    ('features: shaderClipDistance row left out',
     [('need(want.depthClamp, h10.depthClamp, "depthClamp"); need(want.shaderClipDistance, h10.shaderClipDistance, "shaderClipDistance");', 'need(want.depthClamp, h10.depthClamp, "depthClamp");'),
      ('e10.features.depthClamp = want.depthClamp; e10.features.shaderClipDistance = want.shaderClipDistance; ', 'e10.features.depthClamp = want.depthClamp; ')]),
    ('features: shaderCullDistance row left out',
     [('    need(want.shaderCullDistance, h10.shaderCullDistance, "shaderCullDistance");\n', ''),
      (' e10.features.shaderCullDistance = want.shaderCullDistance;', '')]),
    # added 13 November: the rules of Steps 9 to 14 that had no mutation
    ('setters: SetDepthClamp returns another builder',
     [('DeviceBuilder& DeviceBuilder::SetDepthClamp(bool e) { desc_.features.depthClamp = e; return *this; }',
       'DeviceBuilder& DeviceBuilder::SetDepthClamp(bool e) { desc_.features.depthClamp = e; return *new DeviceBuilder(); }')]),
    ('setters: SetDepthClamp can only turn it on (passes)',
     [('DeviceBuilder& DeviceBuilder::SetDepthClamp(bool e) { desc_.features.depthClamp = e; return *this; }',
       'DeviceBuilder& DeviceBuilder::SetDepthClamp(bool e) { desc_.features.depthClamp = desc_.features.depthClamp || e; return *this; }')]),
    ('features: the message does not name the setter',
     [('        missing.push_back("depth clamp needs the depthClamp feature: DeviceBuilder::SetDepthClamp(true)");',
       '        missing.push_back("depth clamp needs the depthClamp feature");')]),
    ('features: depth clamp refused even with the feature',
     [('    if (desc.rasterization.depthClampEnable && !on.depthClamp)                     // Lesson 24',
       '    if (desc.rasterization.depthClampEnable)                     // Lesson 24')]),
    ('build: depth clamp not refused',
     [('        if (desc_.rasterization.depthClampEnable && !on.depthClamp)\n', '        if (false)\n')]),
    ('outside: MinusY and PlusY swapped',
     [('    if (p.y < -p.w) outside |= ClipPlane::MinusY;\n    if (p.y > p.w)  outside |= ClipPlane::PlusY;',
       '    if (p.y < -p.w) outside |= ClipPlane::PlusY;\n    if (p.y > p.w)  outside |= ClipPlane::MinusY;')]),
    ('outside: depthClip ignored',
     [('    if (depthClip)                                              // depth clamp on: no near or far plane',
       '    if (true)                                              // depth clamp on: no near or far plane')]),
    ('transform: the viewport\'s x taken as its centre',
     [('    return FramebufferPosition{viewport.width * 0.5f * xd + viewport.x + viewport.width * 0.5f,',
       '    return FramebufferPosition{viewport.width * 0.5f * xd + viewport.x,')]),
    ('transform: the depth clamped (passes)',
     [('                               (viewport.maxDepth - viewport.minDepth) * zd + viewport.minDepth};',
       '                               ClampDepth((viewport.maxDepth - viewport.minDepth) * zd + viewport.minDepth, viewport)};')]),
    ('flipped: the height not negated',
     [('    return VkViewport{0.0f, height, width, -height, minDepth, maxDepth};', '    return VkViewport{0.0f, height, width, height, minDepth, maxDepth};')]),
    ('clip: depthClip ignored', [('    const int planes = depthClip ? 6 : 4;', '    const int planes = 6;')]),
    ('clip: the new vertex before a', [(KEEP + CROSS, CROSS + KEEP)]),
    ('clip: t measured from b', [('                const float t = da / (da - db);', '                const float t = db / (db - da);')]),
    ('viewport: the maximum width not checked', [('    if (v.width > maxW) problems.push_back(', '    if (false) problems.push_back(')]),
    ('viewport: x + width not checked', [('    if (v.x + v.width > hi) problems.push_back(', '    if (false) problems.push_back(')]),
    ('viewport: a height of 0 refused (passes)',
     [('    if (std::fabs(v.height) > maxH)', '    if (v.height == 0.0f) problems.push_back("a height of 0");\n    if (std::fabs(v.height) > maxH)')]),
]
for name, pairs in M:
    for a, b in pairs: assert REF.count(a) == 1, (name, REF.count(a), a[:60])
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)
W = Path(tempfile.mkdtemp(prefix='mut24-'))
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
if os.environ.get('NOLAYER'):
    (W / 'no-layers').mkdir()
    env['VK_LAYER_PATH'] = str(W / 'no-layers')                # the loader looks for explicit layers only there
    print('validation layer: hidden (VK_LAYER_PATH names an empty folder)', flush=True)
elif os.environ.get('FULL'):
    print('validation layer: the Vulkan SDK\'s, 1.4.357, as installed', flush=True)


def run(ref):
    (W / 'frg' / 'src' / 'Reference.cpp').write_text(ref, encoding='utf-8')
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '24'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
    if passing == 'no summary' and any(re.search(r'(?i)they crashed', l) for l in lines):   # the whole run died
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
    for a, b in pairs: text = text.replace(a, pad(a, b))
    v, p, f, lines = run(text)
    print(f'{name:56s} {v} {p}  {f}', flush=True)
    if os.environ.get('FULL'): print('\n'.join(lines), flush=True)   # every line of the run: why it failed
    elif v == 'NO COUNT' or p.startswith('the run crashed'):
        for l in lines:
            if re.search(r'(?i)crash|exception|violation|0xc0', l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
