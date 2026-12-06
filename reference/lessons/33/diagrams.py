"""Lesson 33's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED = '#2D3748', '#718096', '#C53030'


def route():
    s = Svg(760, 92, 'l33-route')
    s.box(14, 22, 150, 50, ['Steps 1 to 8', 'frames, measured'], 'purple', 12, bold_first=True)
    s.arrow(166, 47, 180, 47)
    s.box(182, 22, 120, 50, ['Step 9', 'the task'], 'grey', 12, bold_first=True)
    s.arrow(304, 47, 318, 47)
    s.box(320, 22, 240, 50, ['Steps 10 to 12', 'maths, numbers, your shader'], 'blue', 12, bold_first=True)
    s.arrow(562, 47, 576, 47)
    s.box(578, 22, 168, 50, ['Step 13', '7 of 7, and 5 of 5'], 'green', 12, bold_first=True)
    return s.html()


def decode():
    """What one texel of the map holds, and how it becomes a direction."""
    s = Svg(760, 210, 'l33-decode')
    s.text(20, 22, 'one texel of normalmap.png, at the right of the bump: rgb to a direction', 13, INK, bold=True)
    s.box(20, 44, 190, 60, ['stored', 'rgb (203, 130, 230)', '0 to 255 each'], 'grey', 12, bold_first=True)
    s.box(285, 44, 190, 60, ['read by texture()', '(0.796, 0.510, 0.902)', '0 to 1 each'], 'blue', 12, bold_first=True)
    s.box(550, 44, 190, 60, ['times 2, minus 1', '(0.592, 0.020, 0.804)', '-1 to 1 each'], 'green', 12, bold_first=True)
    s.arrow(211, 74, 283, 74)
    s.arrow(476, 74, 548, 74)
    s.text(20, 140, 'x leans along u (here +0.59: toward growing u), y along v, z straight out of the surface.', 12, INK)
    s.text(20, 160, 'A flat texel, (128, 128, 255), decodes to about (0, 0, 1): straight out, whatever way the surface faces.', 12, INK)
    s.text(20, 188, 'The directions are relative to the surface. On their own they are not yet directions in the world.', 12, SOFT)
    return s.html()


def frame():
    """The three vectors of the frame on this plane, and the rotation they make."""
    s = Svg(760, 260, 'l33-frame')
    s.text(20, 22, 'the frame on the plane, and what the matrix of T, B and N does to the map\'s normal', 13, INK, bold=True)
    s.box(20, 44, 220, 54, ['T: where u grows', 'on this plane +x'], 'red', 12, bold_first=True)
    s.box(20, 108, 220, 54, ['B: where v grows', 'on this plane +z'], 'green', 12, bold_first=True)
    s.box(20, 172, 220, 54, ['N: out of the surface', 'on this plane +y'], 'blue', 12, bold_first=True)
    s.box(320, 96, 180, 80, ['the turn', 'T times tn.x, plus', 'B times tn.y, plus', 'N times tn.z'], 'amber', 12,
          bold_first=True)
    s.arrow(241, 71, 318, 120)
    s.arrow(241, 135, 318, 136)
    s.arrow(241, 199, 318, 152)
    s.box(580, 106, 160, 60, ['n, in the world', 'normalized, then lit'], 'grey', 12, bold_first=True)
    s.arrow(501, 136, 578, 136)
    s.text(20, 250, 'The columns of the matrix are the three vectors: each component of tn says how much of each to take.', 12, INK)
    return s.html()


def solve():
    """The two equations the derivatives give, and what they are solved for."""
    s = Svg(760, 250, 'l33-solve')
    s.text(20, 22, 'from one pixel to the next, the position and the uv both change: two equations, two unknowns', 13, INK, bold=True)
    s.box(20, 44, 340, 56, ['across: dP/dx = dP/du × du/dx', '          + dP/dv × dv/dx'], 'grey', 12)
    s.box(20, 112, 340, 56, ['down:   dP/dy = dP/du × du/dy', '          + dP/dv × dv/dy'], 'grey', 12)
    s.box(400, 44, 340, 124, ['solved', 'det = du/dx × dv/dy − dv/dx × du/dy',
                              'dP/du = (dP/dx × dv/dy − dP/dy × dv/dx) / det', 'dP/dv = (dP/dy × du/dx − dP/dx × du/dy) / det'],
          'green', 12, bold_first=True)
    s.arrow(361, 106, 398, 106)
    s.text(20, 200, 'dP/du is the direction in which u grows: T before it is made unit length and square to N.', 12, INK)
    s.text(20, 220, 'The sign of det says which way uv turns on the screen: it is what keeps dP/du pointing where u grows', 12, INK)
    s.text(20, 238, 'when uv turns the other way (Step 7).', 12, INK)
    return s.html()


def hand():
    """cross(N, T) against dP/dv: the two directions B could take."""
    s = Svg(760, 220, 'l33-hand')
    s.text(20, 22, 'across T there are two directions; dP/dv says which one is B', 13, INK, bold=True)
    s.box(20, 44, 220, 52, ['N = +y, T = +x'], 'grey', 12)
    s.box(300, 44, 200, 52, ['N × T = −z'], 'amber', 12)
    s.box(560, 44, 180, 52, ['dP/dv = +z'], 'green', 12)
    s.arrow(241, 70, 298, 70)
    s.line(501, 70, 558, 70, dashed=True)
    s.text(508, 62, 'opposite', 11, RED)
    s.text(20, 130, '(N × T) · dP/dv is negative here, so the handedness is −1 and B = −(N × T) = +z.', 12, INK)
    s.text(20, 150, 'With B = N × T alone, B is −z: the map\'s +y, which means "toward growing v", turns the', 12, INK)
    s.text(20, 170, 'normal toward the far edge instead of the near one, and the bump\'s near and far sides swap.', 12, INK)
    s.text(20, 198, 'Which sign a mesh needs depends on how its uv run, so it is worked out, never assumed.', 12, SOFT)
    return s.html()


def whole():
    """Step 10: the frame, in the order it is worked out, in words."""
    return flow('l33-whole', [
        ('start', ['N, and the derivatives', 'how the point and the coordinate move, a pixel across and a pixel down']),
        ('do', ['dP/du and dP/dv', 'the two equations solved, each divided by det, its sign kept']),
        ('do', ['T', 'dP/du less its part along N, made unit length: where u grows']),
        ('do', ['B', 'across T, from N and T; its sign from dP/dv: where v grows'], 'amber'),
        ('do', ['n', 'the map\'s x, y and z times T, B and N, added, made unit length']),
        ('end', ['the colour', 'Lambert with n, as the lesson\'s light computes it']),
    ], main_w=560, side_w=150, size=12)


def mirror():
    """The frame on the plane, on its mirror image with the division by det, and without it."""
    s = Svg(760, 230, 'l33-mirror')
    s.text(20, 22, 'the frame from derivatives on the plane, on its mirror image (u\' = 1 - u), and there without det', 13, INK, bold=True)
    s.box(20, 44, 230, 92, ['the plane, as drawn', 'det > 0', 'T = +x, where u grows', 'B = +z, where v grows'], 'blue', 12, bold_first=True)
    s.box(265, 44, 230, 92, ['mirrored, divided by det', 'det < 0', 'T = -x, where u\' grows', 'B = +z, where v grows'], 'green', 12, bold_first=True)
    s.box(510, 44, 230, 92, ['mirrored, not divided', 'the sign of det lost', 'T = +x: wrong', 'B = -z: wrong as well'], 'red', 12, bold_first=True)
    s.text(20, 168, 'With the division, T follows u\' and the map\'s x keeps its meaning: the bump is lit as before.', 12, INK)
    s.text(20, 188, 'Without it, dP/du and dP/dv both take det\'s negative sign: dP/du stays +x, where u\' shrinks, and dP/dv', 12, INK)
    s.text(20, 208, 'becomes -z; the handedness, worked out from dP/dv, turns B round too. Left and right swap, and far and near.', 12, INK)
    return s.html()
