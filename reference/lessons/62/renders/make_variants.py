#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in the finished reference app (answer/a or answer/b, as after
its last step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python make_variants.py

Each patch starts with two lines git apply ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

# name: (topic, words, [(file under Source/, old, new), ...]). The first letter is the app.
A = 'Sparkle.cpp'; AS = 'Shaders/sparkle.comp'; B = 'Heatmap.cpp'; BS = 'Shaders/occupancy.comp'; BF = 'Shaders/heat.frag'
SECOND_LEVEL = ('    float brightest = 0.0;\n    for (uint s = 0u; s < gl_NumSubgroups; ++s)\n'
                '        brightest = max(brightest, maxima[s]);\n')
DECODED = '        ramp_.stops[i] = Linear(kRamp[i]);'
AS_BYTES = '        ramp_.stops[i] = Common::Colour::FromHex(kRamp[i]).AsVec4();'
TWIN = 'case VK_FORMAT_R8G8B8A8_UNORM: return VK_FORMAT_R8G8B8A8_SRGB;'
TWIN_UNORM = 'case VK_FORMAT_R8G8B8A8_UNORM: return VK_FORMAT_R8G8B8A8_UNORM;'
CLEAR = 'const glm::vec4 background = Linear(kBackground);'
CLEAR_BYTES = 'const glm::vec4 background = Common::Colour::FromHex(kBackground).AsVec4();'
VARIANTS = {
    'a01-one-subgroup': ('62', 'no second level: each lane takes its own subgroup\'s brightest for the tile\'s', [
        (AS, SECOND_LEVEL, '    float brightest = subgroupBrightest;\n')]),
    'a02-counted-as-32-wide': ('62', 'the subgroups counted as if 32 wide: 64 / 32 maxima read, not gl_NumSubgroups', [
        (AS, 's < gl_NumSubgroups;', 's < 64u / 32u;')]),
    'a03-max-inside-elect': ('62', 'subgroupMax called inside if (subgroupElect()), where one lane is active', [
        (AS, '    const float subgroupBrightest = subgroupMax(b);\n    if (subgroupElect())\n'
             '        maxima[gl_SubgroupID] = subgroupBrightest;\n',
             '    const float subgroupBrightest = b;\n    if (subgroupElect())\n'
             '        maxima[gl_SubgroupID] = subgroupMax(b);\n')]),
    'a04-vote-all': ('62', 'the vote asks subgroupAll, not subgroupAny', [
        (AS, 'subgroupAny(isBrightest)', 'subgroupAll(isBrightest)')]),
    'a05-compared-with-own-subgroup': ('62', 'each lane compared with its subgroup\'s brightest, not the tile\'s', [
        (AS, 'const bool isBrightest = b == brightest;', 'const bool isBrightest = b == subgroupBrightest;')]),
    'a06-no-elect': ('62', 'every lane of a subgroup writes the subgroup\'s brightest', [
        (AS, '    if (subgroupElect())\n        maxima', '    maxima')]),
    'a07-no-barrier': ('62', 'no barrier between the maxima written and the maxima read', [
        (AS, '        maxima[gl_SubgroupID] = subgroupBrightest;\n    barrier();\n',
             '        maxima[gl_SubgroupID] = subgroupBrightest;\n')]),
    'a08-place-from-local-index': ('62', 'the lane\'s place from gl_LocalInvocationIndex, not the subgroup built-ins', [
        (AS, 'const uint place = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID;',
             'const uint place = gl_LocalInvocationIndex;')]),
    'a09-vote-inside-if': ('62', 'the vote taken inside if (isBrightest), which only the brightest star\'s lane reaches', [
        (AS, '    const bool holdsIt = subgroupAny(isBrightest);',
             '    bool holdsIt = false;\n    if (isBrightest)\n        holdsIt = subgroupAny(true);')]),
    'a10-eight-written-in': ('62', 'the number of subgroups written in as 8, this GPU\'s, not gl_NumSubgroups', [
        (AS, 's < gl_NumSubgroups;', 's < 8u;')]),
    'a11-no-subgroup-max': ('62', 'no subgroupMax: each subgroup\'s elected lane writes its own brightness as the subgroup\'s', [
        (AS, 'const float subgroupBrightest = subgroupMax(b);', 'const float subgroupBrightest = b;')]),
    'a12-no-barrier-at-all': ('62', 'no barrier() anywhere: neither after the maxima nor in the tree', [
        (AS, '        maxima[gl_SubgroupID] = subgroupBrightest;\n    barrier();\n',
             '        maxima[gl_SubgroupID] = subgroupBrightest;\n'),
        (AS, '    tree[place] = b;\n    barrier();\n', '    tree[place] = b;\n'),
        (AS, '            tree[place] = max(tree[place], tree[place + stride]);\n        barrier();\n',
             '            tree[place] = max(tree[place], tree[place + stride]);\n')]),
    'r01-no-barrier-in-tree': ('58', 'the tree without its barrier at the end of each round', [
        (AS, '            tree[place] = max(tree[place], tree[place + stride]);\n        barrier();\n',
             '            tree[place] = max(tree[place], tree[place + stride]);\n')]),
    'r02-tree-from-16': ('58', 'the tree\'s first stride 16, not 32: half the lanes never compared', [
        (AS, 'uint stride = 32u;', 'uint stride = 16u;')]),
    'r03-tree-adds': ('58', 'the tree adds, Lesson 58\'s sum, where it should take the larger', [
        (AS, 'tree[place] = max(tree[place], tree[place + stride]);', 'tree[place] = tree[place] + tree[place + stride];')]),
    'r04-barrier-inside-if': ('58', 'the tree\'s barrier inside the if, reached only by the lanes below the stride', [
        (AS, '        if (place < stride)\n            tree[place] = max(tree[place], tree[place + stride]);\n'
             '        barrier();\n',
             '        if (place < stride)\n        {\n            tree[place] = max(tree[place], tree[place + stride]);\n'
             '            barrier();\n        }\n')]),
    'd01-sizes-not-chained': ('06', 'VkPhysicalDeviceSubgroupSizeControlProperties left out of the pNext chain', [
        (A, 'LinkExtensionStructs({&subgroups, &sizes})', 'LinkExtensionStructs({&subgroups})')]),
    'd02-subgroups-not-chained': ('06', 'VkPhysicalDeviceSubgroupProperties left out of the pNext chain', [
        (A, 'LinkExtensionStructs({&subgroups, &sizes})', 'LinkExtensionStructs({&sizes})')]),
    'd03-operations-equal': ('06', 'the operations compared with ==, not Contains', [
        (A, '!Devices::SubgroupOps::FromMask(subgroups.supportedOperations).Contains(needed)',
            '!(Devices::SubgroupOps::FromMask(subgroups.supportedOperations) == needed)')]),

    'b01-inclusive-add': ('62', 'subgroupInclusiveAdd, not subgroupAdd: the elected lane adds only its running total', [
        (BS, 'subgroupAdd(full)', 'subgroupInclusiveAdd(full)')]),
    'b02-no-fill': ('62', 'the counts never set to 0: frame 2 adds to frame 1\'s', [
        (B, '    vkCmdFillBuffer(cb, counts_->Handle(), 0, VK_WHOLE_SIZE, 0u);\n', '')]),
    'b03-no-elect': ('62', 'every lane adds its subgroup\'s sum to the tile', [
        (BS, '    if (subgroupElect())\n    {', '    {')]),
    'b04-not-atomic': ('62', 'the sum added with +=, not atomicAdd', [
        (BS, 'atomicAdd(counts.count[tile], sum);', 'counts.count[tile] += sum;')]),
    'b05-no-subgroup-add': ('62', 'no subgroupAdd: each subgroup\'s elected lane adds its own cell only', [
        (BS, 'const uint sum = subgroupAdd(full);', 'const uint sum = full;')]),
    'b06-no-fill-barrier': ('26', 'no barrier between the fill and the dispatch that adds to the counts', [
        (B, '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,\n'
            '                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,\n'
            '                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n', '')]),
    'b07-no-count-barrier': ('26', 'no barrier between the counting dispatch and the draw that reads the counts', [
        (B, '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
            '                              VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);\n', '')]),
    'm01-one-sample': ('45', 'one sample a pixel: drawn straight into the resolved image, no resolve', [
        (B, 'Rasterizer::MakeResolvingColorAttachment(samplesImage_->View(), resolved_->View(), clear);',
            'VkRenderingAttachmentInfo{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO, nullptr, resolved_->View(),\n'
            '                                  VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_RESOLVE_MODE_NONE, VK_NULL_HANDLE,\n'
            '                                  VK_IMAGE_LAYOUT_UNDEFINED, VK_ATTACHMENT_LOAD_OP_CLEAR,\n'
            '                                  VK_ATTACHMENT_STORE_OP_STORE, {.color = clear}};'),
        (B, '        .SetSampleCount(samples_)', '        .SetSampleCount(VK_SAMPLE_COUNT_1_BIT)')]),
    'm02-pipeline-one-sample': ('45', 'the pipeline made for one sample, the image of 4', [
        (B, '        .SetSampleCount(samples_)', '        .SetSampleCount(VK_SAMPLE_COUNT_1_BIT)')]),
    'm03-resolve-sample-zero': ('45', 'resolved with SAMPLE_ZERO, not AVERAGE', [
        (B, 'resolved_->View(), clear);', 'resolved_->View(), clear, VK_RESOLVE_MODE_SAMPLE_ZERO_BIT);')]),
    'm04-default-culling': ('21', 'the builder\'s default culling left on: back faces culled', [
        (B, '        .SetCullMode(Pipelines::CullMode::None)\n', '')]),
    'm05-copied-from-attachment-layout': ('26', 'the resolved image copied while still in COLOR_ATTACHMENT_OPTIMAL', [
        (B, '    Resources::TransitionImage(cb, resolved, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,\n'
            '                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);\n', '')]),
    'm06-images-left-undefined': ('26', 'the two images never moved to COLOR_ATTACHMENT_OPTIMAL before the rendering', [
        (B, '    Resources::TransitionImage(cb, samples, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,\n'
            '                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);\n'
            '    Resources::TransitionImage(cb, resolved, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,\n'
            '                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);\n', '')]),
    'g01-stops-not-decoded': ('46', 'the stops given as their stored sRGB values, not decoded to light', [
        (B, DECODED, AS_BYTES)]),
    'g02-unorm-attachment': ('46', 'the images UNORM, not _SRGB: the light is stored without the curve', [
        (B, TWIN, TWIN_UNORM)]),
    'g03-as-stored-numbers': ('46', 'nothing decoded and nothing encoded: the stops, the clear and the images as stored numbers', [
        (B, DECODED, AS_BYTES), (B, TWIN, TWIN_UNORM), (B, CLEAR, CLEAR_BYTES)]),
    'g04-clear-not-decoded': ('46', 'the background\'s clear value given as stored sRGB values, not decoded', [
        (B, CLEAR, CLEAR_BYTES)]),
    'g05-encoded-by-the-shader': ('46', 'the images UNORM and the shader encoding: the resolve then averages stored numbers', [
        (B, TWIN, TWIN_UNORM),
        (BF, '    colour = vec4(mix(ramp.stops[i].rgb, ramp.stops[i + 1].rgb, x - float(i)), 1.0);\n',
             '    const vec3 light = mix(ramp.stops[i].rgb, ramp.stops[i + 1].rgb, x - float(i));\n'
             '    colour = vec4(mix(1.055 * pow(light, vec3(1.0 / 2.4)) - 0.055, light * 12.92,\n'
             '                      lessThanEqual(light, vec3(0.0031308))), 1.0);\n'),
        (B, CLEAR, CLEAR_BYTES)]),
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
        app = {'a': 'a', 'r': 'a', 'd': 'a'}.get(name[0], 'b')
        src = finals[app] / 'Source'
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
