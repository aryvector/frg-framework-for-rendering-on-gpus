"""Lesson 54's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l54-route')
    boxes = [(150, ['Steps 1 to 6', 'sweeps, measured'], 'purple'), (84, ['Step 7', 'the judge'], 'grey'),
             (92, ['Step 8', 'the rules'], 'blue'), (92, ['Step 9', 'the bytes'], 'blue'), (92, ['Step 10', 'the extents'], 'blue'),
             (92, ['Step 11', 'the GPU'], 'green'), (70, ['Step 12', 'run'], 'green')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def axes():
    """Step 1: the sweep's four axes, multiplied."""
    s = Svg(760, 150, 'l54-axes')
    cols = [(['formats', '212', 'all 215 in the table but', 'the 3 combined', 'depth-stencil ones'], 'blue'),
            (['sizes', '8', '1 x 1 up to 256 x 256,', 'each for an edge'], 'green'),
            (['layers', '2', '1 and 6'], 'amber'),
            (['levels', '2', 'one, and the', 'whole chain'], 'purple')]
    x = 20
    for k, (lines, col) in enumerate(cols):
        s.box(x, 20, 150, 100, lines, col, 12, bold_first=True)
        if k < 3:
            s.text(x + 167, 75, 'x', 16, INK, 'middle', bold=True)
        x += 185
    s.text(380, 142, '212 x 8 x 2 x 2 = 6784 images: planned and checked in under 0.05 s, on the CPU', 12, INK, 'middle')
    return s.html()


def edges():
    """Step 2: the sizes, and the edge each is there for."""
    s = Svg(760, 260, 'l54-edges')
    rows = [('1 x 1', 'the smallest image: one block even when compressed'), ('3 x 5', 'odd sides: under a 4 x 4 block one way, over it the other'),
            ('4 x 4', 'exactly one block of the 4 x 4 formats'), ('13 x 7', 'odd sides, more than a block, not a multiple'),
            ('64 x 1', 'thin: its levels reach 1 row at once'), ('1 x 64', 'thin the other way'),
            ('256 x 4', 'wide and short: 1 row before 1 column'), ('256 x 256', 'the usual square, for comparison')]
    for k, (size, why) in enumerate(rows):
        y = 14 + k * 30
        s.box(20, y, 110, 24, [size], 'green', 12)
        s.text(150, y + 17, why, 12, INK)
    return s.html()


def sample_flow():
    """Step 11: the GPU round trip of one format."""
    return flow('l54-sample', [
        ('start', ['one format of the sample, 13 x 7, its whole chain, 2 layers']),
        ('if', ['does the device refuse to make it?', 'asked first, with Lesson 50\'s CheckImageSupport'], ['left out: not a failure'], 'grey', 'exit'),
        ('do', ['PlanUpload of it']),
        ('if', ['is the plan wrong?', 'a region is not its whole level, ends past', 'totalBytes, or breaks a copy rule'], ['a problem, kept by name;', 'not copied'], 'red', 'exit'),
        ('do', ['the image; a buffer of random bytes in, flushed; one out']),
        ('do', ['copy in with the plan\'s regions, transition,', 'copy out with the same']),
        ('do', ['invalidate; compare each level\'s bytes, at its offset;', 'the padding is not copied']),
        ('end', ['the validation layer watches every copy: the rules themselves']),
    ], main_w=450, side_w=230, size=12).html()


def levels():
    """Step 9: one D16_UNORM image's levels in the buffer, measured (renders/make.out 16-21); not to scale."""
    s = Svg(760, 170, 'l54-levels')
    parts = [('level 0', '13 x 7', 0, 182, 'blue', 210), ('pad', '', 182, 184, 'amber', 64),
             ('level 1', '6 x 3', 184, 220, 'blue', 130), ('level 2', '3 x 1', 220, 226, 'blue', 100),
             ('pad', '', 226, 228, 'amber', 64), ('level 3', '1 x 1', 228, 230, 'blue', 90)]
    x = 40
    for name, size, a, b, col, w in parts:
        s.box(x, 30, w, 52, [name, size] if size else [name, '2 bytes'], col, 12, bold_first=True)
        s.text(x, 100, str(a), 11, SOFT, 'middle')
        x += w
    s.text(x, 100, '230', 11, SOFT, 'middle')
    s.text(40, 18, 'the buffer, byte 0 to 230 (not to scale)', 12, INK)
    s.text(380, 130, 'each level starts at the end of the one before, rounded up to a multiple of 4:', 12, INK, 'middle')
    s.text(380, 150, '182 becomes 184, 226 becomes 228; totalBytes 230 = ImageBytes 226 + padding 4', 12, INK, 'middle')
    return s.html()


def floor():
    """Step 10: the levels of a 256 x 4 image, with MipExtent's floor of 1 and without it (bug 04)."""
    s = Svg(760, 190, 'l54-floor')
    right = [(256 >> k, max(1, 4 >> k)) for k in range(9)]
    wrong = [(256 >> k, 4 >> k) for k in range(9)]
    s.text(20, 22, 'MipExtent: halved, rounded down, never below 1', 12, INK, bold=True)
    s.text(20, 112, 'halved with >> and no floor: from level 3 on, no rows', 12, INK, bold=True)
    for k in range(9):
        x = 20 + k * 80
        s.box(x, 32, 74, 40, ['level %d' % k, '%d x %d' % right[k]], 'green', 11, bold_first=True)
        s.box(x, 122, 74, 40, ['level %d' % k, '%d x %d' % wrong[k]], 'red' if wrong[k][1] == 0 else 'green', 11, bold_first=True)
    s.text(380, 182, 'a square image reaches 1 x 1 on both sides together, so it never shows the difference', 12, SOFT, 'middle')
    return s.html()


def compare():
    """Step 11: the S8_UINT image of the sample, 13 x 7, 2 layers, the whole chain: the input and the output buffers,
    from renders/padding.out (the header's rule and mt19937 seeded 54); not to scale."""
    s = Svg(760, 250, 'l54-compare')
    parts = [('level 0', 0, 182, 190), ('pad', 182, 184, 76), ('level 1', 184, 220, 120), ('level 2', 220, 226, 104),
             ('pad', 226, 228, 76), ('level 3', 228, 230, 104)]
    pads_in = {182: ['pad', '240, 109'], 226: ['pad', '214, 120']}
    s.text(40, 18, 'in: random bytes, every byte of totalBytes 230', 12, INK, bold=True)
    s.text(40, 108, 'out: zeroed, then copied back with the same regions', 12, INK, bold=True)
    x = 40
    for name, a, b, w in parts:
        if name == 'pad':
            s.box(x, 26, w, 44, pads_in[a], 'amber', 12, bold_first=True)
            s.box(x, 116, w, 44, ['pad', '0, 0'], 'grey', 12, bold_first=True)
            s.text(x + w / 2, 182, 'skipped', 11, SOFT, 'middle')
        else:
            s.box(x, 26, w, 44, [name, '%d bytes' % (b - a)], 'blue', 12, bold_first=True)
            s.box(x, 116, w, 44, [name, 'same bytes'], 'green', 12, bold_first=True)
            s.text(x + w / 2, 182, 'compared', 11, INK, 'middle')
        s.text(x, 90, str(a), 11, SOFT, 'middle')
        x += w
    s.text(x, 90, '230', 11, SOFT, 'middle')
    s.text(380, 212, 'each level is compared at its offset, its bytes only: the pads are not copied,', 12, INK, 'middle')
    s.text(380, 232, 'so out keeps 0 there while in has random bytes, and a whole-buffer comparison would fail', 12, INK, 'middle')
    return s.html()
