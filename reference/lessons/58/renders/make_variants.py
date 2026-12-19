#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in the finished reference app (answer/a or answer/b, as after
its last step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python make_variants.py

Each patch starts with two lines patch ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written.
(The model: Lesson 56's renders/make_variants.py.)"""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

# name: (topic, words, [(file under Source/, old, new), ...])
A = 'Starfinder.cpp'; AS = 'Shaders/brightest.comp'; AP = 'Shaders/sky.comp'
B = 'Ribbons.cpp'; BS = 'Shaders/ribbons.comp'; BV = 'Shaders/ribbons.vert'
VARIANTS = {
    # App A: the brightest star.
    'a01-groups-rounded-down': ('55', 'the group count rounded down: 30 x 30 groups of 16, not 31 x 31', [
        (A, 'groups_ = Pipelines::DispatchFor({kSky, kSky, 1u}, {kGroup, kGroup, 1u});',
            'groups_ = {kSky / kGroup, kSky / kGroup, 1u};')]),
    'a02-no-barrier-in-the-tree': ('58', 'no barrier at the end of each step of the tree (the one before the loop kept)', [
        (AS, '            best[lane] = max(best[lane], best[lane + stride]);\n        barrier();\n',
             '            best[lane] = max(best[lane], best[lane + stride]);\n')]),
    'a03-barrier-inside-the-if': ('58', 'the tree\'s barrier inside the if, reached only by the invocations that compare', [
        (AS, '        if (lane < stride)\n            best[lane] = max(best[lane], best[lane + stride]);\n        barrier();\n',
             '        if (lane < stride)\n        {\n            best[lane] = max(best[lane], best[lane + stride]);\n'
             '            barrier();\n        }\n')]),
    'a04-edge-returns-early': ('58', 'an invocation past the sky\'s edge returns at once, before the barriers', [
        (AS, '    uint key = 0u;\n    if (p.x < kWidth && p.y < kHeight)\n    {\n',
             '    if (p.x >= kWidth || p.y >= kHeight)\n        return;\n    uint key = 0u;\n    {\n')]),
    'a05-edge-brings-all-ones': ('58', 'an invocation past the edge brings 0xFFFFFFFF, not 0, the key no max is moved by', [
        (AS, '    uint key = 0u;\n', '    uint key = 0xFFFFFFFFu;\n')]),
    'a06-store-not-atomic': ('58', 'each group stores its best into the result, not atomicMax', [
        (AS, '        atomicMax(result.key, best[0]);', '        result.key = best[0];')]),
    'a07-key-without-index': ('58', 'the key is the brightness alone, without the pixel\'s index', [
        (AS, '        key = (sky.brightness[index] << 18) | index;', '        key = sky.brightness[index];')]),
    'a08-index-above': ('58', 'the key with the index above and the brightness below', [
        (AS, '        key = (sky.brightness[index] << 18) | index;', '        key = (index << 14) | sky.brightness[index];')]),
    'a09-result-not-cleared': ('58', 'the result never cleared: no vkCmdFillBuffer, and so no barrier after it', [
        (A, '    vkCmdFillBuffer(cb, result_->Handle(), 0u, sizeof(uint32_t), 0u);\n'
            '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,\n'
            '                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,\n'
            '                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n', '')]),
    'a10-no-barrier-after-fill': ('26', 'no barrier between the clear of the result and the reduction\'s atomics', [
        (A, '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,\n'
            '                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,\n'
            '                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n', '')]),
    'a11-no-barrier-before-paint': ('26', 'no barrier between the reduction\'s writes and the paint shader\'s read', [
        (A, '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
            '                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);\n', '')]),
    'a12-no-barriers': ('58', 'no barrier() anywhere in the reduction\'s shader', [
        (AS, '    best[lane] = key;\n    barrier();\n', '    best[lane] = key;\n'),
        (AS, '            best[lane] = max(best[lane], best[lane + stride]);\n        barrier();\n',
             '            best[lane] = max(best[lane], best[lane + stride]);\n')]),
    'a16-tree-from-64': ('58', 'the tree\'s first stride 64, not 128: half of each group\'s keys never compared', [
        (AS, 'for (uint stride = 128u; stride > 0u; stride >>= 1u)', 'for (uint stride = 64u; stride > 0u; stride >>= 1u)')]),
    'a13-cpu-index-transposed': ('53', 'the CPU\'s key with the index x * 484 + y, rows and columns swapped', [
        (A, '    for (uint32_t i = 0; i < sky_.size(); ++i)\n        expected_ = std::max(expected_, Key(sky_[i], i));\n',
            '    for (uint32_t i = 0; i < sky_.size(); ++i)\n'
            '        expected_ = std::max(expected_, Key(sky_[i], (i % kSky) * kSky + i / kSky));\n')]),
    'a14-checked-too-early': ('53', 'the result read in frame 0, before any reduction has run, and never again', [
        (A, '    if (frame.Index() >= 1u)\n', '    if (frame.Index() == 0u)\n')]),
    'a15-no-host-read-barrier': ('26', 'no barrier from the reduction\'s writes to the host\'s read', [
        (A, '    Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n',
            '')]),

    'a17-target-not-transfer-dst': ('26', 'the target cleared without being moved to TRANSFER_DST_OPTIMAL first', [
        (A, '    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,\n'
            '                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);\n', '')]),
    'a18-target-left-transfer-dst': ('26', 'the target left in TRANSFER_DST_OPTIMAL, not FinalLayout()', [
        (A, '    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,\n'
            '                               frame.Target().FinalLayout());\n', '')]),
    'a19-result-no-transfer-dst': ('15', 'the result made without TRANSFER_DST usage, and cleared with vkCmdFillBuffer', [
        (A, 'VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, "result")',
            'VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "result")')]),
    'a20-picture-no-storage': ('26', 'the picture made without STORAGE usage', [
        (A, '.AddUsage(VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)', '.AddUsage(VK_IMAGE_USAGE_TRANSFER_SRC_BIT)')]),
    'a21-no-barrier-clear-blit': ('26', 'no barrier between the clear of the target and the blit', [
        (A, '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_BLIT_BIT,\n'
            '                              VK_ACCESS_2_TRANSFER_WRITE_BIT);\n', '')]),
    'a22-picture-not-general': ('26', 'the picture never moved to GENERAL before the paint', [
        (A, '    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);\n', '')]),
    # App B: ribbons of running totals.
    'b01-lower-edge-inclusive': ('58', 'each band\'s lower edge at the running total with its own height in it (inclusive)', [
        (BS, 'Place(column, before + upToHere - height)', 'Place(column, before + upToHere)')]),
    'b02-own-subgroup-counted': ('58', 'the subgroups before this one counted up to and with its own', [
        (BS, 'for (uint s = 0u; s < gl_SubgroupID; ++s)', 'for (uint s = 0u; s <= gl_SubgroupID; ++s)')]),
    'b03-no-barrier-after-totals': ('58', 'no barrier between the subgroups\' totals written and read', [
        (BS, '        subgroupTotal[gl_SubgroupID] = total;\n    barrier();\n', '        subgroupTotal[gl_SubgroupID] = total;\n')]),
    'b04-top-not-written': ('58', 'the top edge of each column, the 65th vertex, never written', [
        (BS, '    if (band == kBands - 1u)\n        vertices.position[column * kEdges + kBands] = Place(column, before + upToHere);'
             '   // the top: all 64\n', '')]),
    'b05-subgroups-not-added': ('19', 'no totals across subgroups: each subgroup stacks from the baseline', [
        (BS, '    for (uint s = 0u; s < gl_SubgroupID; ++s)\n        before += subgroupTotal[s];\n', '')]),
    'b06-total-inside-elect': ('19', 'the subgroup\'s total taken with subgroupAdd inside the subgroupElect() branch', [
        (BS, '    const uint total = subgroupAdd(height);\n    if (subgroupElect())\n        subgroupTotal[gl_SubgroupID] = total;\n',
             '    if (subgroupElect())\n        subgroupTotal[gl_SubgroupID] = subgroupAdd(height);\n')]),
    'b07-numbered-by-local-index': ('19', 'the band numbered by gl_LocalInvocationIndex, not by its subgroup', [
        (BS, 'const uint band = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID;',
             'const uint band = gl_LocalInvocationIndex;')]),
    'b08-subgroup-size-written-in': ('19', 'the subgroup\'s size written in as 32, not read from gl_SubgroupSize', [
        (BS, 'const uint band = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID;',
             'const uint band = gl_SubgroupID * 32u + gl_SubgroupInvocationID;')]),
    'b09-upper-edge-first': ('22', 'the first triangle of each quad starts on the band\'s upper edge', [
        (B, 'indices_.insert(indices_.end(), {b0, b1, t0, b1, t1, t0});', 'indices_.insert(indices_.end(), {t0, b0, b1, b1, t1, t0});')]),
    'b10-colour-not-flat': ('22', 'the colour interpolated across each triangle, not flat', [
        (BV, 'layout(location = 0) flat out vec3 colour;', 'layout(location = 0) out vec3 colour;'),
        ('Shaders/ribbons.frag', 'layout(location = 0) flat in vec3 colour;', 'layout(location = 0) in vec3 colour;')]),
    'b11-index-type-uint32': ('22', 'the 16-bit indices bound as VK_INDEX_TYPE_UINT32', [
        (B, 'indexBuffer_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT16);', 'indexBuffer_->BindAsIndexBuffer(cb, VK_INDEX_TYPE_UINT32);')]),
    'b12-triangle-strip': ('22', 'the topology a triangle strip, the indices still a list', [
        (B, '.SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST)', '.SetTopology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP)')]),
    'b13-no-barrier-before-draw': ('26', 'no barrier between the scan\'s writes and the draw\'s vertex reads', [
        (B, '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
            '                              VK_PIPELINE_STAGE_2_VERTEX_ATTRIBUTE_INPUT_BIT, VK_ACCESS_2_VERTEX_ATTRIBUTE_READ_BIT);\n', '')]),
    'b14-back-faces-culled': ('22', 'the builder\'s default culling left on: back faces culled', [
        (B, '        .SetCullMode(Pipelines::CullMode::None)\n', '')]),
    'b15-no-subgroup-operations': ('19', 'no subgroup operation: the subgroup\'s running total and total by loops over the heights', [
        (BS, '    const uint upToHere = subgroupInclusiveAdd(height);\n    const uint total = subgroupAdd(height);\n',
             '    const uint first = column * kBands + gl_SubgroupID * gl_SubgroupSize;\n'
             '    uint upToHere = 0u, total = 0u;\n'
             '    for (uint j = 0u; j < gl_SubgroupSize; ++j)\n'
             '    {\n'
             '        total += heights.height[first + j];\n'
             '        if (j <= gl_SubgroupInvocationID)\n'
             '            upToHere += heights.height[first + j];\n'
             '    }\n')]),
    'b16-vertices-no-vertex-usage': ('21', 'the vertex buffer made without VERTEX_BUFFER usage', [
        (B, 'VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, "vertices")',
            'VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "vertices")')]),
    'b17-indices-no-index-usage': ('21', 'the index buffer made with STORAGE usage, not INDEX_BUFFER', [
        (B, 'VK_BUFFER_USAGE_INDEX_BUFFER_BIT, "indices")', 'VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, "indices")')]),
    'b18-target-not-attachment': ('26', 'the target never moved to COLOR_ATTACHMENT_OPTIMAL before the rendering', [
        (B, '    Resources::TransitionImage(cb, target.Image(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,\n'
            '                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);\n', '')]),
    'b19-target-left-attachment': ('26', 'the target left in COLOR_ATTACHMENT_OPTIMAL, not FinalLayout()', [
        (B, '    Resources::TransitionImage(cb, target.Image(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,\n'
            '                               target.FinalLayout());\n', '')]),
    'b20-no-viewport-scissor': ('21', 'no viewport and scissor set before the draw', [
        (B, '    frame.SetViewportAndScissor(cb);\n', '')]),
    'b21-store-op-dont-care': ('21', 'the rendering\'s store op DONT_CARE, not STORE', [
        (B, 'colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;', 'colour.storeOp     = VK_ATTACHMENT_STORE_OP_DONT_CARE;')]),
    'b22-one-column-short': ('56', 'the scan dispatched as 120 groups, one column short', [
        (B, 'vkCmdDispatch(cb, kColumns, 1u, 1u);', 'vkCmdDispatch(cb, kColumns - 1u, 1u, 1u);')]),
}


def finals():
    out = {}
    for x in 'ab':
        d = Path(tempfile.mkdtemp()) / x
        subprocess.run([sys.executable, UNMARK, str(ANSWER / x), str(d)], check=True, capture_output=True)
        out[x] = d
    return out


def main():
    out = HERE / 'variants'
    out.mkdir(exist_ok=True)
    for old in out.glob('*.patch'): old.unlink()
    final = finals()
    for name, (topic, words, edits) in VARIANTS.items():
        src = final[name[0]] / 'Source'
        changed = {}
        for f, old, new in edits:
            text = changed.get(f, (src / f).read_text())
            if text.count(old) != 1: raise SystemExit(f'{name}: {f}: the text to change is there {text.count(old)} times')
            changed[f] = text.replace(old, new)
        diff = f'Mistake: {words}\nTopic: Lesson {topic}\n'
        for f, text in changed.items():
            diff += ''.join(difflib.unified_diff((src / f).read_text().splitlines(True), text.splitlines(True),
                                                 f'a/Source/{f}', f'b/Source/{f}'))
        (out / f'{name}.patch').write_text(diff, newline='\n')   # \n, not \r\n, on Windows too

    print(f'{len(VARIANTS)} patches in {out}')


if __name__ == '__main__':
    main()
