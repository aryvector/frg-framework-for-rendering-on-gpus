#!/usr/bin/env python3
"""Writes renders/variants/*.patch: each one mistake made in the finished reference app (answer/a or answer/b, as after
its last step), as a unified diff that appvariants.py applies with `git apply -p1` inside a copy of the app.

    python3 make_variants.py

Each patch starts with lines patch ignores: the mistake in words, the lesson whose topic it gets wrong, and, for a
mistake that only shows in the run that puts a race in on purpose, the option that run is made with ("Run with:").
Every edit must find its text exactly once, or this script stops: a variant that no longer matches the app is not
written."""
import difflib, subprocess, sys, tempfile
from pathlib import Path
from frgpaths import TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
ANSWER = HERE.parent / 'answer'
UNMARK = f'{TOOLS_DIR}/unmark.py'

A = 'LightMeter.cpp'; AM = 'Shaders/meter.comp'
B = 'Lanterns.cpp'; BD = 'Shaders/detector.comp'

BARRIER_A = ('    if (mistake_ != Mistake::Scene)   // the scene\'s writes, before anything reads them\n'
             '        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
             '                                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);\n')
BARRIER_B = ('        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
             '                                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,\n'
             '                                  VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n')
BARRIER_C = ('    if (mistake_ != Mistake::Mean)    // the mean, before the exposure reads it\n'
             '        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,\n'
             '                                  VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);\n')
TREE_BARRIER = ('        if (lane < stride)\n'
                '            part[lane] += part[lane + stride];\n'
                '#ifndef DROP_TREE_BARRIER\n'
                '        barrier();\n'
                '#endif\n')
RESET = ('    if (lane == 0u)\n'
         '        total = 0u;\n'
         '    barrier();\n')

# name: (topic, words, [(file under Source/, old, new), ...], options of the run or '')
VARIANTS = {
    # App A. Lesson 71: putting the race in on purpose.
    'a01-define-misspelt': ('71', '--mistake tree asks for DROP_TREE_BARRIERS, a name the shader never tests', [
        (A, 'defines.push_back({"DROP_TREE_BARRIER", "1"});', 'defines.push_back({"DROP_TREE_BARRIERS", "1"});')],
        '--mistake tree'),
    'a02-test-inverted': ('71', 'the test of --mistake inverted for the scene\'s barrier: left out unless asked for', [
        (A, 'if (mistake_ != Mistake::Scene)', 'if (mistake_ == Mistake::Scene)')], ''),
    # App A. Lesson 68: the barriers between the dispatches, each part wrong.
    'a10-scene-barrier-fragment': ('68', 'the scene\'s barrier waits at FRAGMENT_SHADER, a stage no dispatch runs at', [
        (A, BARRIER_A, BARRIER_A.replace('VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT',
                                         'VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT'))], ''),
    'a11-tiles-barrier-read-only': ('68', 'the tiles\' barrier makes the writes visible to reads only, not to writes', [
        (A, BARRIER_B, BARRIER_B.replace('VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT',
                                         'VK_ACCESS_2_SHADER_STORAGE_READ_BIT'))], ''),
    'a12-mean-barrier-no-source-access': ('68', 'the mean\'s barrier has no source access: the stages wait, no write is made available', [
        (A, BARRIER_C, BARRIER_C.replace('VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,', 'VK_ACCESS_2_NONE,'))], ''),
    'a13-picture-not-transfer-src': ('68', 'the picture blitted from GENERAL: no move to TRANSFER_SRC_OPTIMAL, no barrier', [
        (A, '    Resources::TransitionImage(cb, picture, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL,\n'
            '                               VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);\n', '')], ''),
    'a14-tiles-barrier-all-commands': ('68', 'the tiles\' barrier ALL_COMMANDS and MEMORY_WRITE to ALL_COMMANDS and MEMORY_READ | MEMORY_WRITE', [
        (A, BARRIER_B, '        Sync::RecordMemoryBarrier(cb, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT,\n'
                       '                                  VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,\n'
                       '                                  VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT);\n')], ''),
    # App A. Lesson 58: the tree and its two levels.
    'a20-barrier-inside-if': ('58', 'the tree\'s barrier inside the if: only the invocations that add reach it', [
        (AM, TREE_BARRIER, '        if (lane < stride)\n'
                           '        {\n'
                           '            part[lane] += part[lane + stride];\n'
                           '            barrier();\n'
                           '        }\n')], ''),
    'a21-stride-from-64': ('58', 'the tree starts at stride 64: the upper half of the 256 entries is never added', [
        (AM, 'for (uint stride = 128u;', 'for (uint stride = 64u;')], ''),
    'a22-pixels-not-spread': ('58', 'level 0 reads the 2 x 2 pixels at tile + (i % 16, i / 16), not 2 x that: a quarter of the tile, overlapping', [
        (AM, 'const ivec2 p = tile + ivec2(lane % 16u, lane / 16u) * 2;', 'const ivec2 p = tile + ivec2(lane % 16u, lane / 16u);')], ''),
    'a23-mean-over-tiles': ('58', 'level 1 divides the sum by the 256 tiles, not by the 262144 pixels', [
        (AM, 'mean.logMean = part[0] / (512.0 * 512.0);', 'mean.logMean = part[0] / 256.0;')], ''),
    'a24-groups-255': ('58', 'level 0 dispatched as 255 groups: tile 255 is never summed', [
        (A, 'vkCmdDispatch(cb, kTiles, 1u, 1u);', 'vkCmdDispatch(cb, kTiles - 1u, 1u, 1u);')], ''),
    'a25-no-barrier-after-load': ('58', 'no barrier between putting the values in shared memory and the tree\'s first round', [
        (AM, '    part[lane] = value;\n    barrier();\n', '    part[lane] = value;\n')], ''),
    'a27-tiles-sized-array': ('58', 'the meter declares its tiles as float sum[256], the size of its shared array, not float sum[]', [
        (AM, 'buffer Tiles { float sum[]; } tiles;', 'buffer Tiles { float sum[256]; } tiles;')], ''),
    'a26-no-barrier-at-all': ('58', 'no barrier in the meter at all: neither after the load nor in the tree', [
        (AM, '    part[lane] = value;\n    barrier();\n', '    part[lane] = value;\n'),
        (AM, TREE_BARRIER, '        if (lane < stride)\n            part[lane] += part[lane + stride];\n')], ''),

    # App B. Lesson 71: the detector.
    'b01-own-cell': ('71', 'the detector reads the lane\'s own cell, not its neighbour\'s', [
        (BD, 'const uint other = (lane + 1u) % kLanes;', 'const uint other = lane;')], ''),
    'b01-own-cell-race': ('71', 'the detector reads the lane\'s own cell, run with the subject\'s barrier left out', [
        (BD, 'const uint other = (lane + 1u) % kLanes;', 'const uint other = lane;')], '--mistake subject'),
    'b02-not-stamped': ('71', 'the values not stamped with the trial: each lane publishes its number alone', [
        (BD, 'cell[lane] = lane + trial + offset;', 'cell[lane] = lane + offset;'),
        (BD, 'if (cell[other] != other + trial)', 'if (cell[other] != other)')], ''),
    'b02-not-stamped-race': ('71', 'the values not stamped with the trial, run with the subject\'s barrier left out', [
        (BD, 'cell[lane] = lane + trial + offset;', 'cell[lane] = lane + offset;'),
        (BD, 'if (cell[other] != other + trial)', 'if (cell[other] != other)')], '--mistake subject'),
    'b03-plain-add': ('71', 'the count added to with a plain +=, not atomicAdd', [
        (BD, 'atomicAdd(total, sum);', 'total += sum;')], ''),
    'b04-detector-expects-the-offset': ('71', 'the detector compares with what the subject publishes, offset and all, not with what it should', [
        (BD, 'if (cell[other] != other + trial)', 'if (cell[other] != other + trial + offset)')], ''),
    # App B. Lesson 57: shared memory and the group.
    'b10-cells-not-shared': ('57', 'the cells declared without shared: each invocation has a private array of 64', [
        (BD, 'shared uint cell[64];', 'uint cell[64];')], ''),
    'b11-one-group': ('57', 'one group dispatched, not one a ring', [
        (B, 'vkCmdDispatch(cb, kGroups, 1u, 1u);', 'vkCmdDispatch(cb, 1u, 1u, 1u);')], ''),
    'b12-count-not-reset': ('57', 'the count never set to 0: it starts with whatever shared memory held', [
        (BD, RESET, '    barrier();\n')], ''),
    'b13-reset-barrier-inside-if': ('57', 'the reset\'s barrier inside if (lane == 0u): only lane 0 reaches it', [
        (BD, RESET, '    if (lane == 0u)\n    {\n        total = 0u;\n        barrier();\n    }\n')], ''),
    'b14-group-of-32': ('57', 'a group of 32 lanes, where the ring has 64', [
        (BD, 'layout(local_size_x = 64) in;', 'layout(local_size_x = 32) in;')], ''),
    'b15-no-barrier-at-all': ('57', 'no barrier() in the detector at all: not after the reset, not in the trials, not before the count is read', [
        (BD, RESET, '    if (lane == 0u)\n        total = 0u;\n'),
        (BD, '#ifndef DROP_SUBJECT_BARRIER\n        barrier();                            // the subject\'s barrier\n#endif\n', ''),
        (BD, '#ifndef DROP_DETECTOR_BARRIER\n        barrier();                            // the detector\'s own: no publish before every read of this trial\n#endif\n', ''),
        (BD, '#ifndef DROP_TOTAL_BARRIER\n    barrier();                                // every subgroup\'s add, before lane 0 reads the total\n#endif\n', '')], ''),
    # App B. Lesson 62: the subgroups.
    'b20-every-lane-adds': ('62', 'every lane adds its subgroup\'s sum, not the one subgroupElect chooses', [
        (BD, '    if (subgroupElect())\n        atomicAdd(total, sum);\n', '    atomicAdd(total, sum);\n')], ''),
    'b21-inclusive-add': ('62', 'subgroupInclusiveAdd, the running total, where subgroupAdd is the whole sum', [
        (BD, 'const uint sum = subgroupAdd(wrong);', 'const uint sum = subgroupInclusiveAdd(wrong);')], ''),
    'b22-no-subgroup-add': ('62', 'no subgroupAdd: the chosen lane adds only its own count', [
        (BD, 'const uint sum = subgroupAdd(wrong);', 'const uint sum = wrong;')], ''),
    'b23-subgroups-not-asked': ('62', 'the device never asked whether its compute shaders have subgroup arithmetic', [
        (B, '        {"subgroups", [&] {\n', '        {"subgroups", [&]() -> Result<void> {\n             return Ok();\n')], ''),
    'b30-no-host-barrier': ('26', 'no barrier from the detector\'s writes to the host\'s read of the record', [
        (B, '    Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT);\n',
            '')], ''),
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
    for name, (topic, words, edits, options) in VARIANTS.items():
        src = finals[name[0]] / 'Source'
        changed = {}
        for f, old, new in edits:
            text = changed.get(f, (src / f).read_text())
            if text.count(old) != 1: raise SystemExit(f'{name}: {f}: the text to change is there {text.count(old)} times')
            changed[f] = text.replace(old, new)
        diff = f'Mistake: {words}\nTopic: Lesson {topic}\n' + (f'Run with: {options}\n' if options else '')
        for f, text in changed.items():
            diff += ''.join(difflib.unified_diff((src / f).read_text().splitlines(True), text.splitlines(True),
                                                 f'a/Source/{f}', f'b/Source/{f}'))
        (out / f'{name}.patch').write_text(diff)
    print(f'{len(VARIANTS)} patches in {out}')


if __name__ == '__main__':
    main()
