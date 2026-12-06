"""Lesson 64's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l64-route')
    boxes = [(160, ['Steps 1 to 7', 'sort, compact, measure'], 'purple'), (84, ['Step 8', 'the files'], 'grey'),
             (190, ['Steps 9 to 14', 'App A, the sparks'], 'blue'), (190, ['Steps 15 to 20', 'App B, the bars'], 'green'),
             (76, ['Step 21', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def split():
    """Step 1: one stable split by bit 0, on the first 8 keys of group 0."""
    keys = [0, 4, 1, 5, 2, 6, 3, 0]
    s = Svg(760, 250, 'l64-split')
    s.text(20, 22, 'the first 8 keys of group 0, split by bit 0: the even keys first, in order, then the odd, in order', 12, INK, bold=True)
    s.text(20, 62, 'keys', 12, INK, bold=True)
    for p, k in enumerate(keys):
        s.box(140 + p * 76, 42, 66, 32, [str(k)], 'green' if k % 2 == 0 else 'amber', 12)
    zeros = [k for k in keys if k % 2 == 0]
    ones = [k for k in keys if k % 2 == 1]
    s.text(20, 142, 'after', 12, INK, bold=True)
    for i, k in enumerate(zeros + ones):
        s.box(140 + i * 76, 122, 66, 32, [str(k)], 'green' if k % 2 == 0 else 'amber', 12)
    s.text(20, 186, 'A key whose bit is 0 goes to the number of keys before it whose bit is 0; a key whose bit is 1, after', 12, INK)
    s.text(20, 206, 'all of those, plus the keys before it whose bit is 1. Lesson 63\'s compaction for the zeros; the ones\'', 12, INK)
    s.text(20, 226, 'places follow from the same count, with no second ballot.', 12, INK)
    return s.html()


def passes():
    """Step 2: three passes, lowest bit first, on four keys."""
    s = Svg(760, 220, 'l64-passes')
    rows = [('the keys', [5, 2, 6, 3]), ('by bit 0', [2, 6, 5, 3]), ('by bit 1', [5, 2, 6, 3]), ('by bit 2', [2, 3, 5, 6])]
    for r, (label, ks) in enumerate(rows):
        y = 20 + r * 44
        s.text(20, y + 20, label, 12, INK, bold=True)
        for i, k in enumerate(ks):
            s.box(140 + i * 90, y, 80, 30, [f'{k} = {k:03b}'], 'blue' if r < 3 else 'green', 11)
    s.text(20, 204, 'Each pass keeps the order the last pass left, among keys equal in its bit. After the highest bit: sorted.', 12, INK)
    return s.html()


def one_pass():
    """Step 18: one pass of the split, and its two barriers, in words (no lines of the answer). Drawn in the left 350
    units of 600, so that a phone, which shows such a figure at least 600 px wide, shows it whole."""
    return flow('l64-one-pass', [
        ('start', ['each invocation reads the key', 'at its place, and the place', 'that key came from']),
        ('do', ['a ballot of "its bit is 0";', 'its exclusive bit count; the', 'subgroup\'s count to shared memory'], 'blue'),
        ('do', ['barrier: every key read and', 'every count written, before', 'any key moves'], 'amber'),
        ('do', ['from the counts: the zeros before', 'this place, and all the zeros;', 'a one goes after all the zeros']),
        ('do', ['the key and where it came from,', 'written at its new place; then', 'barrier: every key moved'], 'amber'),
        ('end', ['the next pass reads the new order']),
    ], main_w=310, side_w=0, size=12, total_w=600).html()


def dispatch():
    """Step 5: a compaction across a whole dispatch, a subgroup at a time, in order. In words, no lines of the answer.
    Drawn in the left 350 units of 600, so that a phone shows it whole."""
    return flow('l64-dispatch', [
        ('start', ['every invocation: its spark', 'moved, and kept or not']),
        ('do', ['a ballot of kept, taken by every', 'invocation of the subgroup,', 'before any if: one mask in each'], 'blue'),
        ('do', ['its exclusive bit count: its', 'place in the subgroup; the bit', 'count: the subgroup\'s total'], 'blue'),
        ('do', ['the elected invocation: one', 'atomic add of the total on the', 'list\'s count; it returns the base'], 'amber'),
        ('do', ['the base broadcast from the', 'elected invocation to all', 'of the subgroup'], 'blue'),
        ('end', ['if kept: its spark written at', 'base plus its place']),
    ], main_w=310, side_w=0, size=12, total_w=600).html()


def ring():
    """Step 10: the ring of two lists: frame f reads list SlotFor(f) and writes list SlotFor(f + 1)."""
    s = Svg(760, 210, 'l64-ring')
    s.text(20, 22, 'two lists, a ring of 2: each frame reads the list the frame before wrote, and writes the other', 12, INK, bold=True)
    s.text(20, 64, 'list 0', 12, INK, bold=True)
    s.text(20, 144, 'list 1', 12, INK, bold=True)
    for f in range(4):
        x = 110 + f * 160
        s.text(x + 60, 100, f'frame {f}', 12, INK, anchor='middle', bold=True)
        r, w = f % 2, (f + 1) % 2
        s.box(x, 44 if r == 0 else 124, 120, 32, ['read'], 'blue', 12)
        s.box(x, 44 if w == 0 else 124, 120, 32, ['emptied, written', 'then drawn'], 'amber', 11)
        if f < 3:
            y = 76 if w == 0 else 124
            s.arrow(x + 120, 60 if w == 0 else 140, x + 159, 60 if w == 0 else 140, dashed=True)
    s.text(20, 192, 'Frame f reads SlotFor(f) and writes SlotFor(f + 1): what one frame writes, the next reads. Set s is for the frame that reads list s.', 11, SOFT)
    return s.html()


def frame_a():
    """Step 12 and 13: App A's frame, in the order it is recorded: one command buffer, one Submit."""
    return flow('l64-frame-a', [
        ('start', ['ExecuteIteration: one command buffer', 'begun, recorded, ended, submitted once']),
        ('do', ['read = SlotFor(frame), written =', 'SlotFor(frame + 1)']),
        ('do', ['a barrier: the frame before\'s use', 'of the lists, before this frame\'s'], 'amber'),
        ('do', ['the written list emptied:', 'vkCmdFillBuffer with 0']),
        ('do', ['a barrier: the fill before the', 'compute shader reads and adds'], 'amber'),
        ('do', ['the compaction: pipeline, set of', 'the list read, the frame pushed,', '65 groups'], 'blue'),
        ('do', ['a barrier: the compute shader\'s', 'writes before the vertex shader\'s reads'], 'amber'),
        ('do', ['the rendering: cleared to the sky,', '8192 points from the written list']),
        ('end', ['the target to FinalLayout();', 'then Submit']),
    ], main_w=420, side_w=0, size=12, total_w=600).html()


def disc():
    """Step 14: a point of size 5 at a pixel's middle: the 25 pixels it covers, the 4 corners its disc leaves out."""
    s = Svg(760, 230, 'l64-disc')
    s.text(20, 22, 'one spark: a point of size 5, its middle at the middle of a pixel', 12, INK, bold=True)
    for dy in range(-2, 3):
        for dx in range(-2, 3):
            x, y = 40 + (dx + 2) * 34, 40 + (dy + 2) * 34
            pc = (0.5 + dx / 5, 0.5 + dy / 5)
            out = ((pc[0] - 0.5) ** 2 + (pc[1] - 0.5) ** 2) ** 0.5 > 0.5
            s.box(x, y, 32, 32, ['' if not out else 'x'], 'grey' if out else ('amber' if (dx, dy) == (0, 0) else 'green'), 11)
    lines = [('gl_PointCoord: (0.5, 0.5) at the middle, 0 and 1 at the edges', True),
             ('a pixel 2 to the side: 0.5 + 2 / 5 = 0.9 across, 0.4 from the middle: kept', False),
             ('a corner, 2 across and 2 down: (0.9, 0.9), 0.57 from the middle:', False),
             ('more than 0.5, discarded (x): the sky shows there', False),
             ('', False),
             ('No pixel\'s middle is on the square\'s edge: the size is odd and the', False),
             ('point is at a pixel\'s middle, so the edges fall between pixels', False),
             ('(Lesson 23, Step 1: a middle on the edge is a GPU\'s own choice).', False)]
    for i, (t, bold) in enumerate(lines):
        if t:
            s.text(230, 50 + i * 22, t, 12, INK, bold=bold)
    return s.html()


def bands():
    """Step 17: the picture: nine bands, and the rows of one band."""
    s = Svg(760, 230, 'l64-bands')
    s.text(20, 22, 'the picture, 512 x 468: nine bands of 52 rows, one for each state of the sort', 12, INK, bold=True)
    labels = ['band 0: the bars as given', 'band 1: after the pass by bit 0', 'band 2: after bit 1', '...', 'band 8: after bit 7, sorted']
    for i, t in enumerate(labels):
        s.box(20, 36 + i * 30, 300, 26, [t], 'blue' if i < 4 else 'green', 11)
    s.text(360, 50, 'one band, 52 rows:', 12, INK, bold=True)
    s.box(360, 60, 360, 70, ['rows 0 to 47: the bars, each 4 to 48 pixels tall,', 'standing on row 47, in the colour of its key'], 'amber', 11)
    s.box(360, 134, 360, 26, ['rows 48 and 49: the place it came from, a grey'], 'grey', 11)
    s.box(360, 164, 360, 26, ['rows 50 and 51: the background'], 'grey', 11)
    s.text(20, 216, 'Bar i fills columns 2i and 2i + 1. The picture is blitted onto the target at (0, 22).', 11, SOFT)
    return s.html()


def check():
    """Step 20: when the check runs: frame 0 sorts, frame 1 reads back what frame 0 wrote, after its fence."""
    s = Svg(760, 170, 'l64-check')
    s.box(20, 40, 220, 50, ['frame 0', 'sort; frame grey; Submit'], 'blue', 11, bold_first=True)
    s.box(270, 40, 200, 50, ['the framework waits', 'for frame 0\'s fence'], 'grey', 11)
    s.box(500, 40, 240, 50, ['frame 1: first the check', 'then sort again; frame green or red'], 'green', 11, bold_first=True)
    s.arrow(241, 65, 269, 65)
    s.arrow(471, 65, 499, 65)
    s.text(20, 120, 'The check reads the sorted buffer after a barrier to the host (recorded in frame 0) and the fence: then', 12, INK)
    s.text(20, 140, 'the bytes are frame 0\'s. Frame 1\'s capture shows the verdict: RunApps runs --frames 2.', 12, INK)
    return s.html()
