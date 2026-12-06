"""Lesson 53's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l53-route')
    # Steps 8 to 11 in the colours of Step 1's kinds (kinds, judge_tests): exact green, the nearest blue, a bound amber.
    boxes = [(150, ['Steps 1 to 6', 'right answers'], 'purple'), (84, ['Step 7', 'the judge'], 'grey'),
             (92, ['Step 8', 'nearest'], 'blue'), (92, ['Step 9', 'the ends'], 'green'), (92, ['Step 10', 'a bound'], 'amber'),
             (92, ['Step 11', 'exact'], 'green'), (70, ['Step 12', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def kinds():
    """Step 1: three kinds of right answer."""
    s = Svg(760, 150, 'l53-kinds')
    cols = [(['Exact', 'counts, integers, bits:', 'equal, or wrong', 'HistogramOnGpu'], 'green'),
            (['The nearest', 'a rounded code: within 0.5', 'of the exact value, a hair more', 'TonemapToUnorm8'], 'blue'),
            (['Within a bound', 'float arithmetic: the error', 'the operations allow, worked out', 'MeanOnGpu'], 'amber')]
    for k, (lines, col) in enumerate(cols):
        s.box(20 + k * 245, 20, 230, 110, lines, col, 12, bold_first=True)
    return s.html()


def nearest():
    """Step 3: which codes a check accepts, for one exact value r = 100.7."""
    s = Svg(760, 210, 'l53-nearest')
    x0, unit, y = 80, 150, 70
    s.line(x0 - 40, y, x0 + 4 * unit + 40, y, col=INK)
    for k, code in enumerate(range(99, 104)):
        x = x0 + k * unit
        s.line(x, y - 8, x, y + 8, col=INK)
        s.text(x, y + 26, str(code), 12, INK, 'middle')
    rx = x0 + 1.7 * unit
    s.line(rx, y - 30, rx, y + 8, col=COL['red'][1])
    s.text(rx, y - 36, 'the exact value: 100.7', 12, COL['red'][1], 'middle')
    s.rect(x0 + 1.2 * unit, y - 6, 1.0 * unit, 12, 'blue')
    s.text(20, y + 62, 'within 0.5 of it: only 101, the nearest; truncating gives 100, and fails', 12, INK)
    s.rect(x0 + 1.0 * unit - 6, y + 80, 2.0 * unit + 12, 12, 'grey')
    s.text(20, y + 120, 'one code either way of 101: 100, 101 and 102 all pass, so the truncating shader passes too', 12, INK)
    return s.html()


def judge_tests():
    """Step 7: the four tests, grouped by the kind of right answer each checks (Step 1's three kinds, in its colours)."""
    s = Svg(760, 190, 'l53-tests')
    s.text(20, 22, "MyTests.cpp: four tests, grouped by the kind of right answer each checks (Step 1's three)", 13, INK, bold=True)
    groups = [(['Exact', 'TonemapToUnorm8: 0 and 255', 'at the ends (Step 9)', '·', 'HistogramOnGpu: every count', '(Step 11)'], 'green'),
              (['The nearest', 'TonemapToUnorm8: the', 'nearest code of 65536', 'values (Step 8)'], 'blue'),
              (['Within a bound', 'MeanOnGpu: within the bound', 'of a sum in order, 256', 'values (Step 10)'], 'amber')]
    for k, (lines, col) in enumerate(groups):
        s.box(20 + k * 245, 40, 230, 130, lines, col, 12, bold_first=True)
    return s.html()
