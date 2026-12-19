#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in the finished reference app (answer/a or answer/b, as after
its last step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python make_variants.py

Each patch starts with two lines patch ignores: the mistake in words, and the lesson whose topic it gets wrong. Every
edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

A = 'Mosaic.cpp'; AH = 'Mosaic.hpp'; AS = 'Shaders/mosaic.comp'
B = 'Ripple.cpp'; BS = 'Shaders/ripple.comp'; BV = 'Shaders/ripple.vert'

COUNT = ('    const uvec3 count = uvec3(subgroupBallotBitCount(subgroupBallot(hit.x)),\n'
         '                              subgroupBallotBitCount(subgroupBallot(hit.y)),\n'
         '                              subgroupBallotBitCount(subgroupBallot(hit.z)));\n')
SUM = ('    uvec3 tile = uvec3(0u);\n    for (uint s = 0u; s < gl_NumSubgroups; ++s)\n        tile += subgroupHits[s];\n')
ELECT = ('    if (subgroupElect())\n        subgroupHits[gl_SubgroupID] = count;\n'
         '    barrier();                                                          // every subgroup\'s count written, then read\n')

# name: (topic, words, [(file under Source/, old, new), ...])
VARIANTS = {
    'a01-exclusive-bit-count': ('63', 'each count from subgroupBallotExclusiveBitCount, the bits below the invocation\'s own', [
        (AS, COUNT, COUNT.replace('subgroupBallotBitCount', 'subgroupBallotExclusiveBitCount'))]),
    'a02-inclusive-bit-count': ('63', 'each count from subgroupBallotInclusiveBitCount, the bits up to the invocation\'s own', [
        (AS, COUNT, COUNT.replace('subgroupBallotBitCount', 'subgroupBallotInclusiveBitCount'))]),
    'a03-add-not-ballot': ('63', 'the hits counted with subgroupAdd, no ballot', [
        (AS, '#extension GL_KHR_shader_subgroup_ballot : require\n',
             '#extension GL_KHR_shader_subgroup_ballot : require\n#extension GL_KHR_shader_subgroup_arithmetic : require\n'),
        (AS, COUNT, '    const uvec3 count = subgroupAdd(uvec3(hit));\n')]),
    'a04-mask-x-only': ('63', 'the bits of the mask\'s first 32 counted with bitCount, the other 96 left out', [
        (AS, COUNT, '    const uvec3 count = uvec3(bitCount(subgroupBallot(hit.x).x), bitCount(subgroupBallot(hit.y).x),\n'
                    '                              bitCount(subgroupBallot(hit.z).x));\n')]),
    'a05-own-subgroup-only': ('57', 'the counts shared and waited for, but each invocation colours its block by its own subgroup\'s count', [
        (AS, SUM, '    const uvec3 tile = count;\n')]),
    'a06-no-barrier': ('57', 'no barrier between writing the subgroups\' counts and adding them up', [
        (AS, '    barrier();                                                          // every subgroup\'s count written, then read\n', '')]),
    'a07-all-64-entries': ('57', 'all 64 entries of the shared array added up, not the gl_NumSubgroups written', [
        (AS, 'for (uint s = 0u; s < gl_NumSubgroups; ++s)', 'for (uint s = 0u; s < 64u; ++s)')]),
    'a08-entry-by-invocation': ('57', 'each subgroup\'s count written at gl_SubgroupInvocationID, not gl_SubgroupID', [
        (AS, 'subgroupHits[gl_SubgroupID] = count;', 'subgroupHits[gl_SubgroupInvocationID] = count;')]),
    'a09-barrier-inside-if': ('57', 'the barrier inside the if (subgroupElect()): one invocation of each subgroup reaches it', [
        (AS, ELECT, '    if (subgroupElect())\n    {\n        subgroupHits[gl_SubgroupID] = count;\n        barrier();\n    }\n')]),
    'a10-circle-not-padded': ('32', 'the C++ Circle without its padding float: 12 bytes, 36 for the three', [
        (AH, '        float     padding;   ///< the shader\'s struct is 12 bytes, aligned to 8: 16 a step\n', '')]),
    'a11-circles-of-frame-0': ('32', 'the circles of frame 0 pushed every frame', [
        (A, 'const Circles circles = CirclesFor(frame.Index());', 'const Circles circles = CirclesFor(0u);')]),
    'a12-push-range-16': ('32', 'the pipeline\'s push-constant range 16 bytes, one circle', [
        (A, '.AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Circles))',
            '.AddPushConstantRange(VK_SHADER_STAGE_COMPUTE_BIT, 0u, 16u)')]),
    'a13-no-push-constants': ('32', 'no vkCmdPushConstants: the circles never pushed', [
        (A, '    vkCmdPushConstants(cb, pipeline_->Layout(), VK_SHADER_STAGE_COMPUTE_BIT, 0u, sizeof(Circles), &circles);\n', '')]),
    'a14-set-layout-not-push': ('32', 'the set layout made without VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR', [
        (A, '                        .AddFlags(VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR)\n', '')]),
    'a15-no-push-extension': ('32', 'the device made without VK_KHR_push_descriptor', [
        (A, 'features.ComputeOperations().RequireExtension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME);', 'features.ComputeOperations();')]),

    'a16-groups-for-8-pixels': ('63', 'the groups counted for 8 x 8 pixels a group, not 16 x 16: 64 x 64 groups', [
        (A, '{kGroup * kBlock, kGroup * kBlock, 1u}', '{kGroup, kGroup, 1u}')]),
    'a17-mosaic-not-general': ('26', 'the mosaic never moved to GENERAL before the dispatch', [
        (A, '    Resources::TransitionImage(cb, mosaic, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);\n', '')]),
    'a18-mosaic-not-transfer-src': ('26', 'the mosaic blitted from GENERAL, never moved to TRANSFER_SRC_OPTIMAL', [
        (A, '    Resources::TransitionImage(cb, mosaic, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,\n'
            '                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);\n', '')]),

    'b01-second-shuffle-of-width': ('63', 'the second exchange shuffles the width, not the pair\'s sum', [
        (BS, 'quad += subgroupShuffleXor(quad, 2u);', 'quad += subgroupShuffleXor(w, 2u);')]),
    'b02-shuffle-by-1-twice': ('63', 'both exchanges by 1: each ring smoothed with its neighbour only', [
        (BS, 'quad += subgroupShuffleXor(quad, 2u);', 'quad += subgroupShuffleXor(quad, 1u);')]),
    'b03-no-shuffle': ('63', 'no shuffles: the smoothed width is the ring\'s own, four times', [
        (BS, '    uint quad = w + subgroupShuffleXor(w, 1u);\n    quad += subgroupShuffleXor(quad, 2u);\n',
             '    uint quad = 4u * w;\n')]),
    'b04-inclusive-sum': ('58', 'the inner radius from the inclusive sum: the ring\'s own width left in', [
        (BS, 'const uvec2 inner = running[i] - width;', 'const uvec2 inner = running[i];')]),
    'b05-no-barrier-after-read': ('58', 'no barrier between a round\'s reads and its writes', [
        (BS, '        barrier();                                     // every read of this round before any write\n', '')]),
    'b06-five-rounds': ('58', 'five rounds, d up to 16: the sums reach 31 rings back, not 63', [
        (BS, 'for (uint d = 1u; d < 64u; d *= 2u)', 'for (uint d = 1u; d < 32u; d *= 2u)')]),
    'b07-no-barriers': ('58', 'no barrier at all in the prefix sum', [
        (BS, '    running[i] = width;\n    barrier();\n', '    running[i] = width;\n'),
        (BS, '        barrier();                                     // every read of this round before any write\n', ''),
        (BS, '        barrier();                                     // every write before the next round reads\n', '')]),
    'b13-no-barrier-before-rounds': ('58', 'no barrier between the first write of the running totals and round 1\'s reads', [
        (BS, '    running[i] = width;\n    barrier();\n', '    running[i] = width;\n')]),
    'b08-ring-from-local-index': ('62', 'the ring from gl_LocalInvocationIndex, not the place Vulkan promises', [
        (BS, 'const uint i = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID;', 'const uint i = gl_LocalInvocationIndex;')]),
    'b09-half-triangle': ('21', 'the triangle\'s corners at -1 and 1: it covers half the target', [
        (BV, 'vec2(-1.0, -1.0), vec2(-1.0, 3.0), vec2(3.0, -1.0)', 'vec2(-1.0, -1.0), vec2(-1.0, 1.0), vec2(1.0, -1.0)')]),
    'b10-clockwise-triangle': ('21', 'the corners in the other order: clockwise on the screen, a back face', [
        (BV, 'vec2(-1.0, -1.0), vec2(-1.0, 3.0), vec2(3.0, -1.0)', 'vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0)')]),
    'b11-attachment-srgb': ('21', 'the pipeline\'s colour attachment R8G8B8A8_SRGB, not the target\'s format', [
        (B, '.AddColorAttachment(TargetFormat())', '.AddColorAttachment(VK_FORMAT_R8G8B8A8_SRGB)')]),
    'b12-no-barrier-dispatch-draw': ('26', 'no barrier between the dispatch\'s writes and the fragment shader\'s reads', [
        (B, '    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
            '                              VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);\n', '')]),
    'b14-binding-compute-only': ('30', 'the set layout\'s binding for the compute stage only, not the fragment stage', [
        (B, 'VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT)', 'VK_SHADER_STAGE_COMPUTE_BIT)')]),
    'b15-no-set-at-graphics': ('30', 'the set not bound at the graphics bind point', [
        (B, '    vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, draw_->Layout(), 0, 1, &set_, 0, nullptr);\n', '')]),
    'b16-store-dont-care': ('45', 'the attachment stored with VK_ATTACHMENT_STORE_OP_DONT_CARE', [
        (B, 'colour.storeOp     = VK_ATTACHMENT_STORE_OP_STORE;', 'colour.storeOp     = VK_ATTACHMENT_STORE_OP_DONT_CARE;')]),
    'b17-target-not-attachment': ('26', 'the target never moved to COLOR_ATTACHMENT_OPTIMAL before the rendering', [
        (B, '    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,\n'
            '                               VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);\n', '')]),
    'b18-target-left-attachment': ('26', 'the target left in COLOR_ATTACHMENT_OPTIMAL, not FinalLayout()', [
        (B, '    Resources::TransitionImage(cb, target, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,\n'
            '                               frame.Target().FinalLayout());\n', '')]),
    'b19-no-viewport': ('21', 'no viewport or scissor set before the draw', [
        (B, '    frame.SetViewportAndScissor(cb);\n', '')]),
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
