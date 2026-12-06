# Needs files from the course maintainers' folder, MAINTAINERS, which is not part of the course: see lessons/renders/README.md.
"""Lesson 73's mutations: each one change to the reference engine's Lesson 73 code; Test73Sparse.cpp must catch every one
not marked "(passes)".
    python3 mutations.py COURSE > mutations.out
The tests (TestMain, TestCraft, Test73Sparse) are compiled once, before the loop; refimpl.cpp is compiled as
lessonkit/fastref.py's pieces, so a mutation recompiles only the piece it changed, then everything is linked and run,
one mutation at a time. The flags are the earlier runner's (-O0: the tests' results do not depend on the optimisation).
ONLY='name|name' runs only those (with "unchanged"); DRYRUN=1 only counts the search strings; KEEP=dir keeps each
run's whole test output in dir/<name>.txt (to read what the layer said in a mutation's own run)
(python3 /home/you/frgtools/mutcheck.py 73 does the same without running anything).
A mutation is CAUGHT when a test fails and the run completes (its passing count plus its FAILED lines make every test);
CRASHED when tests are missing from the count, because the process died (an abort, a crash) and took the tests after
it with it; MISSED when nothing failed; BUILD FAILED when it does not compile; TIMED OUT after 600 s.
A name ending "(passes)" breaks a rule no test of this lesson can see on the course's machine: the page says "checked
only by reading it", and the run shows that the tests pass. The last nine were added for the FRG edition
(13 November 2026), one for each rule that had none."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path
sys.path.insert(0, 'MAINTAINERS/lessonkit')
import fastref

C = Path(sys.argv[1]); H = Path('MAINTAINERS/engine_reference')
REF = (H / 'refimpl.cpp').read_text()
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
    ('bindsparse: nothing to bind still binds (passes)', '    if (tiles.empty() && mipTail.empty()) return {};\n', ''),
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
for name, a, b in M: assert REF.count(a) == 1, (name, a[:60], REF.count(a))
if os.environ.get('DRYRUN'):
    print(f'{len(M)} mutations of refimpl.cpp: every search string found exactly once'); sys.exit(0)

W = Path(tempfile.mkdtemp())
shutil.copytree(C / 'frg' / 'include', W / 'include')
for f in (H / 'include').rglob('*.hpp'): shutil.copy(f, W / 'include' / f.relative_to(H / 'include'))
FRG = C / 'frg'
FLAGS = ['-std=c++20', '-O0', '-I', str(W / 'include'), '-I', 'third_party', '-I', 'tests', '-DFRG_HAS_SHADERC=1']
LIBS = ['-lshaderc', '-pthread', '-lvulkan']
env = {**os.environ, 'FRG_NO_RECORD': '1'}
TESTS = []                                            # compiled once: no mutation touches them
for t in ('TestMain', 'TestCraft', 'Test73Sparse'):
    o = W / f'{t}.o'
    subprocess.run(['g++', *FLAGS, '-c', f'tests/{t}.cpp', '-o', str(o)], cwd=FRG, check=True)
    TESTS.append(str(o))


def errors(text):
    return [l for l in (text or '').splitlines() if 'error' in l][:2]


def run(src, name='unchanged'):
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
    if os.environ.get('KEEP'):
        Path(os.environ['KEEP'], re.sub(r'[^A-Za-z0-9]+', '_', name) + '.txt').write_text(r.stdout + r.stderr)
    lines = r.stdout.splitlines()
    passing = next((l.strip() for l in lines if re.match(r'^\s*\d+ of \d+ passing', l)), '?')
    return passing, [l.strip() for l in lines if l.strip().startswith(('FAILED', 'CRASHED'))]


def verdict(p, f):
    if p.startswith(('BUILD FAILED', 'TIMED OUT')): return p.split(' after')[0]
    m = re.match(r'(\d+) of (\d+) passing', p)
    failed = sum(1 for l in f if l.startswith('FAILED'))
    whole = bool(m) and int(m.group(1)) + failed == int(m.group(2))
    if not whole: return 'CRASHED'
    return 'CAUGHT' if failed else 'MISSED'


p, f = run(REF)
print(f'{"unchanged":40s} {p.split(".")[0]}  {f}', flush=True)
ONLY = os.environ.get('ONLY', '')   # 'a|b': run only these, for a quick check
for name, a, b in M:
    if ONLY and name not in ONLY.split('|'): continue
    p, f = run(REF.replace(a, b), name)
    v = verdict(p, f)
    print(f'{name:40s} {v} {p.split(".")[0] if v not in ("BUILD FAILED", "TIMED OUT") else ""}  {f}', flush=True)
shutil.rmtree(W)
shutil.rmtree(fastref.CACHE / 'obj' / fastref._sha(' '.join(FLAGS) + '|' + str(FRG)), ignore_errors=True)   # this run's objects
