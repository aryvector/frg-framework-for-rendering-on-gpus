#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in the finished reference app (answer/a or answer/b, as after
its last step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py            (or: python3 make_variants.py DIR, DIR holding a/Source and b/Source)

Each patch starts with two lines patch ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

# name: (topic, words, [(file under Source/, old, new), ...])
A = 'Gradients.cpp'; AR = 'Shaders/read.comp'
B = 'Blur.cpp'; BS = 'Shaders/tiled.comp'; BD = 'Shaders/direct.comp'
VARIANTS = {
    'a01-one-texel-a-cell': ('77', 'the read fetches each cell\'s first texel 64 times, not its 64 texels: fast, and wrong', [
        (AR, '            const vec4 texel = texelFetch(source, cell * kCell + ivec2(dx, dy), 0);',
             '            const vec4 texel = texelFetch(source, cell * kCell, 0);')]),
    'a02-half-the-groups': ('77', 'the groups for 128 cells across, not 256: half of each pass is never read', [
        (A, 'readGroups_ = Pipelines::DispatchFor({kCells, kCells, 1u}, {kGroup, kGroup, 1u});',
            'readGroups_ = Pipelines::DispatchFor({kCells / 2u, kCells, 1u}, {kGroup, kGroup, 1u});')]),
    'a03-sampled-not-fetched': ('77', 'textureLod at the texel\'s centre, not texelFetch', [
        (AR, '            const vec4 texel = texelFetch(source, cell * kCell + ivec2(dx, dy), 0);',
             '            const vec4 texel = textureLod(source, (vec2(cell * kCell + ivec2(dx, dy)) + 0.5) / '
             'vec2(textureSize(source, 0)), 0.0);')]),
    'a04-block-bytes-a-texel': ('77', 'the bytes a texel taken as the bytes of a block: 8 for BC1, not 0.5', [
        (A, 'bytesPerTexel_[k] = static_cast<double>(bytes) / (static_cast<double>(kSize) * kSize);',
            'bytesPerTexel_[k] = static_cast<double>(bytes) / (static_cast<double>(kSize) * kSize);\n'
            '        bytesPerTexel_[k] = info.blockBytes;')]),
    'a05-every-block-four-by-four': ('77', 'the bytes a texel as a block\'s bytes over 16, as if every format had blocks of '
                                           '4 x 4', [
        (A, 'bytesPerTexel_[k] = static_cast<double>(bytes) / (static_cast<double>(kSize) * kSize);',
            'bytesPerTexel_[k] = static_cast<double>(bytes) / (static_cast<double>(kSize) * kSize);\n'
            '        bytesPerTexel_[k] = info.blockBytes / 16.0;')]),
    'a06-first-run-timed': ('77', 'no untimed first run, and the mean of the runs kept, not the median', [
        (A, '        milliseconds_[k] = times[times.size() / 2u];',
            '        milliseconds_[k] = 0.0;\n        for (const double t : times) milliseconds_[k] += t / times.size();'),
        (A, '                record(cb);\n            });',
            '            });')]),
    'a07-truncated': ('49', 'the 8-bit values cut off, not rounded to the nearest', [
        (A, 'const uint32_t stored = Formats::FloatToUnorm(exact[i][c], 8u);',
            'const uint32_t stored = static_cast<uint32_t>(exact[i][c] * 255.f);')]),
    'a08-packed-as-srgb': ('49', 'the packed image made R8G8B8A8_SRGB: its bytes read through the sRGB curve', [
        (A, 'kFormats{VK_FORMAT_R32G32B32A32_SFLOAT, VK_FORMAT_R8G8B8A8_UNORM,',
            'kFormats{VK_FORMAT_R32G32B32A32_SFLOAT, VK_FORMAT_R8G8B8A8_SRGB,'),
        (A, 'else if (kFormats[k] == VK_FORMAT_R8G8B8A8_UNORM)', 'else if (kFormats[k] == VK_FORMAT_R8G8B8A8_SRGB)')]),
    'a09-wide-alpha-first': ('49', 'the wide texel\'s four floats written alpha first', [
        (A, 'const float texel[4] = {exact[i].r, exact[i].g, exact[i].b, 1.f};',
            'const float texel[4] = {1.f, exact[i].r, exact[i].g, exact[i].b};')]),
    'a10-colours-swapped-at-packing': ('51', 'the codes chosen for color0 and color1, then packed with the two the other way '
                                              'round', [
        (A, '    return Formats::PackBc1Block(color0, color1, codes);\n}',
            '    return Formats::PackBc1Block(color1, color0, codes);\n}')]),
    'a11-codes-transposed': ('51', 'texel (x, y) of a block taken from 4x + y, not 4y + x', [
        (A, 'texels[i] = exact[(4u * by + i / 4u) * kSize + 4u * bx + i % 4u];',
            'texels[i] = exact[(4u * by + i % 4u) * kSize + 4u * bx + i / 4u];')]),
    'a12-copy-in-blocks': ('51', 'the copy\'s extent counted in blocks, 512 x 512, not in texels', [
        (A, 'const VkBufferImageCopy region = Resources::MakeBufferImageCopy(builder.Desc(), 0u, 0u, 1u);',
            'VkBufferImageCopy region = Resources::MakeBufferImageCopy(builder.Desc(), 0u, 0u, 1u);\n'
            '        if (info.compressed)\n            region.imageExtent = {kSize / 4u, kSize / 4u, 1u};')]),
    'a13-integer-division': ('77', 'the bytes a texel divided as whole numbers: BC1\'s half a byte becomes 0', [
        (A, 'bytesPerTexel_[k] = static_cast<double>(bytes) / (static_cast<double>(kSize) * kSize);',
            'bytesPerTexel_[k] = static_cast<double>(bytes / (kSize * kSize));')]),
    'b01-directions-swapped': ('77', 'the two directions swapped: the rows\' ways given 0, 1, the columns\' 1, 0', [
        (B, 'const Pass pass{rows ? 1 : 0, rows ? 0 : 1, count, way};', 'const Pass pass{rows ? 0 : 1, rows ? 1 : 0, count, way};')]),
    'b02-whole-tile-each': ('77', 'each invocation copies the whole tile, 80 texels, not its share of it', [
        (BS, '    for (int i = int(gl_LocalInvocationID.x); i < kTile; i += kLine)',
             '    for (int i = 0; i < kTile; ++i)')]),
    'b03-counted-once': ('77', 'each invocation adds 1 to the counter, not the texels it read', [
        (BD, '        atomicAdd(reads[pass.way], n);', '        atomicAdd(reads[pass.way], 1u);')]),
    'b04-no-barrier': ('57', 'no barrier between filling the tile and reading it', [
        (BS, '    barrier();                                   // every entry written before any is read\n', '')]),
    'b05-no-left-halo': ('57', 'the tile without the 8 texels before the group: entries 0 to 7 never written', [
        (BS, '    for (int i = int(gl_LocalInvocationID.x); i < kTile; i += kLine)',
             '    for (int i = int(gl_LocalInvocationID.x) + kRadius; i < kTile; i += kLine)')]),
    'b06-no-right-halo': ('57', 'the tile without the 8 texels after the group: entries 72 to 79 never written', [
        (BS, '    for (int i = int(gl_LocalInvocationID.x); i < kTile; i += kLine)',
             '    for (int i = int(gl_LocalInvocationID.x); i < kTile - kRadius; i += kLine)')]),
    'b07-return-before-barrier': ('57', 'an invocation past the image\'s edge returns before the barrier (here none is past '
                                        'it)', [
        (BS, '    uint n = 0u;\n    for (int i',
             '    if (first.x + int(gl_LocalInvocationID.x) * pass.dir.x >= size.x ||\n'
             '        first.y + int(gl_LocalInvocationID.x) * pass.dir.y >= size.y)\n        return;\n'
             '    uint n = 0u;\n    for (int i')]),
    'b08-every-view-layer-0': ('48', 'every way\'s view of layer 0', [
        (B, 'view.range     = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, way, 1u};',
            'view.range     = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 1u, 0u, 1u};')]),
    'b09-one-layer': ('48', 'the results made with one layer, not four', [
        (B, '        .SetArrayLayers(4u)\n', '')]),
    'b10-show-reads-one-layer': ('48', 'show.comp given the 2D view of layer 0, not the image\'s view of all four', [
        (B, '.WriteImage(0, results_->View(), sampler_->Handle()', '.WriteImage(0, layers_[0]->Handle(), sampler_->Handle()')]),
    'b11-tile-from-the-group': ('57', 'entry i of the tile filled with the texel i along the line from the group\'s first, '
                                      'not i - 8: the tile starts at the group, not 8 before it', [
        (BS, 'tile[i] = texelFetch(plaid, clamp(first + (i - kRadius) * pass.dir, ivec2(0), size - 1), 0);',
             'tile[i] = texelFetch(plaid, clamp(first + i * pass.dir, ivec2(0), size - 1), 0);')]),
    'b12-averaged-across-the-line': ('77', 'read straight, the 17 texels taken across the group\'s line, not along it: the '
                                           'rows\' ways average down, the columns\' across', [
        (BD, 'sum += texelFetch(plaid, clamp(p + k * pass.dir, ivec2(0), size - 1), 0);',
             'sum += texelFetch(plaid, clamp(p + k * pass.dir.yx, ivec2(0), size - 1), 0);')]),
    'a14-no-barrier-after-the-fill': ('26', 'no barrier between the fill of the sums and the first read\'s writes to them', [
        (A, '''                Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                                          VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
''', '')]),
    'b13-no-barrier-after-the-fill': ('26', 'no barrier between the fill of the counters and the shaders\' adds to them', [
        (B, '''            Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                                      VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                                      VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);
''', '')]),
    'b14-add-not-atomic': ('57', 'the reads added to the counter with +=, not atomicAdd, in both blurs', [
        (BD, '        atomicAdd(reads[pass.way], n);', '        reads[pass.way] += n;'),
        (BS, '        atomicAdd(reads[pass.way], n);', '        reads[pass.way] += n;')]),
    'b15-counted-in-every-run': ('77', 'the timed runs count their reads too: each counter holds six runs\' reads', [
        (B, '[&](VkCommandBuffer cb) { record(cb, 0u); }', '[&](VkCommandBuffer cb) { record(cb, 1u); }')]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    finals = {}
    for x in 'ab':
        if len(sys.argv) > 1:
            finals[x] = Path(sys.argv[1]) / x
            continue
        d = Path(tempfile.mkdtemp()) / x
        subprocess.run([sys.executable, UNMARK, str(ANSWER / x), str(d)], check=True, capture_output=True)
        finals[x] = d
    written = 0
    for name, (topic, words, edits) in VARIANTS.items():
        src = finals[name[0]] / 'Source'
        if not src.exists():
            continue
        changed = {}
        for f, old, new in edits:
            text = changed.get(f, (src / f).read_text())
            if text.count(old) != 1: raise SystemExit(f'{name}: {f}: the text to change is there {text.count(old)} times')
            changed[f] = text.replace(old, new)
        diff = f'Mistake: {words}\nTopic: Lesson {topic}\n'
        for f, text in changed.items():
            diff += ''.join(difflib.unified_diff((src / f).read_text().splitlines(True), text.splitlines(True),
                                                 f'a/Source/{f}', f'b/Source/{f}'))
        (out / f'{name}.patch').write_text(diff)
        written += 1
    print(f'{written} patches in {out}')


if __name__ == '__main__':
    main()
