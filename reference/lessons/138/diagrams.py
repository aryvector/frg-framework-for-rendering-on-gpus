"""Lesson 138's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED, BLUE, GREEN, AMBER = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A', '#C05621'


def route():
    s = Svg(760, 92, 'l138-route')
    boxes = [(170, ['Steps 1 to 6', 'the average and its reset'], 'purple'), (80, ['Step 7', 'one file'], 'grey'),
             (120, ['Step 8', 'the reset'], 'blue'), (120, ['Step 9', 'the update'], 'blue'),
             (110, ['Step 10', 'the cost'], 'blue'), (80, ['Step 11', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def noise():
    """Step 5: the spread of the left half against the frames, measured, three ways."""
    s = Svg(760, 330, 'l138-noise')
    s.text(20, 18, 'the spread against the frames since the reset, 4 samples a frame, sky 1: make.out cases 1, 6 and 7', 12, INK, bold=True)
    x0, y0, w, h = 110, 260, 560, 210
    def X(n): return x0 + math.log2(n / 8) / 7 * w
    def Y(sd): return y0 - (math.log2(sd) - math.log2(0.004)) / (math.log2(0.08) - math.log2(0.004)) * h
    ax = x0 - 22                     # the axes start left of the first marks, so none sits on an axis
    s.line(ax, y0, x0 + w + 12, y0, col=SOFT)
    s.line(ax, y0, ax, y0 - h, col=SOFT)
    for n in (8, 32, 64, 256, 1024):
        s.line(X(n), y0, X(n), y0 + 5, col=SOFT)
        s.text(X(n), y0 + 18, f'{n:,}', 10, SOFT, 'middle')
    s.text(x0 + w / 2, y0 + 34, 'frames since the reset', 10, SOFT, 'middle')
    for sd in (0.005, 0.01, 0.02, 0.04, 0.08):
        s.line(ax - 5, Y(sd), ax, Y(sd), col=SOFT)
        s.text(ax - 8, Y(sd) + 4, f'{sd:g}', 10, SOFT, 'end')
    s.line(X(8), Y(0.149 / math.sqrt(8)), X(1024), Y(0.149 / math.sqrt(1024)), col=BLUE)
    s.line(X(8), Y(0.0497), X(1024), Y(0.0497), col=RED, dashed=True)
    # At the same frame count the marks stand side by side, so none hides another: the running average's on the left of
    # the count, the moving average's and the 8-bit history's on its right.
    for n, sd in ((8, 0.0525), (32, 0.0263), (64, 0.0187), (256, 0.0094), (1024, 0.0047)):
        s.rect(X(n) - 10, Y(sd) - 4, 8, 8, 'blue', rx=4)
    for n, sd in ((8, 0.0549), (32, 0.0496), (64, 0.0494), (256, 0.0500), (1024, 0.0502)):
        s.rect(X(n) + 2, Y(sd) - 4, 8, 8, 'red', rx=4)
    for n, sd in ((64, 0.0195), (256, 0.0137), (1024, 0.0137)):
        s.rect(X(n) + 2, Y(sd) - 4, 8, 8, 'amber', rx=1)
    s.text(X(8) + 30, Y(0.008), 'running average: 0.149 / sqrt(frames)', 11, BLUE)
    s.text(X(32), Y(0.0497) - 10, 'moving average, share 0.2: its noise floor, 0.0497', 11, RED)
    s.text(X(256) - 20, Y(0.0137) - 12, 'an 8-bit history: stuck at 0.0137', 11, AMBER)
    s.text(20, 318, 'Measured marks of the same frame count stand side by side: the running average left of it, the others right.', 10, SOFT)
    return s.html()

