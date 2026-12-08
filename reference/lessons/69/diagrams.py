"""Lesson 69's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l69-route')
    boxes = [(140, ['Steps 1 to 6', 'measured and read'], 'purple'), (72, ['Step 7', 'the file'], 'grey'),
             (92, ['Step 8', 'the event'], 'green'), (92, ['Step 9', 'commands'], 'green'), (92, ['Step 10', 'the check'], 'green'),
             (92, ['Step 11', 'the plan'], 'green'), (70, ['Step 12', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def split():
    """Step 1: one barrier, and the same barrier split by an event around other work."""
    s = Svg(760, 230, 'l69-split')
    s.text(20, 20, 'one barrier: X waits too, though it touches nothing W wrote', 12, INK, bold=True)
    row = [('W writes A', 'blue'), ('barrier on A', 'amber'), ('X writes B', 'grey'), ('R reads A', 'blue')]
    for k, (t, c) in enumerate(row):
        s.box(20 + k * 180, 34, 160, 34, [t], c, 12)
        if k:
            s.arrow(20 + k * 180 - 18, 51, 20 + k * 180 - 2, 51)
    s.text(20, 110, 'split: the set after W, the wait before R; X runs between, waiting for nothing', 12, INK, bold=True)
    row2 = [('W writes A', 'blue'), ('set the event', 'amber'), ('X writes B', 'grey'), ('wait for it', 'amber'), ('R reads A', 'blue')]
    for k, (t, c) in enumerate(row2):
        s.box(20 + k * 146, 124, 130, 34, [t], c, 12)
        if k:
            s.arrow(20 + k * 146 - 14, 141, 20 + k * 146 - 2, 141)
    s.path('M231,160 L231,180 L523,180 L523,160')
    s.text(377, 198, 'the same dependency info, both halves', 11, SOFT, 'middle')
    s.text(20, 222, 'The set\'s first half: work before it, in its source stages. The wait\'s: work after it, in its destination stages.', 12, INK)
    return s.html()


def plan():
    """Step 6: PlanSplits on four passes, in the order a, b, c, d: each edge as a bar from its writer to its reader."""
    s = Svg(760, 230, 'l69-plan')
    s.text(20, 20, 'the order a, b, c, d; an edge that can be split: set after its writer, wait before its reader', 12, INK, bold=True)
    names = ['a: writes 0', 'b: writes 1', 'c: reads 0', 'd: reads 1, 0']
    x0, cw = 170, 145
    for k, t in enumerate(names):
        s.box(x0 + k * cw + 4, 34, cw - 8, 34, [t], 'blue', 12)
    edges = [('a to c, on 0', 0, 2, 'b runs between, not touching 0: split', 'amber'),
             ('b to d, on 1', 1, 3, 'c runs between, not touching 1: split', 'amber'),
             ('a to d, on 0', 0, 3, 'c, between, reads 0: one barrier, before d', 'grey')]
    for k, (label, w, r, why, col) in enumerate(edges):
        y = 86 + k * 40
        s.text(20, y + 18, label, 12, INK)
        s.box(x0 + w * cw + 4, y, (r - w + 1) * cw - 8, 26, [why], col, 11)
    s.text(20, 216, 'One barrier, not split: nothing between the two, or a pass between that uses the resource.', 12, INK)
    return s.html()
