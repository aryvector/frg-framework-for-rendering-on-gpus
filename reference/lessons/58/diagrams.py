"""Lesson 58's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l58-route')
    boxes = [(150, ['Steps 1 to 7', 'sums, scans, measured'], 'purple'), (84, ['Step 8', 'the files'], 'grey'),
             (196, ['Steps 9 to 16', 'App A, the brightest star'], 'blue'),
             (176, ['Steps 17 to 23', 'App B, the ribbons'], 'green'), (76, ['Step 24', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def tree():
    """Step 2: a tree over 8 values, the first 8 of group 0, stride 4, 2, 1; an arrow from each partner to the entry it
    is added to."""
    s = Svg(760, 330, 'l58-tree')
    vals = [1 + i % 3 for i in range(8)]
    rows = [vals]
    for stride in (4, 2, 1):
        prev = rows[-1]
        rows.append([prev[i] + prev[i + stride] if i < stride else prev[i] for i in range(8)])
    labels = ['the values', 'stride 4', 'stride 2', 'stride 1']
    cell, gap = 56, 76
    centre = lambda i: 140 + i * (cell + 8) + cell / 2
    for r, row in enumerate(rows):
        y = 20 + r * gap
        s.text(20, y + 22, labels[r], 12, INK, bold=True)
        active = 8 >> r if r else 8
        for i, v in enumerate(row):
            live = r == 0 or i < active
            s.box(140 + i * (cell + 8), y, cell, 32, [str(v)], 'green' if live else 'grey', 12)
        if r:
            stride = 8 >> r
            for i in range(stride):   # the partner, stride places to the right, into the entry that adds it
                s.arrow(centre(i + stride), y - gap + 34, centre(i), y - 3)
    s.text(20, 316, 'At each step the first half adds the value stride places to its right (the arrows); the rest wait. 8 values, 3 steps; 64, 6.', 12, INK)
    return s.html()


def scan():
    """Step 4: the inclusive prefix sum over the same 8 values, d = 1, 2, 4; an arrow from the entry d places to the left
    to the entry that adds it."""
    s = Svg(760, 344, 'l58-scan')
    vals = [1 + i % 3 for i in range(8)]
    rows = [vals]
    for d in (1, 2, 4):
        prev = rows[-1]
        rows.append([prev[i] + (prev[i - d] if i >= d else 0) for i in range(8)])
    labels = ['the values', 'd = 1', 'd = 2', 'd = 4']
    cell, gap = 56, 76
    centre = lambda i: 140 + i * (cell + 8) + cell / 2
    for r, row in enumerate(rows):
        y = 20 + r * gap
        s.text(20, y + 22, labels[r], 12, INK, bold=True)
        for i, v in enumerate(row):
            s.box(140 + i * (cell + 8), y, cell, 32, [str(v)], 'blue', 12)
        if r:
            d = 1 << (r - 1)
            for i in range(d, 8):     # the total d places to the left, into the entry that adds it
                s.arrow(centre(i - d), y - gap + 34, centre(i), y - 3)
    s.text(20, 312, 'Each round every invocation adds the total d places to its left (the arrows), read before anyone writes.', 12, INK)
    s.text(20, 330, 'After d = 4: 1, 3, 6, ... each entry the sum of its own value and every value before it.', 12, INK)
    return s.html()


def rounds():
    """Step 4: one round of the prefix sum, and its two barriers. In words, in the left 350 units of 600 (Lesson 56's
    form), so that a phone shows it whole."""
    return flow('l58-rounds', [
        ('start', ['one round, at distance d']),
        ('do', ['every invocation reads the total', 'd places to its left', '(0 when there is none)']),
        ('do', ['barrier()', 'no write until every read', 'of this round is done'], 'amber'),
        ('do', ['every invocation adds what it', 'read to its own entry']),
        ('do', ['barrier()', 'no read of the next round', 'until every write is done'], 'amber'),
        ('end', ['the next round: d doubles,', 'up to 32']),
    ], main_w=310, side_w=0, size=12, total_w=600).html()


def levels():
    """Step 6: a reduction of many groups (App A) and a scan of several subgroups (App B), each in two levels."""
    s = Svg(760, 330, 'l58-levels')
    s.text(20, 22, 'App A: the brightest of 234256 pixels', 12, INK, bold=True)
    for g in range(4):
        x = 20 + g * 88
        s.box(x, 36, 78, 44, ['group ' + str(g) if g < 3 else '... 960', '256 keys'], 'blue', 11)
        s.arrow(x + 39, 82, x + 39, 108)
        s.box(x, 110, 78, 34, ['tree: 1 key'], 'green', 11)
        s.arrow(x + 39, 146, 180, 182)
    s.box(110, 184, 140, 40, ['atomicMax:', 'one result'], 'amber', 11)
    s.text(20, 250, 'inside a group: a tree in shared memory,', 12, INK)
    s.text(20, 268, '8 steps for 256, a barrier after each;', 12, INK)
    s.text(20, 286, 'across groups: one atomic max each,', 12, INK)
    s.text(20, 304, 'no group waits for another.', 12, INK)
    x0 = 400
    s.text(x0, 22, 'App B: one column of 64 heights', 12, INK, bold=True)
    for g in range(3):
        x = x0 + g * 118
        s.box(x, 36, 108, 44, ['subgroup ' + str(g) if g < 2 else '... 7', '8 heights'], 'blue', 11)
        s.arrow(x + 54, 82, x + 54, 108)
        s.box(x, 110, 108, 34, ['inclusive add'], 'green', 11)
        s.arrow(x + 54, 146, x + 54, 182)
        s.box(x, 184, 108, 40, ['its total', 'into shared'], 'amber', 11)
    s.text(x0, 250, 'inside a subgroup: subgroupInclusiveAdd,', 12, INK)
    s.text(x0, 268, 'one operation, no memory, no barrier;', 12, INK)
    s.text(x0, 286, 'across subgroups: the totals of the ones', 12, INK)
    s.text(x0, 304, 'before it, after one barrier.', 12, INK)
    return s.html()


def key():
    """Step 10: the 32-bit key of a pixel, and the brightest star's (renders/appvariants.out: the CPU's brightest)."""
    s = Svg(760, 200, 'l58-key')
    s.text(20, 24, 'One key per pixel: the largest key is the brightest pixel, and says where it is.', 12, INK, bold=True)
    s.box(20, 40, 196, 44, ['bits 31 to 18', 'brightness, 0 to 16383'], 'blue', 11)
    s.box(216, 40, 252, 44, ['bits 17 to 0', 'index y * 484 + x, below 262144'], 'green', 11)
    s.text(20, 112, 'The brightest star, brightness 16383 at (482, 141): index 141 * 484 + 482 = 68726,', 12, INK)
    s.text(20, 132, 'key (16383 << 18) | 68726. Any brighter pixel has a larger key whatever its index; between', 12, INK)
    s.text(20, 152, 'two of the same brightness, the larger index wins. So max of keys = max of brightness, and', 12, INK)
    s.text(20, 172, 'the winner\'s index comes with it: key & 0x3FFFF. One uint, so one atomicMax can compare it.', 12, INK)
    return s.html()


def edge():
    """Step 12: the sky's columns of groups: 30 full, and a 31st that holds 4 columns of the sky."""
    s = Svg(760, 170, 'l58-edge')
    for g, name in enumerate(['0', '1', '...', '27', '28', '29']):
        x = 20 + g * 60
        s.box(x, 30, 56, 40, ['group', name], 'blue', 10)
    x = 20 + 6 * 60
    s.rect(x, 30, 14, 40, 'amber', 2)
    s.rect(x + 14, 30, 42, 40, 'grey', 2, dashed=True)
    s.text(x, 22, 'group 30', 11, INK)
    s.text(450, 40, 'amber: columns 480 to 483 of the sky;', 12, INK)
    s.text(450, 58, 'the brightest star is at 482.', 12, INK)
    s.text(450, 76, 'dashed: 12 columns of invocations past the edge.', 12, INK)
    s.text(20, 110, '484 = 30 x 16 + 4: rounded down, 30 groups a row stop at column 479, and the brightest star is never', 12, INK)
    s.text(20, 130, 'read. Rounded up (DispatchFor, Lesson 55), 31; the last group\'s extra invocations bring 0, the key no', 12, INK)
    s.text(20, 150, 'max is moved by, and still reach every barrier.', 12, INK)
    return s.html()


def frame_a():
    """Step 15: App A's frame, in the order it is recorded."""
    return flow('l58-frame-a', [
        ('start', ['ExecuteIteration: one command buffer,', 'begun, recorded, ended, submitted once']),
        ('do', ['vkCmdFillBuffer: the result to 0,', 'the key no pixel is below']),
        ('do', ['a barrier: the clear\'s write before', 'the reduction\'s reads and writes'], 'amber'),
        ('do', ['the reduction: 31 x 31 groups,', 'a tree each, then one atomicMax']),
        ('do', ['barriers: its writes before the paint', 'shader\'s read, and before the host\'s'], 'amber'),
        ('do', ['the paint: the sky and the ring,', 'into the picture (GENERAL)']),
        ('end', ['the target cleared to the verdict,', 'the picture blitted on; Submit']),
    ], main_w=420, side_w=0, size=12, total_w=600).html()


def check():
    """Step 16: when the check runs: frame k reads what frame k - 1 wrote, after its fence."""
    s = Svg(760, 150, 'l58-check')
    s.box(20, 30, 200, 50, ['frame 0', 'reduces; the frame is grey'], 'blue', 11)
    s.arrow(222, 55, 268, 55)
    s.box(270, 30, 140, 50, ['the framework', 'waits on its fence'], 'grey', 11)
    s.arrow(412, 55, 458, 55)
    s.box(460, 30, 280, 50, ['frame 1, first: read the key,', 'compare with the CPU\'s; green or red'], 'green', 11)
    s.text(20, 110, 'The key frame 0 left is read before frame 1 records anything: frame 1 then clears it and reduces', 12, INK)
    s.text(20, 130, 'again, and its capture shows the verdict. With --frames 1, nothing is checked: the frame stays grey.', 12, INK)
    return s.html()


def bscan():
    """Step 20: the scan of column 0's first 16 heights, two subgroups of 8 (Ribbons' seed 58, renders: heights)."""
    s = Svg(760, 300, 'l58-bscan')
    h = [10, 3, 2, 8, 1, 10, 6, 5, 4, 8, 6, 6, 11, 4, 1, 1]
    inc = []
    for g in (0, 8):
        t = 0
        for v in h[g:g + 8]:
            t += v; inc.append(t)
    lower = [inc[i] - h[i] + (0 if i < 8 else 45) for i in range(16)]
    cell = 34
    xs = lambda i: 140 + i * (cell + 2) + (8 if i >= 8 else 0)
    rows = [('heights', h, 'blue'), ('inclusive add', inc, 'green'), ('lower edge', lower, 'amber')]
    for r, (label, vals, col) in enumerate(rows):
        y = 40 + r * 64
        s.text(20, y + 21, label, 12, INK, bold=True)
        for i, v in enumerate(vals):
            s.box(xs(i), y, cell, 30, [str(v)], col, 11)
    s.text(140, 28, 'subgroup 0: bands 0 to 7', 11, SOFT)
    s.text(xs(8), 28, 'subgroup 1: bands 8 to 15', 11, SOFT)
    s.text(20, 242, 'Subgroup 0\'s total is 45 (subgroupAdd); subgroup 1 adds it to its own running totals. A lower edge is', 12, INK)
    s.text(20, 262, 'the running total less the band\'s own height: band 8 starts at 45 + 4 - 4 = 45, on top of the first eight.', 12, INK)
    s.text(20, 282, 'The real column has 8 subgroups: each adds the totals of every subgroup before it.', 12, INK)
    return s.html()


def quad():
    """Step 19: band k between columns c and c + 1: four vertices, two triangles, each starting on the lower edge."""
    s = Svg(760, 230, 'l58-quad')
    b0, b1, t0, t1 = (80, 180), (300, 160), (80, 60), (300, 40)
    s.path(f'M{b0[0]},{b0[1]} L{b1[0]},{b1[1]} L{t0[0]},{t0[1]} Z', arrow=False)
    s.path(f'M{b1[0]},{b1[1]} L{t1[0]},{t1[1]} L{t0[0]},{t0[1]} Z', arrow=False, dashed=True)
    for (x, y), name in ((b0, 'b0'), (b1, 'b1'), (t0, 't0'), (t1, 't1')):
        s.box(x - 18, y - 12, 36, 24, [name], 'amber' if name[0] == 'b' else 'grey', 11)
    s.text(110, 150, 'b0, b1, t0', 12, INK, bold=True)
    s.text(200, 80, 'b1, t1, t0', 12, INK, bold=True)
    x = 360
    s.text(x, 50, 'b: on band k\'s lower edge (edge k); t: on its upper edge,', 12, INK)
    s.text(x, 70, 'which is band k + 1\'s lower edge (edge k + 1).', 12, INK)
    s.text(x, 100, 'b0 = c * 65 + k, t0 = b0 + 1, b1 = b0 + 65, t1 = b1 + 1.', 12, INK)
    s.text(x, 130, 'A flat colour is the first vertex\'s (Lesson 22, Step 4).', 12, INK)
    s.text(x, 150, 'Both triangles start with a b, an amber vertex:', 12, INK)
    s.text(x, 170, 'both take band k\'s colour, the whole quad one band.', 12, INK)
    s.text(x, 200, 'Each t is shared with the band above: 65 vertices a column.', 12, INK)
    return s.html()


def frame_b():
    """Step 23: App B's frame, in the order it is recorded."""
    return flow('l58-frame-b', [
        ('start', ['ExecuteIteration: one command buffer,', 'begun, recorded, ended, submitted once']),
        ('do', ['the scan: 121 groups of 64,', 'every vertex written']),
        ('do', ['a barrier: the scan\'s storage writes', 'before the vertex attribute reads'], 'amber'),
        ('do', ['the target: UNDEFINED to', 'COLOR_ATTACHMENT_OPTIMAL']),
        ('do', ['the rendering, cleared to 12141C:', 'one vkCmdDrawIndexed, 46080 indices']),
        ('end', ['the target to FinalLayout();', 'then Submit']),
    ], main_w=420, side_w=0, size=12, total_w=600).html()
