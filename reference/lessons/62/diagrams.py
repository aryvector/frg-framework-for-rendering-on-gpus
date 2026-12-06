"""Lesson 62's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l62-route')
    boxes = [(140, ['Steps 1 to 7', 'subgroups, measured'], 'purple'), (80, ['Step 8', 'the files'], 'grey'),
             (190, ['Steps 9 to 15', 'App A, the sparkle'], 'blue'), (190, ['Steps 16 to 22', 'App B, the heat map'], 'green'),
             (80, ['Step 23', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def subgroups():
    """Steps 1 and 2: a group of 64 on the course's GPU, as 8 subgroups of 8, and each value's place."""
    s = Svg(760, 200, 'l62-subgroups')
    s.text(20, 22, 'a group of 64 invocations, here: gl_NumSubgroups 8, gl_SubgroupSize 8; the places each subgroup holds', 12, INK, bold=True)
    for k in range(8):
        x = 20 + k * 90
        s.box(x, 36, 86, 44, [f'subgroup {k}', f'{k * 8} to {k * 8 + 7}'], 'blue' if k % 2 == 0 else 'green', 10, bold_first=True)
    s.text(20, 110, 'place = gl_SubgroupID x gl_SubgroupSize + gl_SubgroupInvocationID: subgroup 2\'s invocation 5 has place 21.', 12, INK)
    s.text(20, 132, 'Vulkan promises this for full subgroups, and nothing about gl_LocalInvocationID. Here the two agreed for', 12, INK)
    s.text(20, 152, 'all 64 (line 4 of the output above); another GPU\'s subgroups may be 16, 32 or 64 wide, or hold other places.', 12, INK)
    return s.html()


def two_levels():
    """Steps 3 and 4: the subgroup's part in one operation, the group's part through shared memory. In words, in the
    left 350 units of 600 (Lesson 56's form), so that a phone shows it whole."""
    return flow('l62-two-levels', [
        ('start', ['each invocation: its value,', 'numbered by its place']),
        ('do', ['its subgroup\'s sum, and its running', 'total in the subgroup: two', 'operations, no shared memory'], 'blue'),
        ('do', ['one invocation of each subgroup', 'writes the subgroup\'s sum into', 'the shared totals'], 'green'),
        ('do', ['barrier(): every total', 'written before any is read'], 'amber'),
        ('do', ['place 0: the group\'s sum, the', 'totals of all the subgroups,', 'into row 0']),
        ('end', ['each invocation: the totals of', 'the subgroups before its own,', 'plus its running total, into row 1']),
    ], main_w=310, side_w=0, size=12, total_w=600).html()


def barriers():
    """Step 5: the barriers each lane of App A reaches for one tile's brightest: the tree's and the subgroups'."""
    s = Svg(760, 150, 'l62-barriers')
    s.text(20, 22, 'barriers each lane reaches, for one tile of 64 lanes in App A', 12, INK, bold=True)
    s.box(20, 36, 150, 36, ['Lesson 58\'s tree'], 'grey', 12, bold_first=True)
    for k in range(7):
        s.rect(180 + k * 29, 42, 22, 24, 'amber', 3)
    s.text(180 + 7 * 29 + 4, 60, '7', 12, INK, bold=True)
    s.box(20, 86, 150, 36, ['subgroups'], 'grey', 12, bold_first=True)
    s.rect(180, 92, 22, 24, 'amber', 3)
    s.text(210, 110, '1', 12, INK, bold=True)
    s.text(20, 144, 'The tree: 1 after the values are written, then 1 at the end of each of its 6 rounds. Subgroups: 1.', 12, INK)
    return s.html()


def tile():
    """Steps 6 and 12: one tile of App A on the course's GPU: 64 lanes, 8 subgroups of 8, each a row of cells."""
    s = Svg(760, 300, 'l62-tile')
    cell, x0, y0 = 28, 20, 40
    s.text(x0, 22, 'tile (3, 2): place = gl_SubgroupID x 8 + gl_SubgroupInvocationID here; cell (place % 8, place / 8)', 12, INK, bold=True)
    for r in range(8):
        for c in range(8):
            col = 'amber' if (r, c) == (5, 7) else ('green' if r == 5 else ('blue' if r % 2 == 0 else 'grey'))
            s.rect(x0 + c * cell, y0 + r * cell, cell - 3, cell - 3, col, 3)
            s.text(x0 + c * cell + (cell - 3) / 2, y0 + r * cell + 17, str(r * 8 + c), 10, INK, 'middle')
        s.text(x0 + 8 * cell + 6, y0 + r * cell + 17, f'subgroup {r}', 11, SOFT)
    tx = 330
    lines = [('1', 'each subgroup: subgroupMax, one operation'),
             ('2', 'one lane of each writes it: maxima[gl_SubgroupID]'),
             ('3', 'barrier(): all 8 maxima written'),
             ('4', 'every lane: the largest of gl_NumSubgroups maxima, 0.803'),
             ('5', 'the lane holding 0.803 (place 47, amber) sparkles'),
             ('6', 'subgroupAny: subgroup 5 (green) votes yes, and is underlined'),
             ('7', 'Lesson 58\'s tree finds 0.803 too: the tile\'s edge stays black')]
    for k, (n, t) in enumerate(lines):
        y = y0 + 14 + k * 32
        s.rect(tx, y - 13, 20, 20, 'purple', 10)
        s.text(tx + 10, y + 2, n, 11, INK, 'middle', bold=True)
        s.text(tx + 30, y + 2, t, 12, INK)
    s.text(x0, 288, 'Another GPU: other widths. 32 lanes: 2 subgroups of 4 rows each. The tile\'s brightest is the same.', 12, INK)
    return s.html()


def aggregate():
    """Steps 6 and 19: App B's count, one atomic a subgroup."""
    return flow('l62-aggregate', [
        ('start', ['each lane: one cell, full (1)', 'or empty (0)']),
        ('do', ['subgroupAdd: the subgroup\'s count of', 'full cells, in every lane'], 'blue'),
        ('do', ['subgroupElect: one lane of the', 'subgroup goes on'], 'green'),
        ('do', ['atomicAdd of the count to its', 'tile\'s: one add a subgroup, not', 'one a cell'], 'amber'),
        ('end', ['every subgroup of every group', 'done: the 56 counts are whole']),
    ], main_w=310, side_w=0, size=12, total_w=600).html()


def samples():
    """Steps 6 and 17: pixel (46, 18) on the edge of tile 0's diamond, its 4 samples, and the resolve."""
    s = Svg(760, 230, 'l62-samples')
    px, x0, y0 = 160, 40, 30
    s.rect(x0, y0, px, px, 'grey', 2)
    # the edge x - y = 28 through the pixel's middle: inside is below-left
    s.line(x0, y0, x0 + px, y0 + px, col='#C53030')
    s.text(x0 + px - 4, y0 + 14, 'outside', 11, SOFT, 'end')
    s.text(x0 + 4, y0 + px - 6, 'inside', 11, SOFT)
    for (sx, sy) in [(0.375, 0.125), (0.875, 0.375), (0.125, 0.625), (0.625, 0.875)]:
        inside = (sx - sy) < 0
        cx, cy = x0 + sx * px, y0 + sy * px
        s.rect(cx - 6, cy - 6, 12, 12, 'purple' if inside else 'grey', 6)
    s.text(x0, y0 + px + 22, 'pixel (46, 18): the edge through its middle', 12, INK, bold=True)
    tx = 260
    s.text(tx, 50, 'the 4 samples (Lesson 25\'s places): 2 inside the diamond, 2 outside', 12, INK)
    s.text(tx, 76, 'the fragment shader runs once, its colour goes to the 2 covered samples', 12, INK)
    s.text(tx, 102, 'the resolve averages the 4: half the diamond, half the background', 12, INK)
    s.text(tx, 128, 'the images are _SRGB: averaged as light, then encoded: 58, 29, 82', 12, INK, bold=True)
    s.text(tx, 154, 'averaged as stored numbers it is 47, 27, 68 (run g05)', 12, INK)
    s.text(tx, 180, 'one sample, on the line: outside here, the background (run m01)', 12, INK)
    return s.html()
