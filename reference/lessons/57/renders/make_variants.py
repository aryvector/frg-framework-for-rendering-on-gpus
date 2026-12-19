#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in the finished reference app (answer/a or answer/b, as after
its last step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py

Each patch starts with two lines git apply ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

A = 'Starfield.cpp'; AG = 'Shaders/glow.comp'
B = 'Poster.cpp'; BH = 'Shaders/histogram.comp'

TILE_LOOP = (
    '    for (int i = int(gl_LocalInvocationIndex); i < kTile * kTile; i += kGroup * kGroup)\n'
    '    {\n'
    '        const ivec2 q = corner + ivec2(i % kTile, i / kTile);\n'
    '        tile[i] = textureLod(sky, (vec2(q) + 0.5) / vec2(size), 0.0);   // the sky at the pixel\'s centre\n'
    '    }\n')
OWN_ONLY = (
    '    const ivec2 own = ivec2(gl_LocalInvocationID.xy) + kRadius;      // its own pixel, at its place in the tile\n'
    '    const ivec2 q = ivec2(gl_GlobalInvocationID.xy);\n'
    '    tile[own.y * kTile + own.x] = textureLod(sky, (vec2(q) + 0.5) / vec2(size), 0.0);\n')
STRIPS = (
    '    const ivec2 own = ivec2(gl_LocalInvocationID.xy) + kRadius;      // its own pixel, and across the nearest edges\n'
    '    const ivec2 q = ivec2(gl_GlobalInvocationID.xy);\n'
    '    const ivec2 l = ivec2(gl_LocalInvocationID.xy);\n'
    '    ivec2 offsets[5] = ivec2[5](ivec2(0), ivec2(0), ivec2(0), ivec2(0), ivec2(0));\n'
    '    if (l.x < kRadius) offsets[1] = ivec2(-kRadius, 0);\n'
    '    if (l.x >= kGroup - kRadius) offsets[2] = ivec2(kRadius, 0);\n'
    '    if (l.y < kRadius) offsets[3] = ivec2(0, -kRadius);\n'
    '    if (l.y >= kGroup - kRadius) offsets[4] = ivec2(0, kRadius);\n'
    '    for (int k = 0; k < 5; ++k)\n'
    '    {\n'
    '        const ivec2 e = own + offsets[k];\n'
    '        tile[e.y * kTile + e.x] = textureLod(sky, (vec2(q + offsets[k]) + 0.5) / vec2(size), 0.0);\n'
    '    }\n')
SKY_TO_READ = (
    '    Resources::TransitionImage(cb, sky, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,\n'
    '                               VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);\n')
COUNT_IF = '    if (p.x < area.size.x && p.y < area.size.y)     // past the area\'s edge: no pixel, but the barriers still\n'

# name: (topic, words, [(file under Source/, old, new), ...])
VARIANTS = {
    'a01-no-barrier': ('57', 'no barrier() between filling the tile and reading it', [
        (AG, '    barrier();                                  // every entry written before any is read\n', '')]),
    'a02-no-halo': ('57', 'no halo: each invocation writes only its own pixel into the tile, the 6 around the group never', [
        (AG, '    const ivec2 corner = ivec2(gl_WorkGroupID.xy) * kGroup - kRadius;\n', ''),
        (AG, TILE_LOOP, OWN_ONLY)]),
    'a03-halo-without-corners': ('57', 'the halo as four strips: each invocation its own pixel and the one 6 across each '
                                 'edge it is near, so the tile\'s four corners are never written', [
        (AG, '    const ivec2 corner = ivec2(gl_WorkGroupID.xy) * kGroup - kRadius;\n', ''),
        (AG, TILE_LOOP, STRIPS)]),
    'a04-tile-from-group-corner': ('57', 'the tile starts at the group\'s first pixel, not 6 before it', [
        (AG, 'const ivec2 corner = ivec2(gl_WorkGroupID.xy) * kGroup - kRadius;',
             'const ivec2 corner = ivec2(gl_WorkGroupID.xy) * kGroup;')]),
    'a05-one-entry-each': ('57', 'each invocation fills one entry: the loop steps by the tile\'s size, so entries 256 to 783 '
                           'are never written', [
        (AG, 'i < kTile * kTile; i += kGroup * kGroup)', 'i < kTile * kTile; i += kTile * kTile)')]),
    'a06-divided-by-13': ('57', 'the sum of 169 entries divided by 13, not 169', [
        (AG, 'sum / float((2 * kRadius + 1) * (2 * kRadius + 1));', 'sum / float(2 * kRadius + 1);')]),
    'a07-nearest': ('28', 'the sampler\'s filter nearest, not linear', [
        (A, '.SetFilter(Resources::Filter::Linear)', '.SetFilter(Resources::Filter::Nearest)')]),
    'a08-pixel-corner': ('28', 'the sky sampled at the pixel\'s corner, not its centre: no + 0.5', [
        (AG, 'textureLod(sky, (vec2(q) + 0.5) / vec2(size), 0.0)', 'textureLod(sky, vec2(q) / vec2(size), 0.0)')]),
    'a09-repeat': ('28', 'the sampler\'s address mode left at the builder\'s default, repeat', [
        (A, '                        .SetAddressMode(Resources::AddressMode::ClampToEdge)\n', '')]),
    'a10-implicit-lod': ('28', 'texture(), which chooses its level from derivatives, not textureLod() at level 0', [
        (AG, 'textureLod(sky, (vec2(q) + 0.5) / vec2(size), 0.0)', 'texture(sky, (vec2(q) + 0.5) / vec2(size))')]),
    'a11-sky-left-general': ('26', 'the sky not moved to SHADER_READ_ONLY_OPTIMAL between the passes', [
        (A, SKY_TO_READ, '')]),
    'a12-no-barrier-between-passes': ('26', 'no barrier between the passes: the sky left in GENERAL, and sampled there', [
        (A, SKY_TO_READ, ''),
        (A, '.WriteImage(0, sky_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,',
            '.WriteImage(0, sky_->View(), sampler_->Handle(), VK_IMAGE_LAYOUT_GENERAL,')]),
    'a13-moved-before-the-sky-pass': ('26', 'the move to SHADER_READ_ONLY_OPTIMAL recorded before the sky pass, not after it', [
        (A, SKY_TO_READ, ''),
        (A, '    skyPipeline_->Bind(cb);\n', SKY_TO_READ + '    skyPipeline_->Bind(cb);\n')]),
    'a14-picture-not-transfer-src': ('26', 'the picture blitted from GENERAL, never moved to TRANSFER_SRC_OPTIMAL', [
        (A, '    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,\n'
            '                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);\n', '')]),
    'a15-sky-not-general': ('26', 'the sky never moved to GENERAL before the sky pass writes it', [
        (A, '    Resources::TransitionImage(cb, sky, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, '
            'VK_IMAGE_LAYOUT_GENERAL);\n', '')]),
    'a17-texel-fetch': ('28', 'texelFetch() of the texel under the pixel: one texel read by number, nothing filtered', [
        (AG, 'textureLod(sky, (vec2(q) + 0.5) / vec2(size), 0.0)', 'texelFetch(sky, q * textureSize(sky, 0) / size, 0)')]),
    'b01-bins-not-zeroed': ('57', 'the bins never set to 0: shared memory\'s first values counted in', [
        (BH, '    if (i < 64u)\n        bins[i] = 0u;                               // shared memory starts with whatever it held\n',
             '')]),
    'b02-no-first-barrier': ('57', 'no barrier between zeroing the bins and counting into them', [
        (BH, '    barrier();                                      // every bin is 0 before anyone adds to one\n', '')]),
    'b03-no-second-barrier': ('57', 'no barrier between counting and adding the bins into the buffer', [
        (BH, '    barrier();                                      // every pixel of the group counted before the bins are '
             'read\n', '')]),
    'b04-no-barriers': ('57', 'neither barrier', [
        (BH, '    barrier();                                      // every bin is 0 before anyone adds to one\n', ''),
        (BH, '    barrier();                                      // every pixel of the group counted before the bins are '
             'read\n', '')]),
    'b05-shared-add-not-atomic': ('57', 'the pixel added to its bin with +=, not atomicAdd', [
        (BH, 'atomicAdd(bins[(bytes.r + bytes.g + bytes.b) / 12u], 1u);', 'bins[(bytes.r + bytes.g + bytes.b) / 12u] += 1u;')]),
    'b06-buffer-add-not-atomic': ('57', 'the group\'s bins added into the buffer with +=, not atomicAdd', [
        (BH, 'atomicAdd(counts[i], bins[i]);', 'counts[i] += bins[i];')]),
    'b07-no-atomics': ('57', 'neither add atomic', [
        (BH, 'atomicAdd(bins[(bytes.r + bytes.g + bytes.b) / 12u], 1u);', 'bins[(bytes.r + bytes.g + bytes.b) / 12u] += 1u;'),
        (BH, 'atomicAdd(counts[i], bins[i]);', 'counts[i] += bins[i];')]),
    'b08-return-past-the-edge': ('57', 'an invocation past the area\'s edge returns, after the first barrier and before '
                                 'the second (Lesson 56\'s habit)', [
        (BH, COUNT_IF, '    if (p.x >= area.size.x || p.y >= area.size.y)\n        return;\n')]),
    'b09-input-rate-vertex': ('21', 'the counts\' binding at VK_VERTEX_INPUT_RATE_VERTEX, not INSTANCE', [
        (B, 'AddVertexBinding(0u, sizeof(uint32_t), VK_VERTEX_INPUT_RATE_INSTANCE)',
            'AddVertexBinding(0u, sizeof(uint32_t), VK_VERTEX_INPUT_RATE_VERTEX)')]),
    'b10-culling-left-on': ('21', 'the cull mode left at the builder\'s default, back faces culled', [
        (B, '        .SetCullMode(Pipelines::CullMode::None)\n', '')]),
    'b11-one-instance': ('21', 'one instance drawn, not 64', [
        (B, 'vkCmdDraw(cb, 6u, kBins, 0u, 0u);', 'vkCmdDraw(cb, 6u, 1u, 0u, 0u);')]),
    'b12-viewport-whole-target': ('21', 'the viewport and scissor the whole target (SetViewportAndScissor), not the chart', [
        (B, '    vkCmdSetViewport(cb, 0u, 1u, &chart);\n    vkCmdSetScissor(cb, 0u, 1u, &kChart);\n',
            '    frame.SetViewportAndScissor(cb);\n'),
        (B, '    const VkViewport chart{static_cast<float>(kChart.offset.x), static_cast<float>(kChart.offset.y),\n'
            '                           static_cast<float>(kChart.extent.width), static_cast<float>(kChart.extent.height), '
            '0.f, 1.f};\n', '')]),
    'b13-no-barrier-count-to-bars': ('26', 'no barrier between the count\'s writes and the bars\' vertex input', [
        (B, '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
            '                              VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT, '
            'VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT);\n', '')]),
    'b14-groups-rounded-down': ('54', 'the groups rounded down: the area\'s size divided by 16', [
        (B, 'const Pipelines::DispatchSize groups = Pipelines::DispatchFor({width, height, 1u}, {kGroup, kGroup, 1u});',
            'const Pipelines::DispatchSize groups{width / kGroup, height / kGroup, 1u};')]),
    'b15-no-bounds-check': ('54', 'no bounds check: every invocation counts a pixel', [
        (BH, COUNT_IF, '')]),
    'b16-bounds-of-the-picture': ('54', 'the bounds check against the picture\'s size, not the area\'s', [
        (BH, COUNT_IF, '    if (int(p.x) < imageSize(picture).x && int(p.y) < imageSize(picture).y)\n')]),
    'b17-cpu-skips-a-row': ('54', 'the CPU\'s reference starts at row 1, not row 0', [
        (B, 'for (uint32_t y = 0; y < height; ++y)', 'for (uint32_t y = 1; y < height; ++y)')]),
    'b18-no-fill': ('54', 'the counts not set to 0 before each count: each case adds to the one before', [
        (B, '    vkCmdFillBuffer(cb, counts_->Handle(), 0u, VK_WHOLE_SIZE, 0u);\n', '')]),
    'b20-no-barrier-after-paint': ('26', 'no barrier after the paint: its writes not made visible to later submissions', [
        (B, '        // What the paint wrote, made visible to every later reader of it: the counts, the read-back, every '
            'frame\'s blit.\n'
            '        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
            '                                  VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT);\n', '')]),
    'b21-picture-at-the-corner': ('56', 'the picture blitted to the poster\'s corner, (0, 0), not to (21, 16)', [
        (B, '    blit.dstOffsets[0]  = {kPicture.offset.x, kPicture.offset.y, 0};\n'
            '    blit.dstOffsets[1]  = {kPicture.offset.x + static_cast<int32_t>(kWidth), kPicture.offset.y + '
            'static_cast<int32_t>(kHeight), 1};\n',
            '    blit.dstOffsets[1]  = {static_cast<int32_t>(kWidth), static_cast<int32_t>(kHeight), 1};\n')]),
    'b19-no-barrier-after-fill': ('26', 'no barrier between the fill and the count', [
        (B, '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,\n'
            '                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,\n'
            '                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n',
            '')]),
}


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    finals = {}
    for x in 'ab':
        d = Path(tempfile.mkdtemp()) / x
        subprocess.run([sys.executable, UNMARK, str(ANSWER / x), str(d)], check=True, capture_output=True)
        finals[x] = d
    for name, (topic, words, edits) in VARIANTS.items():
        src = finals[name[0]] / 'Source'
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
    print(f'{len(VARIANTS)} patches in {out}')


if __name__ == '__main__':
    main()
