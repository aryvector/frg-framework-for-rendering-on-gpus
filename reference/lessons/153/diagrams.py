"""Lesson 153's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN, AMBER = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A', '#B7791F'


def route():
    s = Svg(760, 92, 'l153-route')
    boxes = [(96, ['Steps 1 to 5', 'measured'], 'purple'), (76, ['Step 6', 'two apps'], 'grey'),
             (118, ['Steps 7 to 11', 'App A: grading'], 'blue'), (118, ['Steps 12 to 17', 'App B: upscaling'], 'blue'),
             (82, ['Step 18', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    assert x - 10 <= 750, x
    return s.html()


def product():
    """Steps 1 and 9: four looks of every pixel as one matrix product."""
    s = Svg(760, 300, 'l153-product')
    s.box(10, 14, 220, 150, ['A: 65,536 x 16, halves', 'one row a pixel:', 'r, g, b, 1, then each', 'times L, L squared,', 'L cubed'], 'blue', 12, bold_first=True)
    s.text(242, 94, 'x', 16, INK, bold=True)
    s.box(262, 14, 220, 150, ['B: 16 x 16, halves', 'one row a term,', 'one column a channel', 'of a look: 4 x look', '+ channel'], 'amber', 12, bold_first=True)
    s.text(494, 94, '=', 16, INK, bold=True)
    s.box(514, 14, 236, 150, ['C: 65,536 x 16, floats', 'row: the pixel,', 'columns 4 L to 4 L + 3:', "look L's red, green,", 'blue and alpha'], 'green', 12, bold_first=True)
    s.text(10, 200, "One channel of one look is a weighted sum of the pixel's 16 terms: a row of A times a column of B. With", 12, INK)
    s.text(10, 220, 'every pixel a row of A and every channel of every look a column of B, one product grades the whole', 12, INK)
    s.text(10, 240, 'picture four ways. 16 rows at a time it is a 16 x 16 x 16 product, a tile: 4,096 of them, the size the', 12, INK)
    s.text(10, 260, 'matrix hardware does in one instruction.', 12, INK)
    return s.html()


def tile():
    """Steps 2 and 8: one subgroup, one tile of C."""
    s = Svg(760, 280, 'l153-tile')
    s.box(10, 14, 230, 70, ['load: a tile of A', 'rows 16 x tile to 16 x tile + 15', 'row-major, 16 elements a row'], 'blue', 11, bold_first=True)
    s.box(10, 100, 230, 56, ['load: all of B', 'from its first element'], 'amber', 11, bold_first=True)
    s.arrow(240, 49, 270, 80)
    s.arrow(240, 128, 270, 104)
    s.box(272, 56, 230, 70, ['multiply and add', 'the accumulator starts at 0', '16 x 16 x 16 = 4,096 multiply-adds'], 'green', 11, bold_first=True)
    s.arrow(502, 91, 528, 91)
    s.box(530, 56, 220, 70, ['store: the tile of C', 'the same rows of C', 'row-major, 16 elements a row'], 'blue', 11, bold_first=True)
    s.text(10, 194, 'A cooperative matrix is held by the whole subgroup together: no invocation owns a particular element, and', 12, INK)
    s.text(10, 214, "how the elements are spread over the lanes is the GPU's business. Each subgroup takes its own tile, so", 12, INK)
    s.text(10, 234, 'whatever size the GPU gives its subgroups, no two of them write the same rows. Each half x half product', 12, INK)
    s.text(10, 254, 'is exact in fp32: 11 significant bits times 11 fits in 24; only the sums round.', 12, INK)
    return s.html()


def half():
    """Step 2: a float as a half, as Lesson 49's FloatToSmallFloat makes it with 5 and 10."""
    s = Svg(760, 280, 'l153-half')
    s.text(10, 52, 'fp32', 13, INK, bold=True)
    s.text(10, 158, 'fp16', 13, INK, bold=True)
    s.box(70, 24, 80, 50, ['sign', '1 bit'], 'grey', 11, bold_first=True)
    s.box(160, 24, 180, 50, ['exponent', '8 bits, bias 127'], 'blue', 11, bold_first=True)
    s.box(350, 24, 190, 50, ['fraction, top 10 bits', 'kept'], 'green', 11, bold_first=True)
    s.box(550, 24, 200, 50, ['fraction, low 13 bits', 'only decide the rounding'], 'amber', 11, bold_first=True)
    s.arrow(110, 74, 110, 128)
    s.arrow(250, 74, 250, 128)
    s.text(258, 106, '- 127 + 15', 11, INK)
    s.arrow(445, 74, 445, 128)
    s.box(70, 130, 80, 50, ['sign', '1 bit'], 'grey', 11, bold_first=True)
    s.box(160, 130, 180, 50, ['exponent', '5 bits, bias 15'], 'blue', 11, bold_first=True)
    s.box(350, 130, 190, 50, ['fraction', '10 bits'], 'green', 11, bold_first=True)
    s.text(10, 214, "With the hidden leading 1, a half has 11 significant bits to fp32's 24: about 3 decimal digits. The kept", 12, INK)
    s.text(10, 234, "bits are rounded to the nearest, a tie to the even one; the largest half is 65,504. Lesson 49's", 12, INK)
    s.text(10, 254, 'FloatToSmallFloat(value, 5, 10, true) makes the 16 bits; float16_t in a shader reads them.', 12, INK)
    return s.html()


def device():
    """Step 3: what decides the path."""
    s = Svg(760, 368, 'l153-device')
    s.box(10, 14, 740, 56, ['vkGetPhysicalDeviceCooperativeMatrixPropertiesKHR', 'lists the shapes the GPU does; both apps need M = N = K = 16, A and B FLOAT16, C and result FLOAT32, SUBGROUP'], 'amber', 11, bold_first=True)
    rows = [('16-bit storage', 'storageBuffer16BitAccess: required', 'halves in buffers, on both paths'),
            ('the extension', 'VK_KHR_cooperative_matrix: optional', 'the matrix types and instructions'),
            ('the feature', 'cooperativeMatrix: optional', 'the shader may use them'),
            ('halves in arithmetic', 'shaderFloat16: optional (A), required (B)', 'float16_t values, not only in buffers'),
            ('the memory model', 'vulkanMemoryModel: optional', 'gl_ScopeSubgroup needs it'),
            ('the stage', 'cooperativeMatrixSupportedStages', 'must include compute')]
    for k, (a, b, c) in enumerate(rows):
        y = 86 + k * 38
        s.box(10, y, 170, 32, [a], 'blue' if k == 0 else 'grey', 11, bold_first=True)
        s.box(190, y, 290, 32, [b], 'grey', 11)
        s.box(490, y, 260, 32, [c], 'grey', 11)
    s.text(10, 336, 'A required feature the GPU lacks means the GPU is not chosen; an optional one is enabled where offered.', 12, INK)
    s.text(10, 356, 'Only when every row holds and the shape is listed does an app take the real path; else the emulated one.', 12, INK)
    return s.html()


def lanes():
    """Step 10: the emulated path's tile, shared out by the subgroup's lanes."""
    s = Svg(760, 280, 'l153-lanes')
    s.box(10, 14, 230, 92, ['a group of 64 invocations', 'S lanes a subgroup:', '64 / S subgroups,', 'each its own tile'], 'grey', 11, bold_first=True)
    s.arrow(240, 60, 268, 60)
    s.box(270, 14, 230, 92, ['the tile', 'group x subgroups a group', "+ the subgroup's number", '16 rows of C, 256 elements'], 'blue', 11, bold_first=True)
    s.arrow(500, 60, 528, 60)
    s.box(530, 14, 220, 92, ['lane i takes', 'elements i, i + S, i + 2S, ...', 'S = gl_SubgroupSize:', 'read, never written in'], 'green', 11, bold_first=True)
    for e in range(32):
        s.box(10 + e * 23, 124, 21, 30, [str(e % 8)], 'blue' if (e // 8) % 2 == 0 else 'amber', 10)
    s.text(10, 182, 'Elements 0 to 31 of a tile on a GPU of 8 lanes, each marked with the lane that computes it: lane 0 takes', 12, INK)
    s.text(10, 202, '0, 8, 16, 24, ... Element e is row 16 x tile + e / 16, column e % 16. With S written in as 32, lanes 8 to 31', 12, INK)
    s.text(10, 222, 'do not exist on this GPU, and 3 elements in 4 are never computed. With every subgroup full', 12, INK)
    s.text(10, 242, '(SPIR-V 1.6, or REQUIRE_FULL_SUBGROUPS) all S lanes are there; a group of 64 holds whole subgroups', 12, INK)
    s.text(10, 262, "of 8, 16, 32 or 64, so the cooperative matrix's rule, x size a multiple of the subgroup size, holds.", 12, INK)
    return s.html()


def network():
    """Steps 1 and 14: App B's network, a row of 64 pixels, through shared memory."""
    s = Svg(760, 320, 'l153-network')
    s.box(10, 14, 140, 92, ['inputs', '64 x 16 halves', "row i: pixel i's", '4 x 4 around it'], 'blue', 11, bold_first=True)
    s.text(158, 64, 'x', 14, INK, bold=True)
    s.box(174, 14, 110, 92, ['layer 1', '16 x 16', 'halves'], 'amber', 11, bold_first=True)
    s.arrow(284, 60, 306, 60)
    s.box(308, 14, 140, 92, ['hidden', '64 x 16, halves', 'negatives cut to 0', '(the ReLU)'], 'blue', 11, bold_first=True)
    s.text(456, 64, 'x', 14, INK, bold=True)
    s.box(472, 14, 110, 92, ['layer 2', '16 x 16', 'halves'], 'amber', 11, bold_first=True)
    s.arrow(582, 60, 604, 60)
    s.box(606, 14, 144, 92, ['outputs', '64 x 16 floats', "row i: pixel i's", '4 x 4 block'], 'green', 11, bold_first=True)
    for x in (10, 308, 606):
        s.text(x + 4, 126, 'barrier() after it is written', 11, RED)
    s.text(10, 160, 'One group a row of 64 low-resolution pixels; inputs, hidden and outputs are in shared memory (Lesson 57).', 12, INK)
    s.text(10, 180, 'Each product, 64 x 16 times 16 x 16, is four tiles of 16 x 16 x 16. On the emulated path, invocation i', 12, INK)
    s.text(10, 200, 'computes elements i, i + 64, ..., i + 960: rows of 16 different pixels, whose inputs other invocations', 12, INK)
    s.text(10, 220, 'gathered. On the real path, a subgroup loads a tile from shared memory and stores its result there. Either', 12, INK)
    s.text(10, 240, 'way, every invocation reads what others wrote: a barrier() between each write and the reads that follow,', 12, INK)
    s.text(10, 260, 'where all 64 invocations reach it. The ReLU makes it a network: without it the two layers are one linear', 12, INK)
    s.text(10, 280, 'map, 16 numbers in and 16 out, the same map for every neighbourhood, whatever is in it.', 12, INK)
    return s.html()


def tree():
    """Step 16: a row's errors, added up by a tree in shared memory."""
    s = Svg(760, 250, 'l153-tree')
    for k, n in enumerate([64, 32, 16, 8, 4, 2, 1]):
        y = 14 + k * 26
        s.rect(10, y, max(6, n * 4), 18, 'blue' if k else 'grey')
        label = '64 pairs: each invocation\'s own' if k == 0 else \
            f'{n} pair{"s" if n > 1 else ""}: stride {n}, tree[i] += tree[i + {n}] for i < {n}, then barrier()'
        s.text(280, y + 13, label, 11, INK)
    s.text(10, 210, "Each invocation brings one pair: its block's squared errors, the network's and the nearest pixel's. Six steps", 12, INK)
    s.text(10, 230, "later tree[0] holds the row's sums, and invocation 0 writes them. show.comp then adds up the 64 rows' sums.", 12, INK)
    return s.html()
