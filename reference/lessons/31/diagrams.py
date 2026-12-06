"""Lesson 31's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED = '#2D3748', '#718096', '#C53030'


def route():
    s = Svg(760, 92, 'l31-route')
    s.box(10, 22, 200, 50, ['Steps 1 to 8', 'writes, measured'], 'purple', 11, bold_first=True)
    s.arrow(211, 47, 223, 47)
    s.box(224, 22, 100, 50, ['Step 9', 'one file'], 'grey', 11, bold_first=True)
    s.arrow(325, 47, 337, 47)
    s.box(338, 22, 140, 50, ['Step 10', 'the check'], 'blue', 11, bold_first=True)
    s.arrow(479, 47, 491, 47)
    s.box(492, 22, 160, 50, ['Steps 11 to 13', 'the writer'], 'blue', 11, bold_first=True)
    s.arrow(653, 47, 665, 47)
    s.box(666, 22, 84, 50, ['Step 14', 'the tests'], 'green', 11, bold_first=True)
    return s.html()


def write():
    """One VkWriteDescriptorSet, and where each of its fields lands."""
    s = Svg(760, 262, 'l31-write')
    s.text(20, 22, 'one VkWriteDescriptorSet: which set, which binding, from which element, how many, and what', 13, INK, bold=True)
    s.box(20, 40, 300, 196, ['VkWriteDescriptorSet', 'dstSet', 'dstBinding = 1', 'dstArrayElement = 2', 'descriptorCount = 2',
                             'descriptorType = SAMPLED_IMAGE', 'pImageInfo: two image infos'], 'grey', 12, bold_first=True)
    s.text(400, 52, 'the set (dstSet)', 12, INK, bold=True)
    s.box(400, 62, 340, 36, ['binding 0: a uniform buffer, 1 element'], 'blue', 12)
    s.box(400, 108, 340, 74, ['binding 1: sampled images, 4 elements', '', ''], 'blue', 12)
    for k in range(4):
        x = 412 + k * 82
        col = 'amber' if k in (2, 3) else 'grey'
        s.box(x, 140, 72, 32, [f'element {k}'], col, 11)
    s.path('M 321 160 L 360 160 L 360 192 L 612 192 L 612 174')   # under the binding, up into element 2, where the write starts
    s.text(400, 214, 'Elements 2 and 3 of binding 1 take the two', 12, INK)
    s.text(400, 232, 'image infos, in order; elements 0 and 1, and', 12, INK)
    s.text(400, 250, 'binding 0, keep what they had.', 12, INK)
    return s.html()


def carry():
    """A write that runs past its binding goes on into the next one."""
    s = Svg(760, 118, 'l31-carry')
    s.text(20, 22, 'one write of two descriptors at binding 0, where binding 0 holds one', 13, INK, bold=True)
    s.box(20, 44, 220, 60, ['the write', 'dstBinding 0, 2 descriptors'], 'grey', 12, bold_first=True)
    s.box(300, 44, 200, 60, ['binding 0, element 0', 'the first descriptor'], 'green', 12, bold_first=True)
    s.box(540, 44, 200, 60, ['binding 1, element 0', 'the second'], 'green', 12, bold_first=True)
    s.arrow(241, 74, 298, 74)
    s.arrow(501, 74, 538, 74)
    return s.html()


def when():
    """When a set may be written, against the command buffer that uses it."""
    s = Svg(760, 268, 'l31-when')
    s.text(20, 22, 'writing a set, against a command buffer that binds it', 13, INK, bold=True)
    xs = [20, 210, 400, 590]
    labels = [['written', 'before recording'], ['recorded', 'bound in commands'], ['submitted', 'pending on the GPU'],
              ['finished', 'after its fence']]
    cols = ['green', 'amber', 'red', 'green']
    for x, lab, col in zip(xs, labels, cols):
        s.box(x, 40, 150, 56, lab, col, 12, bold_first=True)
    for x in xs[:3]:
        s.arrow(x + 151, 68, x + 188, 68)
    s.text(20, 126, 'Written while recorded: the command buffer becomes invalid, and its submission is', 12, INK)
    s.text(20, 144, 'reported (VUID-vkQueueSubmit-pCommandBuffers-00070). Write first, then record.', 12, INK)
    s.text(20, 172, 'Written while pending: VUID-vkUpdateDescriptorSets-None-03047. The GPU may be reading it.', 12, INK)
    s.text(20, 200, 'After the fence: the set may be written again, and a command buffer recorded with it again.', 12, INK)
    s.text(20, 228, 'Binding flags (Lesson 42): UPDATE_AFTER_BIND allows a write between the bind and the submit;', 12, SOFT)
    s.text(20, 246, 'UPDATE_UNUSED_WHILE_PENDING, after the bind and while pending, of descriptors the commands do not use.', 12, SOFT)
    return s.html()


def writer():
    """DescriptorWriter: what each call keeps, and what MakeWrites builds from it."""
    s = Svg(760, 262, 'l31-writer')
    s.text(20, 22, 'DescriptorWriter: the writes kept, then built into what Vulkan reads', 13, INK, bold=True)
    s.box(20, 40, 220, 120, ['the calls', 'WriteImage(s)', 'WriteBuffer(s)', 'WriteTexelBuffer', 'WriteAccelerationStructure'],
          'grey', 12, bold_first=True)
    s.box(290, 40, 220, 120, ['kept in the writer', 'writes_: one PendingWrite', 'each: binding, type, element,', 'count, kind, first',
                              'and the infos, in storage'], 'blue', 12, bold_first=True)
    s.box(560, 40, 180, 120, ['MakeWrites(set)', 'one VkWriteDescriptorSet', 'per PendingWrite, its', 'pointer into the', "writer's storage"],
          'amber', 12, bold_first=True)
    s.arrow(241, 100, 288, 100)
    s.arrow(511, 100, 558, 100)
    s.box(560, 196, 180, 50, ['Update(device, set)', 'vkUpdateDescriptorSets'], 'green', 12, bold_first=True)
    s.arrow(650, 161, 650, 194)
    s.box(290, 196, 220, 50, ['Planned()', 'binding, type, count, element'], 'blue', 12, bold_first=True)
    s.arrow(400, 161, 400, 194)
    s.box(20, 196, 220, 50, ['ValidateDescriptorWrites', "with the set layout's Bindings()"], 'green', 12, bold_first=True)
    s.arrow(289, 221, 242, 221)
    return s.html()


def overlap():
    """Which pairs of writes to one array binding meet: each write a bar on its own line under the elements."""
    s = Svg(760, 250, 'l31-overlap')
    s.text(20, 22, 'writes to one binding of 8 elements: written twice only where the elements meet', 13, INK, bold=True)
    def row(y, spans, label):
        s.text(20, y + 20, label, 12, INK)
        for k in range(8):
            s.box(250 + k * 50, y, 46, 30, [str(k)], 'grey', 11)
        for n, (a, c, col) in enumerate(spans):
            s.parts.append(f'<rect x="{250 + a * 50}" y="{y + 36 + n * 10}" width="{c * 50 - 4}" height="6" rx="2" fill="{col}"/>')
    row(40, [(0, 1, '#2B6CB0'), (1, 1, '#2F855A'), (2, 6, '#C05621')], 'elements 0; 1; 2 to 7: fine')
    row(130, [(0, 4, '#2B6CB0'), (3, 2, RED)], 'elements 0 to 3; 3 to 4: twice')
    s.parts.append(f'<rect x="398" y="128" width="50" height="34" rx="6" fill="none" stroke="{RED}" stroke-width="2"/>')
    s.text(20, 232, 'Each bar is one write, [first, first + count), on its own line. Element 3, ringed, is in both of the second pair.', 12, INK)
    return s.html()


def gaps():
    """The walk that finds the elements no write covered, on 8 elements written as [2, 4) and [6, 8)."""
    s = Svg(760, 250, 'l31-gaps')
    s.text(20, 22, 'the walk: sorted ranges [2, 4) and [6, 8) of a binding of 8; covered to 0, then 4, then 8', 13, INK, bold=True)
    for k in range(8):
        col = 'red' if k in (0, 1, 4, 5) else 'green'
        s.box(250 + k * 50, 40, 46, 30, [str(k)], col, 11)
    s.text(20, 60, 'the elements', 12, INK)
    for (a, n) in ((2, 2), (6, 2)):
        s.parts.append(f'<rect x="{250 + a * 50}" y="76" width="{n * 50 - 4}" height="6" rx="2" fill="#2F855A"/>')
    s.text(20, 82, 'the two writes', 12, INK)
    s.text(20, 118, 'range [2, 4) starts past element 0, where the covering stops: elements 0 and 1 are missing,', 12, INK)
    s.text(20, 138, 'the first missing is element 0; now covered to 4.', 12, INK)
    s.text(20, 162, 'range [6, 8) starts past element 4: elements 4 and 5 are missing too, 4 in all; now covered to 8.', 12, INK)
    s.text(20, 186, 'After the last range, covered to 8, the count: nothing more is missing.', 12, INK)
    s.text(20, 216, 'The message: "binding 0 has 4 of its 8 elements never written, the first at element 0".', 12, INK)
    return s.html()


def pointers():
    """MakeWrites: each write's first, an index into its kind's storage, made a pointer once every write is in."""
    s = Svg(760, 304, 'l31-pointers')
    s.text(20, 22, "MakeWrites: each write's first, an index kept since its Write call, becomes a pointer", 13, INK, bold=True)
    s.box(20, 38, 720, 34, ['1. before the loop: structureWrites_ gets one entry per acceleration-structure write, here 1'],
          'purple', 12)
    rows = [(['writes_[0]: Image', 'first 0, count 1'], 'blue', ['pImageInfo points at', 'element 0 of imageInfos_'], 4, (0, 1)),
            (['writes_[1]: Buffer', 'first 0, count 2'], 'green', ['pBufferInfo points at', 'element 0 of bufferInfos_'], 2, (0, 2)),
            (['writes_[2]: Image', 'first 1, count 3'], 'blue', ['pImageInfo points at', 'element 1 of imageInfos_'], 4, (1, 4)),
            (['writes_[3]: AccelerationStructure', 'first 0, count 1'], 'purple',
             ['pNext points at structureWrites_[0],', 'which points at structures_ 0'], 1, (0, 1))]
    s.text(20, 96, '2. for each write, in order', 12, INK, bold=True)
    s.text(560, 96, 'the storage it points into', 12, INK, bold=True)
    for n, (left, col, mid, cells, (a, b)) in enumerate(rows):
        y = 106 + n * 48
        s.box(20, y, 230, 40, left, col, 12)
        s.arrow(251, y + 20, 278, y + 20)
        s.box(280, y, 250, 40, mid, 'grey', 12)
        s.arrow(531, y + 20, 558, y + 20)
        for k in range(cells):
            s.box(560 + k * 46, y + 4, 42, 32, [str(k)], 'amber' if a <= k < b else 'grey', 11)
    return s.html()
