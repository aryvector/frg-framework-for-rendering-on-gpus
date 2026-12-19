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

A = 'Sparks.cpp'; AH = 'Sparks.hpp'; AS = 'Shaders/sparks.comp'; AV = 'Shaders/sparks.vert'; AF = 'Shaders/sparks.frag'
B = 'Bars.cpp'; BS = 'Shaders/bars.comp'

ELECT = '        base = atomicAdd(written.count, total);                 // one atomic a subgroup: its first place in the list\n'
BROADCAST = '    base = subgroupBroadcastFirst(base);                        // from the elected invocation to all of the subgroup\n'
FILL = '    vkCmdFillBuffer(cb, lists_[written]->Handle(), 0u, VK_WHOLE_SIZE, 0u);\n'
COUNTS = ('    const uvec4 kept = subgroupBallot(keep);\n'
          '    const uint  slot = subgroupBallotExclusiveBitCount(kept);   // kept invocations before this one in the subgroup\n'
          '    const uint  total = subgroupBallotBitCount(kept);           // kept invocations in the subgroup\n')
TO_DRAW = ('    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
           '                              VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);\n')
FILL_TO_STEP = ('    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_CLEAR_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,\n'
                '                              VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,\n'
                '                              VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n')
FRAME_BEFORE = ('    Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT,\n'
                '                              VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
                '                              VK_PIPELINE_STAGE_2_CLEAR_BIT | VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,\n'
                '                              VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_SHADER_STORAGE_READ_BIT);\n')

FIRST_BARRIER = '        barrier();   // every key read and every count written before any key moves\n'
SECOND_BARRIER = '        barrier();   // every key moved before the next pass reads, and every count read before it is written again\n'
SUMS = ('        for (uint k = 0u; k < gl_NumSubgroups; ++k)\n'
        '        {\n'
        '            if (k < gl_SubgroupID) zerosBefore += zeros[k];\n'
        '            allZeros += zeros[k];\n'
        '        }\n')
TO = '        const uint to = zero ? zerosBefore : allZeros + (place - zerosBefore);\n'

# name: (topic, words, [(file under Source/, old, new), ...])
VARIANTS = {
    # App A: the wave-level compaction (64).
    'a01-inclusive-slot': ('64', 'each kept spark\'s place in its subgroup from subgroupBallotInclusiveBitCount: its own bit counted too', [
        (AS, 'subgroupBallotExclusiveBitCount(kept)', 'subgroupBallotInclusiveBitCount(kept)')]),
    'a02-base-not-broadcast': ('64', 'the base not broadcast: only the elected invocation knows where its subgroup\'s run starts, the others use 0', [
        (AS, BROADCAST, '')]),
    'a03-atomic-by-every-invocation': ('64', 'the atomic add made by every invocation, not by the elected one', [
        (AS, '    if (subgroupElect())\n' + ELECT, ELECT.replace('        base', '    base'))]),
    'a04-list-not-emptied': ('64', 'the written list not emptied before the compaction: its count goes on from what it held', [
        (A, FILL, '')]),
    'a05-atomic-per-spark': ('64', 'no ballot: each kept spark takes its own place with an atomic add of 1', [
        (AS, COUNTS + '    uint base = 0u;\n    if (subgroupElect())\n' + ELECT + BROADCAST
             + '    if (keep && base + slot < kCapacity)\n        written.spark[base + slot] = s;\n',
         '    if (keep)\n    {\n        const uint place = atomicAdd(written.count, 1u);\n'
         '        if (place < kCapacity)\n            written.spark[place] = s;\n    }\n')]),
    'a06-bits-of-x-counted': ('64', 'the place and the total counted with bitCount of the mask\'s .x, the other 96 bits left out', [
        (AS, COUNTS,
         '    const uvec4 kept = subgroupBallot(keep);\n'
         '    const uint  slot = bitCount(kept.x & ((1u << gl_SubgroupInvocationID) - 1u));\n'
         '    const uint  total = bitCount(kept.x);\n')]),
    'a07-no-atomic': ('64', 'no atomic: each subgroup writes from the slot of its first invocation, as if every spark were kept', [
        (AS, '    if (subgroupElect())\n' + ELECT + BROADCAST,
         '    base = gl_GlobalInvocationID.x - gl_SubgroupInvocationID;\n')]),
    'a08-dead-kept': ('64', 'every old spark kept: the dead are never left out', [
        (AS, '        keep = s.age < s.life && s.position.y < kFloor;\n', '        keep = true;\n')]),
    # App A: the ring of two lists (37).
    'a09-written-slot-of-this-frame': ('37', 'the list written taken as SlotFor(frame), the slot the frame reads', [
        (A, 'const uint32_t written = ring_.SlotFor(frame.Index() + 1u);', 'const uint32_t written = ring_.SlotFor(frame.Index());')]),
    'a10-ring-of-one': ('37', 'a ring of one slot: both sets read and write list 0', [
        (AH, 'FRG::Presentation::FrameRing                         ring_{2u};', 'FRG::Presentation::FrameRing                         ring_{1u};')]),
    'a11-draw-the-next-frames-set': ('37', 'the draw binds the next frame\'s set, whose binding 1 is the list this frame read', [
        (A, 'vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, draw_->Layout(), 0, 1, &set_[read], 0, nullptr);',
            'vkCmdBindDescriptorSets(cb, VK_PIPELINE_BIND_POINT_GRAPHICS, draw_->Layout(), 0, 1, &set_[written], 0, nullptr);')]),
    'a12-no-barrier-from-frame-before': ('37', 'no barrier between the frame before\'s use of the lists and this frame\'s fill', [
        (A, FRAME_BEFORE, '')]),
    # App A: points (23).
    'a13-point-size-1': ('23', 'the sparks drawn at size 1', [
        (AV, 'const float kSpark   = 5.0;', 'const float kSpark   = 1.0;')]),
    'a14-no-point-size': ('23', 'gl_PointSize never written', [
        (AV, '    gl_PointSize = size;\n', ''),
        (AV, '    gl_PointSize = 1.0;\n', '')]),
    'a15-square-sparks': ('23', 'no discard: every spark a whole square', [
        (AF, '    if (disc != 0u && length(gl_PointCoord - 0.5) > 0.5)\n        discard;\n', '')]),
    'a16-no-large-points': ('23', 'the device made without the largePoints feature', [
        (A, 'features.ComputeOperations().Require(&VkPhysicalDeviceFeatures::largePoints);', 'features.ComputeOperations();')]),
    'a17-triangle-list': ('23', 'the pipeline left at its default topology, a triangle list', [
        (A, '        .SetTopology(VK_PRIMITIVE_TOPOLOGY_POINT_LIST)\n', '')]),
    # App A: barriers inside the frame (26).
    'a18-no-barrier-fill-to-step': ('26', 'no barrier between the fill and the compaction', [
        (A, FILL_TO_STEP, '')]),
    'a19-no-barrier-step-to-draw': ('26', 'no barrier between the compaction\'s writes and the vertex shader\'s reads', [
        (A, TO_DRAW, '')]),

    # App B: the radix sort (64).
    'b01-highest-bit-first': ('64', 'the passes from bit 7 down to bit 0', [
        (BS, 'const bool zero = ((key >> b) & 1u) == 0u;', 'const bool zero = ((key >> (kBits - 1u - b)) & 1u) == 0u;')]),
    'b02-ones-reversed': ('64', 'the ones written in reverse order: the last one first', [
        (BS, TO, '        const uint to = zero ? zerosBefore : 255u - (place - zerosBefore);\n')]),
    'b03-one-pass': ('64', 'one pass only, by bit 0', [
        (BS, 'const uint kBits = 8u;     // the keys are 0 to 255', 'const uint kBits = 1u;     // the keys are 0 to 255')]),
    'b04-ones-from-0': ('64', 'the ones placed from 0, not after the zeros', [
        (BS, TO, '        const uint to = zero ? zerosBefore : place - zerosBefore;\n')]),
    'b05-no-barrier-end-of-pass': ('64', 'no barrier at the end of a pass', [
        (BS, SECOND_BARRIER, '')]),
    'b06-no-barrier-after-counts': ('64', 'no barrier between the counts and the moves', [
        (BS, FIRST_BARRIER, '')]),
    'b19-no-barriers': ('64', 'no barrier at all in a pass', [
        (BS, FIRST_BARRIER, ''), (BS, SECOND_BARRIER, '')]),
    # App B: the ballot and its counts (63).
    'b07-inclusive-count': ('63', 'the zeros before a key from subgroupBallotInclusiveBitCount: its own bit counted too', [
        (BS, 'subgroupBallotExclusiveBitCount(mask)', 'subgroupBallotInclusiveBitCount(mask)')]),
    'b08-own-subgroup-only': ('63', 'the zeros before a key from its own subgroup only, not the subgroups before it', [
        (BS, '            if (k < gl_SubgroupID) zerosBefore += zeros[k];\n', '')]),
    'b09-count-at-invocation-index': ('63', 'each subgroup\'s count written at gl_SubgroupInvocationID, not gl_SubgroupID', [
        (BS, 'zeros[gl_SubgroupID] = subgroupBallotBitCount(mask);', 'zeros[gl_SubgroupInvocationID] = subgroupBallotBitCount(mask);')]),
    'b10-counted-with-add': ('63', 'no ballot: the zeros counted with subgroupExclusiveAdd and subgroupAdd', [
        (BS, '#extension GL_KHR_shader_subgroup_ballot : require\n',
             '#extension GL_KHR_shader_subgroup_ballot : require\n#extension GL_KHR_shader_subgroup_arithmetic : require\n'),
        (BS, '        const uvec4 mask = subgroupBallot(zero);\n'
             '        const uint zerosInSubgroupBefore = subgroupBallotExclusiveBitCount(mask);\n'
             '        if (subgroupElect())\n'
             '            zeros[gl_SubgroupID] = subgroupBallotBitCount(mask);\n',
             '        const uint zerosInSubgroupBefore = subgroupExclusiveAdd(zero ? 1u : 0u);\n'
             '        const uint zerosInSubgroup = subgroupAdd(zero ? 1u : 0u);\n'
             '        if (subgroupElect())\n'
             '            zeros[gl_SubgroupID] = zerosInSubgroup;\n')]),
    'b11-32-subgroups-written-in': ('63', 'the counts of 32 subgroups added, written in, not gl_NumSubgroups', [
        (BS, 'for (uint k = 0u; k < gl_NumSubgroups; ++k)', 'for (uint k = 0u; k < 32u; ++k)')]),
    'b12-place-from-local-index': ('62', 'the place from gl_LocalInvocationIndex, not the place Vulkan promises', [
        (BS, 'const uint place = gl_SubgroupID * gl_SubgroupSize + gl_SubgroupInvocationID;', 'const uint place = gl_LocalInvocationIndex;')]),
    # App B: checking the result (53).
    'b13-reference-not-stable': ('53', 'the reference sorted with std::sort, which need not keep equal keys in order', [
        (B, 'std::stable_sort(order.begin(), order.end(),', 'std::sort(order.begin(), order.end(),')]),
    'b14-checked-before-the-sort': ('53', 'the check made in frame 0, before any sort has run', [
        (B, '    if (frame.Index() == 1u)\n        if (auto checked = Check(); !checked)',
            '    if (frame.Index() == 0u)\n        if (auto checked = Check(); !checked)')]),
    'b15-keys-only-compared': ('53', 'only the keys compared, not the places they came from', [
        (B, '    verdict_ = keysDiffer == 0u && fromsDiffer == 0u ? Verdict::Match : Verdict::Mismatch;',
            '    verdict_ = keysDiffer == 0u ? Verdict::Match : Verdict::Mismatch;')]),
    'b16-no-invalidate': ('53', 'the buffer read without Invalidate', [
        (B, '    if (auto ready = sorted_->Invalidate(); !ready)\n        return ready;\n', '')]),
    'b17-no-host-barrier': ('53', 'no barrier from the shader\'s writes to the host\'s read', [
        (B, '    Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n', '')]),
}

# Two mistakes at once, measured as one run: what a check of the keys alone misses.
PAIRS = {
    'b18-keys-only-and-ones-reversed': ('53', 'b15 and b02 together: the keys compared alone, and the ones in reverse order',
                                        ['b15-keys-only-compared', 'b02-ones-reversed']),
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

    def write(name, topic, words, edits):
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
        (out / f'{name}.patch').write_text(diff, newline='\n')

    for name, (topic, words, edits) in VARIANTS.items():
        write(name, topic, words, edits)
    for name, (topic, words, parts) in PAIRS.items():
        write(name, topic, words, [e for p in parts for e in VARIANTS[p][2]])
    print(f'{len(VARIANTS) + len(PAIRS)} patches in {out}')


if __name__ == '__main__':
    main()
