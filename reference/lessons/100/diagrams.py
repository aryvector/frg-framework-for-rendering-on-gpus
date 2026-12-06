"""Lesson 100's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l100-route')
    boxes = [(150, ['Steps 1 to 7', 'state at draw time'], 'purple'), (70, ['Step 8', 'the file'], 'grey'),
             (90, ['Step 9', 'support'], 'blue'), (100, ['Step 10', 'the mirror'], 'blue'),
             (100, ['Step 11', 'the record'], 'green'), (100, ['Step 12', 'six states'], 'green'), (70, ['Step 13', 'tests'], 'grey')]
    x = 8
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 7, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 8
    return s.html()


def static_dynamic():
    """Step 1: what a pipeline fixes, and what a draw sets."""
    s = Svg(760, 250, 'l100-static')
    s.text(20, 20, 'static: in the pipeline, one pipeline for each combination', 12, INK, bold=True)
    combos = ['BACK, CCW', 'BACK, CW', 'NONE, CCW', 'NONE, CW']
    for k, c in enumerate(combos):
        s.box(20 + k * 120, 32, 110, 40, ['pipeline', c], 'grey', 11)
    s.text(520, 56, '4 pipelines (Step 3)', 12, INK)
    s.text(20, 112, 'dynamic: listed in the pipeline, set by the command buffer before each draw', 12, INK, bold=True)
    s.box(20, 124, 140, 40, ['one pipeline', 'cull, front dynamic'], 'blue', 11)
    s.arrow(162, 144, 196, 144)
    s.box(198, 124, 160, 40, ['vkCmdSetCullMode', 'vkCmdSetFrontFace'], 'amber', 11)
    s.arrow(360, 144, 394, 144)
    s.box(396, 124, 80, 40, ['draw'], 'green', 12)
    s.text(490, 148, 'the same pixels (Steps 2 and 3)', 12, INK)
    s.text(20, 200, 'A dynamic value lives in the command buffer: set before or after the bind, it counts for the draws after it', 12, INK)
    s.text(20, 220, 'in that command buffer, until a pipeline that has the state static is bound (Step 5), and for none in another.', 12, INK)
    return s.html()


def mirror():
    """Steps 2 and 10: a mirror reverses the order of a triangle's corners on the screen. Triangle A as the measuring
    shader places it (corner 0 top left, 1 top right, 2 below: y points down on the screen), then with x times -1."""
    s = Svg(760, 270, 'l100-mirror')
    def tri(x0, labels, mirrored):
        pts = [(x0 + 40, 60), (x0 + 140, 60), (x0 + 90, 150)]
        if mirrored:
            pts = [(2 * (x0 + 90) - x, y) for x, y in pts]
        d = 'M {} {} L {} {} L {} {} Z'.format(*pts[0], *pts[1], *pts[2])
        s.path(d, arrow=False)
        for (x, y), l in zip(pts, labels):
            s.text(x + (-14 if x < x0 + 90 else 6 if x > x0 + 90 else -4), y + (18 if y > 100 else -6), l, 13, INK, bold=True)
        # the way round 0, 1, 2 goes: three quarters of a circle, its arrow head where it ends
        cx, cy, r = x0 + 90, 88, 16
        if mirrored:   # counter-clockwise on the screen: from the top, round by the left, to the right
            s.path(f'M {cx} {cy - r} A {r} {r} 0 1 0 {cx + r} {cy}')
        else:          # clockwise on the screen: from the top, round by the right, to the left
            s.path(f'M {cx} {cy - r} A {r} {r} 0 1 1 {cx - r} {cy}')
    tri(20, ['0', '1', '2'], False)
    s.text(30, 190, 'A: 0, 1, 2 go clockwise', 12, INK, bold=True)
    s.text(30, 208, 'on the screen', 12, INK)
    s.arrow(250, 105, 300, 105)
    s.text(232, 95, 'x times -1', 11, SOFT)
    tri(310, ['0', '1', '2'], True)
    s.text(320, 190, 'mirrored: the same corners', 12, INK, bold=True)
    s.text(320, 208, 'go counter-clockwise', 12, INK)
    s.text(560, 90, 'Mirrors(transform):', 12, INK, bold=True)
    s.text(560, 110, 'det of the upper 3 x 3 < 0', 12, INK)
    s.text(560, 140, 'FrontFaceFor(front, true):', 12, INK, bold=True)
    s.text(560, 160, 'the other front face', 12, INK)
    s.text(20, 240, 'Step 2 measured, culling the back: front CCW culled A; mirrored, A was drawn, and culled again with front CW.', 12, INK)
    return s.html()


def determinant():
    """Step 10: the letters of the determinant, in the column-major matrix m."""
    s = Svg(760, 210, 'l100-determinant')
    s.text(20, 20, 'the upper 3 x 3 of m, element (row r, column c) at m[c * 4 + r]', 12, INK, bold=True)
    names = [['a', 'b', 'c'], ['d', 'e', 'f'], ['g', 'h', 'i']]
    for r in range(3):
        for c in range(3):
            s.box(20 + c * 84, 34 + r * 46, 78, 40, [names[r][c], f'm[{c * 4 + r}]'], 'amber' if r == 0 else 'grey', 12, bold_first=True)
    s.text(300, 52, 'row 0: a b c, the first row; m[0], m[4], m[8]', 12, INK)
    s.text(300, 98, 'row 1: d e f; m[1], m[5], m[9]', 12, INK)
    s.text(300, 144, 'row 2: g h i; m[2], m[6], m[10]', 12, INK)
    s.text(20, 190, 'its determinant, expanded along the first row (the hint has the expansion); below 0, the transform mirrors', 12, INK, bold=True)
    return s.html()


def tracker_record():
    """Step 11: two inputs change the record, in any order, as often as the command buffer records them."""
    s = Svg(760, 186, 'l100-record')
    s.box(20, 20, 290, 50, ['Set(state)', 'a value now set, and set since the bind'], 'blue', 12, bold_first=True)
    s.box(20, 96, 290, 58, ['BindPipeline(dynamic)', 'the new pipeline\'s dynamic states; values it', 'fixes no longer valid; nothing set since it'], 'blue', 11, bold_first=True)
    s.arrow(312, 45, 376, 72)
    s.arrow(312, 125, 376, 98)
    s.box(378, 56, 190, 58, ['the record', 'what is bound, what is', 'valid, what was set since'], 'amber', 12, bold_first=True)
    s.arrow(570, 85, 600, 85)
    s.box(602, 60, 140, 50, ['CheckDraw()', 'before a draw'], 'green', 12, bold_first=True)
    s.text(20, 176, 'Set and BindPipeline come in any order, as often as the command buffer records them.', 11, SOFT)
    return s.html()


def tracker():
    """Step 11: what a draw checks, in CheckDraw's order."""
    return flow('l100-tracker', [
        ('start', ['CheckDraw(): what is wrong with a draw recorded now']),
        ('if', ['no pipeline bound?', 'then nothing else can be checked'], ['"no pipeline is bound",', 'and nothing else'], 'red', 'exit'),
        ('if', ['a dynamic state of the bound pipeline', 'with no valid value?'], ['its name, "has no value set",', 'and its VUID: 07831, 07832,', '07840 to 07845'], 'red', 'join'),
        ('if', ['a state set since the bind', 'that the pipeline has static?'], ['its name, "was set, but ...',
         'static" (08608)'], 'red', 'join'),
        ('end', ['the problems found; empty: the draw may be recorded']),
    ], main_w=450, side_w=230, size=12).html()
