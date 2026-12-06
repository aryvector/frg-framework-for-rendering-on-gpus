"""Lesson 34's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED = '#2D3748', '#718096', '#C53030'
GROUND, TOP = 170, 110          # height 0 and height 1, in the side views


def route():
    s = Svg(760, 92, 'l34-route')
    s.box(14, 22, 150, 50, ['Steps 1 to 8', 'the ray, measured'], 'purple', 12, bold_first=True)
    s.arrow(166, 47, 180, 47)
    s.box(182, 22, 120, 50, ['Step 9', 'the task'], 'grey', 12, bold_first=True)
    s.arrow(304, 47, 318, 47)
    s.box(320, 22, 240, 50, ['Steps 10 to 12', 'maths, numbers, your shader'], 'blue', 12, bold_first=True)
    s.arrow(562, 47, 576, 47)
    s.box(578, 22, 168, 50, ['Step 13', '10 of 10, 2 of 2, 1 of 1'], 'green', 12, bold_first=True)
    return s.html()


def _bricks(s, labels=True):
    s.line(20, GROUND, 740, GROUND, col=INK)
    s.rect(100, TOP, 260, GROUND - TOP, 'amber', rx=0)
    s.rect(420, TOP, 260, GROUND - TOP, 'amber', rx=0)
    if labels:
        s.text(230, TOP + 36, 'brick, height 1', 11, INK, 'middle')
        s.text(390, GROUND + 18, 'mortar', 11, INK, 'middle')
        s.text(550, TOP + 36, 'brick, height 1', 11, INK, 'middle')


def side():
    """Where the eye's ray meets a raised surface, against where it meets the flat one."""
    s = Svg(760, 250, 'l34-side')
    s.text(20, 22, 'seen from the side: the ray from the eye meets the raised brick before the flat surface', 13, INK, bold=True)
    _bricks(s)
    s.arrow(469, 32, 230, 170)                          # the eye's ray to P0: 104 px along for every 60 px of height
    s.text(475, 36, 'the eye', 11, INK)
    s.line(334, TOP, 334, GROUND, dashed=True, col=RED)   # the ray at height 1: x = 230 + 104
    s.text(230, GROUND + 18, 'P0: where the flat surface is', 11, INK, 'middle')
    s.text(326, TOP - 8, 'the point seen, at height 1', 11, RED, 'end')
    s.text(20, 208, 'Moving back up the ray from P0 to height h moves along the surface by along * h: along is the shift', 12, INK)
    s.text(20, 228, 'per unit of height, Vt.xy / Vt.z times kScale. Here h is 1, and the point seen is P0 + along.', 12, INK)
    return s.html()


def turn():
    """The two ways round: out of tangent space (Lesson 33) and into it (this lesson)."""
    s = Svg(760, 210, 'l34-turn')
    s.text(20, 22, 'the same three vectors, the two ways round', 13, INK, bold=True)
    s.box(20, 44, 340, 92, ['out of tangent space: Lesson 33', 'tn.x T + tn.y B + tn.z N', 'T, B, N are the columns:',
                            'tn.x of T, plus tn.y of B, plus tn.z of N'], 'blue', 12, bold_first=True)
    s.box(400, 44, 340, 92, ['into tangent space: this lesson', '(V · T, V · B, V · N)',
                             'T, B, N are the rows: the transpose,', 'how much of V lies along each'], 'green', 12, bold_first=True)
    s.text(20, 166, 'T, B and N are of length 1 and square to one another, so the transpose turns back what the matrix turns:', 12, INK)
    s.text(20, 186, 'the inverse of such an orthonormal matrix is its transpose. Where it is symmetric the two give the same answer.', 12, INK)
    return s.html()


def one():
    """One step: the height under P0 decides the shift, and where the flat point is mortar, nothing moves."""
    s = Svg(760, 250, 'l34-one')
    s.text(20, 22, 'one step: the height at P0 is taken for the height of the surface everywhere along the ray', 13, INK, bold=True)
    _bricks(s)
    s.arrow(590, 30, 392, 170)                          # a ray to a flat point in the mortar
    s.text(596, 36, 'the eye', 11, INK)
    s.line(477, TOP, 477, GROUND, dashed=True, col=RED)   # height 1 at x = 392 + 60 * 198 / 140
    s.text(464, TOP - 6, 'where the ray meets a brick', 11, RED, 'end')   # left of the line: the ray is to its right
    s.text(392, GROUND + 34, 'P0 in the mortar: h = 0, no shift', 11, INK, 'middle')
    s.text(20, 222, 'In the mortar one step reads h = 0, does not move, and draws mortar where the ray meets the next brick first.', 12, INK)
    s.text(20, 242, 'On a brick, near its edge towards the eye, the full shift can land past the brick, in the mortar.', 12, INK)
    return s.html()


def march():
    """The march: from height 1 down, the first step where the texel is at or above the ray."""
    s = Svg(760, 290, 'l34-march')
    s.text(20, 22, 'the march, in 4 steps here: the ray tested at heights 1, 0.75, 0.5, 0.25 and 0, from the top down', 13, INK, bold=True)
    _bricks(s, labels=False)
    s.line(300 + 104 * 1.6, GROUND - 96, 300, GROUND, dashed=True, col=SOFT)   # the ray: 104 px along per 60 px of height
    # each label above the left brick, ending just left of its own dot, with a leader line down to the dot
    for hgt, col, label, ly, ink in ((1.0, 'grey', 'step 0, height 1: mortar, 0 < 1: go on', 56, INK),
                                     (0.75, 'grey', 'step 1, height 0.75: mortar, 0 < 0.75: go on', 78, INK),
                                     (0.5, 'green', 'step 2, height 0.5: brick, 1 >= 0.5: stop', 100, RED)):
        x, y = 300 + 104 * hgt, GROUND - 60 * hgt
        s.rect(x - 4, y - 4, 8, 8, col, rx=4)
        s.line(x - 2, y - 5, x - 8, ly + 3, col=SOFT)
        s.text(x - 10, ly, label, 11, ink, 'end')
    s.text(300, GROUND + 18, 'P0', 11, INK, 'middle')
    s.text(20, 214, 'Each step lowers the ray by 1 / kSteps and moves it along the surface by along / kSteps, towards P0. The first', 12, INK)
    s.text(20, 234, 'texel at or above the ray is the one seen: here the ray met the brick\'s side between steps 1 and 2. With too', 12, INK)
    s.text(20, 254, 'few steps a step can pass a thin wall without testing a point inside it: Step 7 counts how often.', 12, INK)
    s.text(20, 274, 'Grey: tested, the ray still above the texel. Green: the step that stops.', 12, SOFT)
    return s.html()


def vt():
    """V and its three dot products at the front face's middle pixel, measured (Step 4)."""
    s = Svg(760, 200, 'l34-vt')
    s.text(20, 22, 'at the front face\'s middle pixel: V, and how much of it lies along T, B and N', 13, INK, bold=True)
    s.box(20, 50, 210, 70, ['V = camera − point', 'made unit length:', 'towards the eye'], 'grey', 12, bold_first=True)
    s.box(290, 40, 200, 28, ['V · T = 0.74, along u'], 'red', 12)
    s.box(290, 76, 200, 28, ['V · B = 0.36, along v'], 'green', 12)
    s.box(290, 112, 200, 28, ['V · N = 0.57, out'], 'blue', 12)
    s.arrow(231, 85, 288, 54)
    s.arrow(231, 85, 288, 90)
    s.arrow(231, 85, 288, 126)
    s.box(550, 60, 190, 60, ['Vt = (0.74, 0.36, 0.57)', 'the same V, in the surface\'s', 'own terms'], 'amber', 12, bold_first=True)
    s.arrow(491, 90, 548, 90)
    s.text(20, 168, 'Vt.xy is the part of V along the surface, Vt.z the part out of it: the shift per unit of height is', 12, INK)
    s.text(20, 188, 'Vt.xy / Vt.z, which is large when the eye looks along the surface and small when it looks straight at it.', 12, INK)
    return s.html()


def whole():
    """Step 10: the march as a loop, in words."""
    s = Svg(760, 500, 'l34-whole')
    x0, w, size, gap = 90, 490, 12, 34
    def bh(n): return 16 + (size + 4) * n
    rows = [('grey', ['before the loop', 'V, Vt and the shift for height 1; the derivatives of the', 'coordinate; i = 0'], True),
            ('blue', ['the ray\'s height at step i', '1 at the first step, 0 at the last'], True),
            ('blue', ['the height map under the ray', 'at the coordinate plus the shift times that height'], True),
            ('amber', ['at or above the ray?', 'has the ray gone into the bricks?'], True),
            ('grey', ['the next step', 'until i has reached kSteps: at height 0 every texel', 'is at or above the ray, so the march always stops'], True)]
    ys, y = [], 14
    for col, lines, bold in rows:
        ys.append(y)
        y += bh(len(lines)) + gap
    for i, (col, lines, bold) in enumerate(rows):
        s.box(x0, ys[i], w, bh(len(lines)), lines, col, size, bold_first=bold)
        if i + 1 < len(rows):
            s.arrow(x0 + w / 2, ys[i] + bh(len(lines)), x0 + w / 2, ys[i + 1] - 2)
    mid = lambda i: ys[i] + bh(len(rows[i][1])) / 2
    bottom = lambda i: ys[i] + bh(len(rows[i][1]))
    s.text(x0 + w / 2 + 8, bottom(3) + 21, 'no', 12, INK)
    sx, sw = 627, 125
    sy = mid(3) - bh(2) / 2
    s.box(sx, sy, sw, bh(2), ['stop: this height', 'is the one seen'], 'green', size)
    s.arrow(x0 + w, mid(3), sx - 2, mid(3))
    s.text(x0 + w + (sx - x0 - w) / 2, mid(3) - 6, 'yes', 12, INK, 'middle')
    ey = bottom(4) + gap
    s.box(540, ey, 210, bh(1), ['the colour: Shade of it'], 'green', size)
    s.arrow(sx + sw / 2, sy + bh(2), sx + sw / 2, ey - 2)
    lane = x0 - 30
    s.path(f'M{x0},{mid(4)} L{lane},{mid(4)} L{lane},{mid(1)} L{x0 - 2},{mid(1)}')
    s.text(lane - 6, (mid(1) + mid(4)) / 2, 'i + 1', 12, INK, 'end')
    return s.html()
