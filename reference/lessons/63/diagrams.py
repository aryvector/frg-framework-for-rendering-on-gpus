"""Lesson 63's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l63-route')
    boxes = [(160, ['Steps 1 to 7', 'ballots and shuffles'], 'purple'), (84, ['Step 8', 'the files'], 'grey'),
             (190, ['Steps 9 to 14', 'App A, the mosaic'], 'blue'), (190, ['Steps 15 to 21', 'App B, the ripple'], 'green'),
             (76, ['Step 22', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def ballot():
    """Steps 1 and 2: the first subgroup's ballot of v == 3, and the counts it gives each invocation (measured)."""
    s = Svg(760, 240, 'l63-ballot')
    values = [1, 2, 3, 1, 2, 3, 1, 2]
    excl = [0, 0, 0, 1, 1, 1, 2, 2]
    s.text(20, 22, 'group 0, the first subgroup: places 0 to 7', 12, INK, bold=True)
    labels = ['the value', 'v == 3', 'exclusive count', 'kept: its slot']
    for r, label in enumerate(labels):
        s.text(20, 62 + r * 40, label, 12, INK, bold=True)
    for p in range(8):
        x = 160 + p * 72
        s.box(x, 42, 62, 30, [str(values[p])], 'blue', 12)
        keep = values[p] == 3
        s.box(x, 82, 62, 30, ['1' if keep else '0'], 'green' if keep else 'grey', 12)
        s.box(x, 122, 62, 30, [str(excl[p])], 'grey', 12)
        if keep:
            s.box(x, 162, 62, 30, [f'slot {excl[p]}'], 'amber', 12, bold_first=True)
    s.text(20, 222, 'The mask is 0x24: bits 2 and 5. A kept invocation\'s slot is the kept invocations before it: bits below its own.', 12, INK)
    return s.html()


def compaction():
    """Step 2: a kept value's column, from its subgroup's slot and the counts of the subgroups before it, in order.
    In words, no lines of the answer. Drawn in the left 350 units of 600, so that a phone, which shows such a figure at
    least 600 px wide, shows it whole."""
    return flow('l63-compaction', [
        ('start', ['every invocation:', 'kept, when its value is 3']),
        ('do', ['a ballot of kept, taken by every', 'invocation of the subgroup,', 'before any if: one mask in each'], 'blue'),
        ('do', ['its exclusive bit count: the kept', 'invocations before this one,', 'its slot in the subgroup'], 'blue'),
        ('do', ['one invocation of each subgroup:', 'the ballot\'s bit count, into', 'shared memory at its subgroup'], 'amber'),
        ('do', ['one barrier, outside the if:', 'every invocation of the group', 'reaches it'], 'amber'),
        ('do', ['the counts of the subgroups', 'numbered below its own,', 'added up: before']),
        ('end', ['if kept: its place plus 1, at the', 'group\'s first column, plus', 'before, plus its slot']),
    ], main_w=310, side_w=0, size=12, total_w=600).html()


def clusters():
    """Steps 3 and 4: clusters of 4, and pairs swapped by XOR 1, in the first subgroup (measured)."""
    s = Svg(760, 230, 'l63-clusters')
    values = [1, 2, 3, 1, 2, 3, 1, 2]
    clus = [7, 7, 7, 7, 8, 8, 8, 8]
    xor1 = [2, 1, 1, 3, 3, 2, 2, 1]
    rows = [('the value', values, 'blue'), ('clustered add, 4', clus, 'green'), ('shuffle XOR 1', xor1, 'amber')]
    for r, (label, vals, col) in enumerate(rows):
        y = 30 + r * 46
        s.text(20, y + 20, label, 12, INK, bold=True)
        for p in range(8):
            s.box(160 + p * 72, y, 62, 30, [str(vals[p])], col, 12)
    s.line(160 + 4 * 72 - 5, 72, 160 + 4 * 72 - 5, 110, dashed=True)
    s.text(20, 192, 'Clusters of 4: places 0 to 3 sum to 7, 4 to 7 to 8. XOR 1 pairs 0 with 1, 2 with 3 ...: each reads', 12, INK)
    s.text(20, 212, 'the other\'s value. Both stay inside the subgroup, so a cluster or pair must fit in it.', 12, INK)
    return s.html()


def butterfly():
    """Step 4: a butterfly over one quad, App B's rings 0 to 3 (widths 11, 16, 17, 13 pixels): two exchanges, and every
    invocation holds the four's sum, 57 (renders/models.out, line 7, the reference's radii: ring 1 starts at 57)."""
    s = Svg(760, 250, 'l63-butterfly')
    w = [11, 16, 17, 13]
    rows = [('the width, w', w, 'blue'), ('w + XOR 1\'s w', [27, 27, 30, 30], 'amber'),
            ('that + XOR 2\'s', [57, 57, 57, 57], 'green')]
    xs = [200 + k * 120 for k in range(4)]
    for r, (label, vals, col) in enumerate(rows):
        y = 30 + r * 80
        s.text(20, y + 20, label, 12, INK, bold=True)
        for k in range(4):
            s.box(xs[k], y, 80, 30, [str(vals[k])], col, 12)
    s.text(xs[0], 20, 'invocation 0, 1, 2, 3 of a quad', 11, SOFT)
    for k in range(4):
        p = k ^ 1
        s.path(f'M{xs[p] + 40},{60} L{xs[k] + 40},{108}', arrow=True)
        q = k ^ 2
        s.path(f'M{xs[q] + 40},{140} L{xs[k] + 40},{188}', arrow=True)
    s.text(20, 238, 'Each arrow is one value read from another invocation. Two exchanges, and all four hold 11 + 16 + 17 + 13 = 57.', 12, INK)
    return s.html()


def tile():
    """Step 5: App A's tile (12, 29) at frame 3, its 64 points against the green circle: one subgroup a row on the
    course's GPU, each row's ballot counted, the counts added through shared memory (model63a, equal to the capture)."""
    s = Svg(760, 300, 'l63-tile')
    hits = ['########', '########', '########', '########', '.#######', '....####', '......##', '........']
    cell, x0, y0 = 26, 30, 40
    s.text(x0, 24, 'tile (12, 29): 8 x 8 invocations, one point each', 11, SOFT)
    for gy, row in enumerate(hits):
        for gx, ch in enumerate(row):
            s.rect(x0 + gx * cell + 2, y0 + gy * cell + 2, cell - 4, cell - 4, 'green' if ch == '#' else 'grey', 3)
        c = row.count('#')
        s.text(x0 + 8 * cell + 14, y0 + gy * cell + 18, f'subgroup {gy}: ballot, {c} bits', 11, INK)
    bx = 420
    s.box(bx, 40, 320, 52, ['shared memory: one entry a subgroup', '8, 8, 8, 8, 7, 4, 2, 0'], 'amber', 12, bold_first=True)
    s.arrow(bx + 160, 92, bx + 160, 118)
    s.box(bx, 120, 320, 36, ['after one barrier: every invocation adds them'], 'amber', 12)
    s.arrow(bx + 160, 156, bx + 160, 182)
    s.box(bx, 184, 320, 52, ['the tile: 45 of 64 hit the green circle', 'green = 45 / 64, stored as 179 of 255'], 'green', 12,
          bold_first=True)
    s.text(x0, 268, 'Green: the point is inside the circle. Each row is one subgroup here (8 wide); on another GPU a subgroup is', 12, INK)
    s.text(x0, 288, 'another number of invocations, and the shared array holds more or fewer entries: the sum is the same.', 12, INK)
    return s.html()


def rings():
    """Step 6: App B's first eight rings (seed 63), as made and smoothed: the widths, and the radii the prefix sum gives.
    Drawn to scale, a quarter pixel a unit (model63b, equal to the capture)."""
    s = Svg(760, 220, 'l63-rings')
    w = [11, 16, 17, 13, 10, 15, 9, 14]
    made = [4 * x for x in w]
    smooth = [sum(w[(i // 4) * 4:(i // 4) * 4 + 4]) for i in range(8)]
    k, x0 = 0.95, 130
    for r, (label, widths, col) in enumerate((('as made', made, 'blue'), ('smoothed', smooth, 'green'))):
        y = 40 + r * 70
        s.text(20, y + 22, label, 12, INK, bold=True)
        x = x0
        for i, wd in enumerate(widths):
            s.box(x, y, wd * k - 2, 34, [str(wd)], col if i % 2 == 0 else 'grey', 11)
            x += wd * k
    s.text(x0, 30, 'ring 0 at the centre, widths in quarter pixels; a ring starts where the widths inside it end', 11, SOFT)
    for q in (0, 4, 8):
        xx = x0 + sum(made[:q]) * k - 1
        s.line(xx, 34, xx, 150, dashed=True)
    s.text(x0 + sum(made[:4]) * k - 1, 166, '228', 11, INK, 'middle')
    s.text(x0 + sum(made[:8]) * k - 1, 166, '420', 11, INK, 'middle')
    s.text(20, 196, 'Smoothed, each ring is its quad\'s mean: 57 = 11 + 16 + 17 + 13. A quad keeps its total, so rings 4 and 8', 12, INK)
    s.text(20, 214, 'start at 228 and 420 quarter pixels both ways: every fourth ring meets its twin where the two halves meet.', 12, INK)
    return s.html()


def triangle():
    """Step 16: one triangle over the whole target, in normalized device coordinates: x right, y down (Vulkan)."""
    s = Svg(760, 310, 'l63-triangle')
    u, ox, oy = 50, 60, 20   # one unit of NDC; the target's corner (-1, -1) at (ox + u, oy + u)
    def P(x, y): return ox + (x + 1) * u + u, oy + (y + 1) * u + u
    a, b, c = P(-1, -1), P(-1, 3), P(3, -1)
    s.path(f'M{a[0]},{a[1]} L{b[0]},{b[1]} L{c[0]},{c[1]} Z', arrow=False)
    tl, br = P(-1, -1), P(1, 1)
    s.rect(tl[0], tl[1], br[0] - tl[0], br[1] - tl[1], 'blue', 2)
    s.text((tl[0] + br[0]) / 2, (tl[1] + br[1]) / 2 + 4, 'the target', 12, INK, 'middle', bold=True)
    s.text(a[0] - 6, a[1] - 8, '0: (-1, -1)', 11, INK, 'end')
    s.text(b[0] + 8, b[1] + 4, '1: (-1, 3)', 11, INK)
    s.text(c[0] - 4, c[1] - 8, '2: (3, -1)', 11, INK, 'middle')
    tx = 420
    lines = [('One triangle, corners from gl_VertexIndex:', True), ('no vertex buffer, three vertices.', False), ('', False),
             ('The target is x and y from -1 to 1; the', False), ('triangle reaches 3, so its long edge passes', False),
             ('the corner (1, 1): every pixel is inside it.', False), ('', False),
             ('0, 1, 2 turn counter-clockwise on the screen:', False),
             ('a front face, kept by the default culling.', False)]
    for i, (t, bold) in enumerate(lines):
        if t:
            s.text(tx, 40 + i * 22, t, 12, INK, bold=bold)
    return s.html()


def frame_a():
    """Step 14: App A's frame, in the order it is recorded: one command buffer, one Submit."""
    return flow('l63-frame-a', [
        ('start', ['ExecuteIteration: one command buffer', 'begun, recorded, ended, submitted once']),
        ('do', ['the mosaic: UNDEFINED to GENERAL,', 'the layout a storage image is written in']),
        ('do', ['the pipeline bound; the mosaic\'s view', 'pushed as set 0: no pool, no set'], 'amber'),
        ('do', ['this frame\'s circles worked out', 'and pushed: 48 bytes, no buffer'], 'amber'),
        ('do', ['the dispatch: 32 x 32 groups,', 'one a tile']),
        ('do', ['the mosaic: GENERAL to TRANSFER_SRC;', 'this waits for the shader\'s stores']),
        ('do', ['the target: UNDEFINED to TRANSFER_DST;', 'the mosaic blitted over all of it']),
        ('end', ['the target: TRANSFER_DST to', 'FinalLayout(); then Submit']),
    ], main_w=420, side_w=0, size=12, total_w=600).html()


def frame_b():
    """Step 21: App B's frame, in the order it is recorded."""
    return flow('l63-frame-b', [
        ('start', ['ExecuteIteration: one command buffer', 'begun, recorded, ended, submitted once']),
        ('do', ['the compute pipeline, the set,', 'the seed pushed; one group of 64']),
        ('do', ['a barrier: the compute shader\'s', 'writes before the fragment\'s reads'], 'amber'),
        ('do', ['the target: UNDEFINED to', 'COLOR_ATTACHMENT_OPTIMAL']),
        ('do', ['the rendering begins: cleared', 'to 2E3440, to be stored']),
        ('do', ['the draw pipeline, viewport, scissor,', 'the set, the centre pushed'], 'amber'),
        ('do', ['one draw of 3 vertices:', 'every pixel finds its ring']),
        ('end', ['the rendering ends; the target to', 'FinalLayout(); then Submit']),
    ], main_w=420, side_w=0, size=12, total_w=600).html()
