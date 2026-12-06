"""Lesson 08's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

def route():
    s = Svg(760, 92, 'l08-route')
    boxes = [(['Steps 1 to 5', 'the built-ins'], 'purple'), (['Step 6', 'the task'], 'purple'),
             (['Steps 7 and 8', 'triangle debug view'], 'blue'), (['Step 9', '6 of 6 checks'], 'green'),
             (['Step 10', 'a ball of your own'], 'amber')]
    for i, (lines, col) in enumerate(boxes):
        x = 6 + i * 151
        s.box(x, 22, 139, 50, lines, col, 12, bold_first=True)
        if i < len(boxes) - 1: s.arrow(x + 140, 47, x + 150, 47)
    return s.html()

def winding():
    """One triangle's corners in screen order, and the same triangle through a mirror."""
    s = Svg(760, 230, 'l08-winding')
    def tri(ox, pts, label, sub, col):
        a, b, c = [(ox + x, y) for x, y in pts]
        s.path(f'M{a[0]},{a[1]} L{b[0]},{b[1]} L{c[0]},{c[1]} Z', arrow=False)
        for n, (x, y) in enumerate([a, b, c]):
            s.box(x - 13, y - 13, 26, 26, [str(n)], col, 12, rx=13)
        s.text(ox + 120, 200, label, 13, '#1A202C', 'middle', bold=True)
        s.text(ox + 120, 220, sub, 12, '#4A5568', 'middle')
    tri(40, [(120, 40), (40, 170), (200, 170)], 'counter-clockwise: the front', 'gl_FrontFacing is true', 'green')
    s.arrow(330, 105, 420, 105)
    s.text(375, 92, 'x negated', 12, '#4A5568', 'middle')
    tri(480, [(120, 40), (200, 170), (40, 170)], 'clockwise: the back', 'gl_FrontFacing is false', 'red')
    return s.html()
