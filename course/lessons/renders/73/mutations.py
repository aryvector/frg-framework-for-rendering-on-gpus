# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 73's mutations: each one change to the reference engine's Lesson 73 code (refimpl.cpp), a mistake against one
rule of Steps 9 to 13. Test73Sparse.cpp must catch every one, except those marked (passes): the ones the page says no
test can see ("checked only by reading").
    python mutations.py <your course folder> > mutations.out      (Git Bash or cmd; TestEngine.bat finds cl)
Needs the reference engine (MAINTAINERS/engine_reference: not in your copy); mutations.out is its run.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), as TestEngine.bat builds: cl, /W3. The GPU is
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, with validation layer 1.4.357. It cannot bind sparse memory, so three of
the 19 tests are skipped in every run: a mutation that only they would see is MISSED here.
A mutation is a (name, search, replace) triple, or (name, [(search, replace), ...]) for one made of several changes,
applied in order.
Each mutation edits refimpl.cpp, puts it in a copy of the course's frg/ as its only source (src/Reference.cpp), and
runs TestEngine.bat 73 there, as the learner runs it from a Windows prompt (Git's Unix tools off PATH). The reference's
headers are copied over the course's once, before the first run. TestEngine.bat builds every file again on each run. A
run still going after LIMIT seconds is ended with taskkill /T /F, and what it printed up to then is reported.
ONLY='name|name' runs only those (a name that matches none runs only "unchanged"). PART=k/n runs every n-th mutation
from the k-th (part 1 also runs "unchanged"). DRYRUN=1 checks every search string and stops before any compile.
KEEP=DIR writes what each run printed to DIR/<name>.txt.
Each search string must occur exactly once in refimpl.cpp.
Verdicts: CAUGHT (a test fails or crashes, or the whole run crashes or stops), MISSED (every test passes), WAITS (a
function is still to write), NOT BUILT (the mutation itself is wrong), NO COUNT (no summary line: nothing to count).
Moved to Windows on 13 December 2026, the list of mutations unchanged but for one name: "bindsparse: nothing to bind
still binds" lost its "(passes)", since here the family question that follows refuses even an empty bind."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text(encoding='utf-8')
LIMIT = 900   # seconds: a run builds every file again first
M = [
    ('tail: at the first level not counted', '    return level >= layout.mipTailFirstLevel && level < layout.mipLevels;', '    return level > layout.mipTailFirstLevel && level < layout.mipLevels;'),
    ('tail: past the last level counted', '    return level >= layout.mipTailFirstLevel && level < layout.mipLevels;', '    return level >= layout.mipTailFirstLevel;'),
    ('tiles: tail levels counted', '    if (level >= layout.mipLevels || IsInMipTail(layout, level) || layout.tile.width == 0u', '    if (level >= layout.mipLevels || layout.tile.width == 0u'),
    ('tiles: past the last level counted', '    if (level >= layout.mipLevels || IsInMipTail(layout, level) || layout.tile.width == 0u', '    if (IsInMipTail(layout, level) || layout.tile.width == 0u'),
    ('tiles: rounded down', '    return {(texels.width + layout.tile.width - 1u) / layout.tile.width,', '    return {texels.width / layout.tile.width,'),
    ('tiles: level 0 extent always', '    const VkExtent3D texels = MipExtent({layout.extent.width, layout.extent.height, 1u}, level);   // halved, never below 1', '    const VkExtent3D texels = MipExtent({layout.extent.width, layout.extent.height, 1u}, 0u);'),
    ('tiles: halved without a floor', '    const VkExtent3D texels = MipExtent({layout.extent.width, layout.extent.height, 1u}, level);   // halved, never below 1', '    const VkExtent3D texels{layout.extent.width >> level, layout.extent.height >> level, 1u};'),
    ('count: level 0 only', '        const VkExtent2D tiles = TilesInLevel(layout, level);   // {0, 0} in the tail', '        const VkExtent2D tiles = TilesInLevel(layout, 0u);'),
    ('bind: offset in tiles', '    const uint32_t x = tile.x * layout.tile.width;', '    const uint32_t x = tile.x;'),
    ('bind: y from the width', '    const uint32_t y = tile.y * layout.tile.height;', '    const uint32_t y = tile.y * layout.tile.width;'),
    ('bind: edge not cut', '    bind.extent = {x < level.width ? std::min(layout.tile.width, level.width - x) : layout.tile.width,', '    bind.extent = {layout.tile.width,'),
    ('bind: edge cut by level 0', '    const VkExtent3D level = MipExtent({layout.extent.width, layout.extent.height, 1u}, tile.level);', '    const VkExtent3D level = MipExtent({layout.extent.width, layout.extent.height, 1u}, 0u);'),
    ('bind: level lost', '    bind.subresource = {VK_IMAGE_ASPECT_COLOR_BIT, tile.level, 0u};', '    bind.subresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u};'),
    ('bind: offset kept when unbinding', '    bind.memoryOffset = memory == VK_NULL_HANDLE ? 0u : memoryOffset;   // ignored when unbinding', '    bind.memoryOffset = memoryOffset;'),
    ('tail bind: offset 0', '    bind.resourceOffset = layout.mipTailOffset;   // the tail\'s place in the image\'s opaque range', '    bind.resourceOffset = 0u;'),
    ('tail bind: a page', '    bind.size = layout.mipTailBytes;', '    bind.size = 65536u;'),
    ('valid: level past the last not checked', '        if (b.tile.level >= layout.mipLevels)\n        {', '        if (false)\n        {'),
    ('valid: tail not checked', '        if (IsInMipTail(layout, b.tile.level))\n        {', '        if (false)\n        {'),
    ('valid: outside, x only', '        if (b.tile.x >= tiles.width || b.tile.y >= tiles.height)', '        if (b.tile.x >= tiles.width)'),
    ('valid: outside, one past allowed', '        if (b.tile.x >= tiles.width || b.tile.y >= tiles.height)', '        if (b.tile.x > tiles.width || b.tile.y > tiles.height)'),
    ('valid: unbinding skips the tile check', '        const VkExtent2D tiles = TilesInLevel(layout, b.tile.level);\n        if (b.tile.x', '        if (!b.memoryOffset) continue;\n        const VkExtent2D tiles = TilesInLevel(layout, b.tile.level);\n        if (b.tile.x'),
    ('valid: page multiple not checked', '        if (layout.pageBytes != 0u && at % layout.pageBytes != 0u)', '        if (false)'),
    ('valid: start only', '        if (at > memoryBytes || memoryBytes - at < layout.pageBytes)', '        if (at >= memoryBytes)'),
    ('valid: sum that wraps', '        if (at > memoryBytes || memoryBytes - at < layout.pageBytes)', '        if (at + layout.pageBytes > memoryBytes)'),
    ('valid: aliasing always allowed', '        if (aliasingEnabled) continue;', '        continue;'),
    ('valid: aliasing never allowed', '        if (aliasingEnabled) continue;', '        if (false) continue;'),
    ('valid: unbindings alias', '            if (SameTile(earlier.tile, b.tile) || !earlier.memoryOffset || *earlier.memoryOffset != at ||', '            if (SameTile(earlier.tile, b.tile) || (earlier.memoryOffset && *earlier.memoryOffset != at) ||'),
    ('valid: a tile twice not checked', '            if (SameTile(bindings[j].tile, b.tile))', '            if (false)'),
    ('valid: an unbinding twice not checked', '            if (SameTile(bindings[j].tile, b.tile))', '            if (SameTile(bindings[j].tile, b.tile) && b.memoryOffset)'),
    ('valid: a tile twice called aliasing', '            if (SameTile(earlier.tile, b.tile) || !earlier.memoryOffset', '            if (!earlier.memoryOffset'),
    ('query: page from the size', '        layout.pageBytes = memory.alignment;   // the page: every memoryOffset a multiple of it (01105)', '        layout.pageBytes = memory.size;'),
    ('query: tile swapped', '        layout.tile = {r.formatProperties.imageGranularity.width, r.formatProperties.imageGranularity.height};', '        layout.tile = {r.formatProperties.imageGranularity.height, r.formatProperties.imageGranularity.width};'),
    ('query: no memory types', '        layout.memoryTypeBits = memory.memoryTypeBits;', '        layout.memoryTypeBits = 0u;'),
    ('query: extent lost', '        layout.extent = extent;\n', ''),
    ('query: any aspect (passes)', '        if (!(r.formatProperties.aspectMask & VK_IMAGE_ASPECT_COLOR_BIT)) continue;\n        SparseImageLayout layout;', '        SparseImageLayout layout;'),
    ('query: tail not clamped (passes)', '        layout.mipTailFirstLevel = std::min(r.imageMipTailFirstLod, mipLevels);', '        layout.mipTailFirstLevel = r.imageMipTailFirstLod;'),
    ('query: tail bytes always (passes)', '        layout.mipTailBytes = layout.mipTailFirstLevel < mipLevels ? r.imageMipTailSize : 0u;', '        layout.mipTailBytes = r.imageMipTailSize;'),
    ('query: tail offset lost (passes)', '        layout.mipTailOffset = r.imageMipTailOffset;\n', ''),
    ('bindsparse: nothing to bind still binds', '    if (tiles.empty() && mipTail.empty()) return {};\n', ''),
    ('bindsparse: not waited', '    const VkResult waited = bound == VK_SUCCESS ? vkWaitForFences(device.Handle(), 1u, &fence, VK_TRUE, fiveSeconds) : VK_SUCCESS;', '    const VkResult waited = VK_SUCCESS;'),
    ('bindsparse: no fence given', '    const VkResult bound = vkQueueBindSparse(device.GraphicsQueue().Handle(), 1u, &info, fence);', '    const VkResult bound = vkQueueBindSparse(device.GraphicsQueue().Handle(), 1u, &info, VK_NULL_HANDLE);'),
    ('bindsparse: tiles lost', '    info.imageBindCount = tiles.empty() ? 0u : 1u;', '    info.imageBindCount = 0u;'),
    # ---- added for the FRG edition (13 November 2026): one for each rule that had none
    ('bind: a tile past the edge has no extent (passes)', '    bind.extent = {x < level.width ? std::min(layout.tile.width, level.width - x) : layout.tile.width,', '    bind.extent = {x < level.width ? std::min(layout.tile.width, level.width - x) : 0u,'),
    ('valid: names without the level', '    return "tile (" + std::to_string(t.x) + ", " + std::to_string(t.y) + ") of level " + std::to_string(t.level);', '    return "tile (" + std::to_string(t.x) + ", " + std::to_string(t.y) + ")";'),
    ('valid: an unbinding checked as page 0', '        if (!b.memoryOffset) continue;   // an unbinding takes no memory\n        const VkDeviceSize at = *b.memoryOffset;', '        const VkDeviceSize at = b.memoryOffset.value_or(0u);'),
    ('valid: aliasing against later bindings too', '        for (size_t j = 0; j < i; ++j)\n        {\n            const TileBinding& earlier = bindings[j];', '        for (size_t j = 0; j < bindings.size(); ++j)\n        {\n            if (j == i) continue;\n            const TileBinding& earlier = bindings[j];'),
    ('query: no colour entry, another code (passes)', '    return Error(ErrorCode::FeatureUnsupported, "the device reports no sparse memory requirements for the image\'s colour aspect");', '    return Error(ErrorCode::InvalidArgument, "the device reports no sparse memory requirements for the image\'s colour aspect");'),
    ('bindsparse: the queue family not asked (passes)', '    if (family >= count || !(families[family].queueFlags & VK_QUEUE_SPARSE_BINDING_BIT))', '    if (false)'),
    ('bindsparse: an empty tail list passed', '    info.imageOpaqueBindCount = mipTail.empty() ? 0u : 1u;', '    info.imageOpaqueBindCount = 1u;'),
    ('bindsparse: no queue wait after a timeout (passes)', '    if (waited == VK_TIMEOUT) vkQueueWaitIdle(device.GraphicsQueue().Handle());   // the fence may still be in use\n', ''),
    ('bindsparse: a timeout as a failed call (passes)', '    if (waited == VK_TIMEOUT) return Error(ErrorCode::Timeout, "the binds were not done after 5 seconds", waited);', '    if (waited == VK_TIMEOUT) return Error(ErrorCode::VulkanCallFailed, "the binds were not done after 5 seconds", waited);'),
]


def pairs(m):
    return m[1] if isinstance(m[1], list) else [(m[1], m[2])]


def mutate(m):
    text = REF
    for a, b in pairs(m):
        assert text.count(a) == 1, (m[0], a[:60], text.count(a))
        text = text.replace(a, b)
    return text


for m in M: mutate(m)
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp(prefix='mut73-'))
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
    p = subprocess.Popen(['cmd', '/c', str(W / 'frg' / 'TestEngine.bat'), '73'], cwd=W / 'frg', stdout=subprocess.PIPE,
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
    if passing == 'no summary' and failed: passing = f'no summary: the run stopped, exit {p.returncode}'
    if stopped: passing = f'stopped with taskkill after {LIMIT} s; {passing}'
    verdict = 'CAUGHT' if failed else 'WAITS' if any('waiting for functions' in l for l in lines) else \
              'MISSED' if passing != 'no summary' else 'NO COUNT'
    return verdict, passing.split('.')[0], failed, lines


ONLY = os.environ.get('ONLY', '')
k, n = (int(x) for x in os.environ.get('PART', '1/1').split('/'))
JOBS = [m for i, m in enumerate(M) if i % n == k - 1 and (not ONLY or m[0] in ONLY.split('|'))]
if k == 1:
    v, p, f, _ = run(REF)
    print(f'{"unchanged":56s} {p}  {f}', flush=True)
for m in JOBS:
    v, p, f, lines = run(mutate(m))
    if KEEP:
        (KEEP / (re.sub(r'[^A-Za-z0-9]+', '_', m[0]).strip('_') + '.txt')).write_text(
            ''.join(l.replace(str(W), '<copy>') + '\n' for l in lines), encoding='utf-8')
    print(f'{m[0]:56s} {v} {p}  {f}', flush=True)
    if p.startswith('the run crashed') or any(x.startswith('CRASHED') for x in f):
        for l in lines:
            if CRASH.search(l) and not l.startswith('  FAILED') and not l.startswith('  CRASHED'):
                print(f'    | {l.strip()}', flush=True)
shutil.rmtree(W, ignore_errors=True)
