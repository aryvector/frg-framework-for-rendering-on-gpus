#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in Lesson 68's finished reference apps (answer/a or answer/b,
as after their last step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py

Each patch starts with two lines git apply ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

A = 'Glow.cpp'; AF = 'Shaders/glow.frag'; B = 'Painter.cpp'; BC = 'Shaders/ribbons.comp'
TO_BLIT0 = 'Levels(chain, 0u, 1u, written, kBlitRead)'
NEXT = 'Levels(chain, level, 1u, kBlitWrite, kBlitRead)'
SAMPLED = 'const StageAccess sampled = FrameGraph::StageAccessFor(FrameGraph::Usage::SampledTexture);'
LAST = 'Levels(chain, levels_ - 1u, 1u, kBlitWrite, sampled)'
FIRST_B = 'RecordRange(cb, paint, 0u, kStrokeBytes, kCopyWrite, kComputeRead);'
SECOND_B = 'RecordRange(cb, paint, kVertexOffset, kVertexBytes, kComputeWrite, kVertexRead);'
VARIANTS = {
    # App A, Lesson 68: the barriers of the chain.
    'a01-blit-waits-for-nothing': ('68', 'level 0\'s barrier after the dispatch names no stage and no access before it', [
        (A, TO_BLIT0, 'Levels(chain, 0u, 1u, StageAccess{VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, '
                      'VK_IMAGE_LAYOUT_GENERAL}, kBlitRead)')]),
    'a02-dispatch-write-not-made-available': ('68', 'level 0\'s barrier after the dispatch: its stage, but no access', [
        (A, TO_BLIT0, 'Levels(chain, 0u, 1u, StageAccess{VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_NONE, '
                      'VK_IMAGE_LAYOUT_GENERAL}, kBlitRead)')]),
    'a03-blits-at-copy-stage': ('68', 'the blits\' side of every barrier at COPY, Lesson 66\'s copy rows, not BLIT', [
        (A, 'constexpr StageAccess kBlitRead{VK_PIPELINE_STAGE_2_BLIT_BIT,',
            'constexpr StageAccess kBlitRead{VK_PIPELINE_STAGE_2_COPY_BIT,'),
        (A, 'constexpr StageAccess kBlitWrite{VK_PIPELINE_STAGE_2_BLIT_BIT,',
            'constexpr StageAccess kBlitWrite{VK_PIPELINE_STAGE_2_COPY_BIT,'),
        (A, 'constexpr StageAccess kBlitReadDone{VK_PIPELINE_STAGE_2_BLIT_BIT,',
            'constexpr StageAccess kBlitReadDone{VK_PIPELINE_STAGE_2_COPY_BIT,')]),
    'a04-next-on-every-level': ('68', 'the barrier between two blits on every level, not only the one just written', [
        (A, NEXT, 'Levels(chain, 0u, levels_, kBlitWrite, kBlitRead)')]),
    'a05-next-made-ready-for-a-write': ('68', 'the level just written made ready for a write, not for the next blit\'s read', [
        (A, NEXT, 'Levels(chain, level, 1u, kBlitWrite, StageAccess{VK_PIPELINE_STAGE_2_BLIT_BIT, '
                  'VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL})')]),
    'a06-no-barrier-between-blits': ('68', 'no barrier between one blit and the next', [
        (A, '        // The level just written is the next blit\'s source: that level alone.\n'
            '        if (level + 1u < levels_)\n'
            '        {\n'
            '            const std::array<VkImageMemoryBarrier2, 1> next{Levels(chain, level, 1u, kBlitWrite, kBlitRead)};\n'
            '            Record(cb, next);\n'
            '        }\n', '')]),
    'a07-sampled-at-vertex-shader': ('68', 'the chain made ready for the vertex shader, not the fragment shader', [
        (A, SAMPLED, 'const StageAccess sampled{VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,\n'
                     '                          VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};')]),
    'a08-sampled-at-compute-shader': ('68', 'the chain made ready for a compute shader, not the fragment shader', [
        (A, SAMPLED, 'const StageAccess sampled{VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,\n'
                     '                          VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};')]),
    'a09-last-level-write-not-made-available': ('68', 'the last level\'s barrier to the fragment shader: the blit\'s stage, '
                                                'but no access, as if a blit had only read it', [
        (A, LAST, 'Levels(chain, levels_ - 1u, 1u, StageAccess{VK_PIPELINE_STAGE_2_BLIT_BIT, VK_ACCESS_2_NONE, '
                  'VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL}, sampled)')]),
    'a10-all-commands': ('68', 'every barrier of the chain ALL_COMMANDS on both sides, MEMORY_WRITE before, MEMORY_READ and '
                         'MEMORY_WRITE after', [
        (A, '    b.srcStageMask        = before.stage;\n    b.srcAccessMask       = before.access;\n'
            '    b.dstStageMask        = after.stage;\n    b.dstAccessMask       = after.access;\n',
            '    b.srcStageMask        = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;\n'
            '    b.srcAccessMask       = VK_ACCESS_2_MEMORY_WRITE_BIT;\n'
            '    b.dstStageMask        = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;\n'
            '    b.dstAccessMask       = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;\n')]),
    'a11-storage-view-whole-chain': ('68', 'the storage descriptor the view of the whole chain, not of level 0', [
        (A, '.WriteImage(0, level0_->Handle(), VK_NULL_HANDLE,', '.WriteImage(0, chain_->View(), VK_NULL_HANDLE,')]),
    # App A, Lesson 29: the mip chain.
    'a20-every-level-from-level-0': ('29', 'every level blitted from level 0, not from the level before', [
        (A, 'blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, level - 1u, 0u, 1u};',
            'blit.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0u, 0u, 1u};'),
        (A, 'blit.srcOffsets[1]  = {static_cast<int32_t>(from.width), static_cast<int32_t>(from.height), 1};',
            'blit.srcOffsets[1]  = {static_cast<int32_t>(kSign), static_cast<int32_t>(kSign), 1};')]),
    'a21-blits-nearest': ('29', 'the blits with a nearest filter: each new texel one of the four, not their mean', [
        (A, '&blit, VK_FILTER_LINEAR);', '&blit, VK_FILTER_NEAREST);')]),
    'a22-glow-by-texture': ('29', 'the glow read with texture(): the GPU chooses the level, not the shader', [
        (AF, '    return 0.25 * (textureLod(chain, uv + vec2(-half_texel.x, -half_texel.y), lod).rgb +\n'
             '                   textureLod(chain, uv + vec2(half_texel.x, -half_texel.y), lod).rgb +\n'
             '                   textureLod(chain, uv + vec2(-half_texel.x, half_texel.y), lod).rgb +\n'
             '                   textureLod(chain, uv + vec2(half_texel.x, half_texel.y), lod).rgb);\n',
             '    return 0.25 * (texture(chain, uv + vec2(-half_texel.x, -half_texel.y)).rgb +\n'
             '                   texture(chain, uv + vec2(half_texel.x, -half_texel.y)).rgb +\n'
             '                   texture(chain, uv + vec2(-half_texel.x, half_texel.y)).rgb +\n'
             '                   texture(chain, uv + vec2(half_texel.x, half_texel.y)).rgb);\n')]),
    'a25-every-read-by-texture': ('29', 'every read of the chain with texture(), the sign\'s too: no level chosen by the shader', [
        (AF, '    vec3 light = textureLod(chain, uv, 0.0).rgb;\n', '    vec3 light = texture(chain, uv).rgb;\n'),
        (AF, '    return 0.25 * (textureLod(chain, uv + vec2(-half_texel.x, -half_texel.y), lod).rgb +\n'
             '                   textureLod(chain, uv + vec2(half_texel.x, -half_texel.y), lod).rgb +\n'
             '                   textureLod(chain, uv + vec2(-half_texel.x, half_texel.y), lod).rgb +\n'
             '                   textureLod(chain, uv + vec2(half_texel.x, half_texel.y), lod).rgb);\n',
             '    return 0.25 * (texture(chain, uv + vec2(-half_texel.x, -half_texel.y)).rgb +\n'
             '                   texture(chain, uv + vec2(half_texel.x, -half_texel.y)).rgb +\n'
             '                   texture(chain, uv + vec2(-half_texel.x, half_texel.y)).rgb +\n'
             '                   texture(chain, uv + vec2(half_texel.x, half_texel.y)).rgb);\n')]),
    'a23-levels-from-0': ('29', 'the glow\'s levels counted from 0: levels 0 to widest - 1, not 1 to widest', [
        (AF, 'for (int level = 1; level <= int(glow.widest); ++level)',
             'for (int level = 0; level < int(glow.widest); ++level)')]),
    'a24-half-texel-of-level-0': ('29', 'every level\'s half texel worked out from level 0\'s size', [
        (AF, 'const vec2 half_texel = 0.5 / vec2(textureSize(chain, level));',
             'const vec2 half_texel = 0.5 / vec2(textureSize(chain, 0));')]),
    # App A, Lesson 28: the sampler.
    'a30-sampler-repeats': ('28', 'the sampler left to repeat at the edges, its default', [
        (A, '        .SetAddressMode(Resources::AddressMode::ClampToEdge)\n', '')]),
    'a31-sampler-nearest': ('28', 'the sampler\'s filter nearest, not linear', [
        (A, '.SetFilter(Resources::Filter::Linear)', '.SetFilter(Resources::Filter::Nearest)')]),
    'a32-sampler-lod-0-only': ('28', 'the sampler\'s levels limited to 0 to 0 (SetLodRange)', [
        (A, '        .SetDebugName("chain sampler")\n', '        .SetLodRange(0.f, 0.f)\n        .SetDebugName("chain sampler")\n')]),
    # App B, Lesson 68: the two buffer barriers.
    'b01-no-barrier-copy-compute': ('68', 'no barrier between the copy and the dispatch', [(B, '    ' + FIRST_B + '\n', '')]),
    'b02-copy-waited-at-clear': ('68', 'the copy waited for at the CLEAR stage, not COPY', [
        (B, FIRST_B, 'RecordRange(cb, paint, 0u, kStrokeBytes, Use{VK_PIPELINE_STAGE_2_CLEAR_BIT, '
                     'VK_ACCESS_2_TRANSFER_WRITE_BIT}, kComputeRead);')]),
    'b03-copy-write-not-made-available': ('68', 'the copy\'s stage, but its write not made available: no source access', [
        (B, FIRST_B, 'RecordRange(cb, paint, 0u, kStrokeBytes, Use{VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_NONE}, '
                     'kComputeRead);')]),
    'b04-no-barrier-compute-draw': ('68', 'no barrier between the dispatch and the draw', [(B, '    ' + SECOND_B + '\n', '')]),
    'b05-vertices-for-vertex-shader': ('68', 'the vertices made ready for the vertex shader\'s storage reads, not the '
                                       'vertex input', [
        (B, SECOND_B, 'RecordRange(cb, paint, kVertexOffset, kVertexBytes, kComputeWrite, '
                      'Use{VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT});')]),
    'b06-vertex-input-no-access': ('68', 'the vertex input stage, but no access: the order alone', [
        (B, SECOND_B, 'RecordRange(cb, paint, kVertexOffset, kVertexBytes, kComputeWrite, '
                      'Use{VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT, VK_ACCESS_2_NONE});')]),
    'b07-vertex-barrier-on-strokes': ('68', 'the barrier before the draw on the strokes\' bytes, not the vertices\'', [
        (B, SECOND_B, 'RecordRange(cb, paint, 0u, kStrokeBytes, kComputeWrite, kVertexRead);')]),
    'b08-vertex-barrier-whole-buffer': ('68', 'the barrier before the draw on the whole buffer', [
        (B, SECOND_B, 'RecordRange(cb, paint, 0u, VK_WHOLE_SIZE, kComputeWrite, kVertexRead);')]),
    'b09-vertex-barrier-before-dispatch': ('68', 'the barrier before the draw recorded before the dispatch, not after it', [
        (B, '    vkCmdDispatch(cb, (sections_ + kGroup - 1u) / kGroup, kStrokes, 1u);\n    ' + SECOND_B + '\n',
            '    ' + SECOND_B + '\n    vkCmdDispatch(cb, (sections_ + kGroup - 1u) / kGroup, kStrokes, 1u);\n')]),
    'b10-all-commands': ('68', 'both barriers ALL_COMMANDS on both sides, MEMORY_WRITE before, MEMORY_READ and MEMORY_WRITE '
                         'after', [
        (B, '    b.srcStageMask        = before.stage;\n    b.srcAccessMask       = before.access;\n'
            '    b.dstStageMask        = after.stage;\n    b.dstAccessMask       = after.access;\n',
            '    b.srcStageMask        = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;\n'
            '    b.srcAccessMask       = VK_ACCESS_2_MEMORY_WRITE_BIT;\n'
            '    b.dstStageMask        = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;\n'
            '    b.dstAccessMask       = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;\n')]),
    # App B, Lesson 21: the pipeline builder, its vertex input and the rendering.
    'b20-canvas-loaded': ('21', 'the rendering loads the target, not clears it', [
        (B, 'colour.loadOp           = VK_ATTACHMENT_LOAD_OP_CLEAR;', 'colour.loadOp           = VK_ATTACHMENT_LOAD_OP_LOAD;')]),
    'b21-colour-at-brush-offset': ('21', 'the colour attribute at the brush\'s offset, 8, not 16', [
        (B, 'VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(Vertex, colour))', 'VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(Vertex, brush))')]),
    'b22-stride-16': ('21', 'the vertex binding\'s stride 16 bytes, not the Vertex\'s 32', [
        (B, '.AddVertexBinding(0, sizeof(Vertex))', '.AddVertexBinding(0, 16u)')]),
    'b23-attachment-srgb': ('21', 'the pipeline\'s colour attachment R8G8B8A8_SRGB, not the target\'s format', [
        (B, '.AddColorAttachment(TargetFormat())', '.AddColorAttachment(VK_FORMAT_R8G8B8A8_SRGB)')]),
    # App B, Lesson 22: the strip.
    'b30-triangle-list': ('22', 'the vertices drawn as a triangle list, not a strip', [
        (B, '.SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP)', '.SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)')]),
    'b31-sides-swapped': ('22', 'each cross-section\'s two vertices the other way round: right first, then left', [
        (BC, 'vertices[first]      = Vertex((middle - across * halfWidth) * 2.0 - 1.0, vec2(u, 1.0), stroke.colour);\n'
             '    vertices[first + 1u] = Vertex((middle + across * halfWidth) * 2.0 - 1.0, vec2(u, -1.0), stroke.colour);',
             'vertices[first]      = Vertex((middle + across * halfWidth) * 2.0 - 1.0, vec2(u, -1.0), stroke.colour);\n'
             '    vertices[first + 1u] = Vertex((middle - across * halfWidth) * 2.0 - 1.0, vec2(u, 1.0), stroke.colour);')]),
    'b32-strip-one-vertex-late': ('22', 'each strip started one vertex late, at the first section\'s right vertex', [
        (B, 'vkCmdDraw(cb, perStroke, 1u, stroke * perStroke, 0u);',
            'vkCmdDraw(cb, perStroke - 1u, 1u, stroke * perStroke + 1u, 0u);')]),
    # App B: the painter's order (this app's own rule).
    'b40-order-reversed': ('68b', 'the strokes painted last first', [
        (B, 'const uint32_t stroke = reverse_ ? kStrokes - 1u - k : k;', 'const uint32_t stroke = kStrokes - 1u - k;')]),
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
        topic_words = 'App B\'s own rule' if topic == '68b' else f'Lesson {topic}'
        diff = f'Mistake: {words}\nTopic: {topic_words}\n'
        for f, text in changed.items():
            diff += ''.join(difflib.unified_diff((src / f).read_text().splitlines(True), text.splitlines(True),
                                                 f'a/Source/{f}', f'b/Source/{f}'))
        (out / f'{name}.patch').write_text(diff)
    print(f'{len(VARIANTS)} patches in {out}')


if __name__ == '__main__':
    main()
