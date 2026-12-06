"""Lesson 43's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A'
N, F = 0.1, 1000.0


def route():
    s = Svg(760, 92, 'l43-route')
    s.box(10, 22, 200, 50, ['Steps 1 to 7', 'depth and floats, measured'], 'purple', 11, bold_first=True)
    s.arrow(211, 47, 227, 47)
    s.box(228, 22, 130, 50, ['Step 8', 'the task'], 'grey', 11, bold_first=True)
    s.arrow(359, 47, 375, 47)
    s.box(376, 22, 210, 50, ['Steps 9 to 11', 'maths, numbers, your shader'], 'blue', 11, bold_first=True)
    s.arrow(587, 47, 603, 47)
    s.box(604, 22, 146, 50, ['Step 12', '6 of 6 checks'], 'green', 11, bold_first=True)
    return s.html()


def curve():
    """Step 1: depth against distance on a log axis, standard and reversed."""
    s = Svg(760, 300, 'l43-curve')
    s.text(20, 22, 'depth against distance, near 0.1 and far 1000: the distance on a log axis', 13, INK, bold=True)
    x0, y0, w, h = 70, 240, 620, 180
    s.line(x0, y0, x0 + w, y0, col=INK)
    s.line(x0, y0, x0, y0 - h, col=INK)
    for k, lab in enumerate(['0.1', '1', '10', '100', '1000']):
        s.text(x0 + w * k / 4, y0 + 18, lab, 11, INK, 'middle')
    s.text(x0 + w, y0 + 34, 'distance', 11, SOFT, 'middle')
    for v in (0.0, 0.5, 1.0):
        s.text(x0 - 6, y0 - h * v + 4, f'{v:g}', 11, INK, 'end')
    for col, rev in ((RED, False), (GREEN, True)):
        pts = []
        for i in range(201):
            u = i / 200
            d = N * (F / N) ** u
            z = F / (F - N) * (1 - N / d)
            if rev: z = 1 - z
            pts.append(f'{x0 + w * u:.1f},{y0 - h * z:.1f}')
        s.parts.append(f'<polyline points="{" ".join(pts)}" fill="none" stroke="{col}" stroke-width="2"/>')
    s.text(x0 + w * 0.55, y0 - h * 0.80, 'standard: 0.9 by 1, 0.99 by 10', 11, RED)
    s.text(x0 + w * 0.32, y0 - h * 0.12, 'reversed: 0.1 by 1, 0.01 by 10', 11, GREEN)
    s.text(20, 286, 'On a straight axis the standard curve would reach 0.9 a thousandth of the way along: almost every value is near 1.', 12, INK)
    return s.html()


def floats():
    """Step 2: float32 values are dense near 0 and sparse near 1."""
    s = Svg(760, 210, 'l43-floats')
    s.text(20, 22, 'float32: as many values in every doubling, so they crowd near 0', 13, INK, bold=True)
    x0, x1, y = 40, 720, 110
    s.line(x0, y, x1, y, col=INK)
    for v, lab in ((0.0, '0'), (0.125, '1/8'), (0.25, '1/4'), (0.5, '1/2'), (1.0, '1')):
        x = x0 + (x1 - x0) * v
        s.line(x, y - 6, x, y + 6, col=INK)
        s.text(x, y + 24, lab, 11, INK, 'middle')
    # ticks: 8 values per doubling, drawn to show the spacing halving towards 0
    for e in range(1, 6):
        lo = 2.0 ** -e
        for k in range(8):
            v = lo + lo * k / 8
            x = x0 + (x1 - x0) * v
            s.line(x, y - 16, x, y - 4, col=BLUE)
    s.text(40, 150, 'Drawn with 8 values per doubling, down to 1/32 (float32 has 2^23 = 8,388,608): the gaps halve as the numbers do.', 12, INK)
    s.text(40, 170, 'Standard depth puts the far distances near 1, where the gaps are widest; reversed puts them near 0.', 12, INK)
    s.text(40, 190, 'A 24-bit depth buffer stores evenly spaced steps of 1 / (2^24 - 1): reversing does not help it.', 12, INK)
    return s.html()


def axes():
    """Step 4: how to read the picture."""
    s = Svg(760, 230, 'l43-axes')
    s.text(20, 22, 'the picture: two halves, each a map of distance (across) and separation (up)', 13, INK, bold=True)
    for x0, title in ((40, 'left half: standard depth'), (400, 'right half: reversed depth')):
        s.rect(x0, 44, 320, 140, 'grey')
        s.text(x0 + 160, 38 + 0, title, 11, INK, 'middle')
        s.text(x0, 200, '0.1', 11, INK, 'middle')
        s.text(x0 + 320, 200, '1000', 11, INK, 'middle')
        s.text(x0 + 160, 200, 'distance d, log axis', 11, SOFT, 'middle')
        s.text(x0 + 6, 60, 'eps 0.1', 10, INK)
        s.text(x0 + 6, 178, 'eps 1e-8', 10, INK)
    s.text(20, 222, 'A pixel is white when the depths of d and of d (1 + eps) differ: a depth buffer could tell the two surfaces apart.', 12, INK)
    return s.html()


def model():
    """Step 9: what one pixel of the picture works out, left to right."""
    s = Svg(760, 150, 'l43-model')
    s.text(20, 22, 'one pixel of the picture, from where it is to its colour', 13, INK, bold=True)
    boxes = [
        (['a pixel', 'x across, y down,', 'each 0 to 1'], 'grey'),
        (['its half', 'left: standard', 'right: reversed', 'u: 0 to 1 across it'], 'purple'),
        (['two surfaces', 'd from u, log axis', 'eps from y, up', 'at d and d (1 + eps)'], 'blue'),
        (['two depths', 'a + b / d, float32', "the half's own a, b"], 'blue'),
        (['the colour', 'white: they differ', 'black: the same'], 'green'),
    ]
    x, w, gap = 12, 134, 14
    for k, (lines, col) in enumerate(boxes):
        s.box(x, 40, w, 84, lines, col, 11, bold_first=True)
        if k < len(boxes) - 1:
            s.arrow(x + w + 1, 82, x + w + gap - 1, 82)
        x += w + gap
    s.text(20, 142, 'The two halves differ only in a and b: the distances and separations are the same, column for column.', 12, INK)
    return s.html()
