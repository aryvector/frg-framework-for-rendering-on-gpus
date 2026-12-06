"""Lesson 134's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A'


def route():
    s = Svg(760, 92, 'l134-route')
    boxes = [(150, ['Steps 1 to 6', 'the loop, measured'], 'purple'), (80, ['Step 7', 'one file'], 'grey'),
             (120, ['Step 8', 'the camera ray'], 'blue'), (130, ['Step 9', 'loop and furnace'], 'blue'),
             (110, ['Step 10', 'the plan'], 'blue'), (80, ['Step 11', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def loop():
    """Steps 1 and 9: the bounce loop, and the test's numbers through it."""
    s = Svg(760, 330, 'l134-loop')
    s.box(10, 40, 150, 50, ['the camera ray', 'T = (1, 1, 1), L = 0'], 'blue', 12, bold_first=True)
    s.box(200, 40, 150, 50, ['step k', 'what did it find?'], 'purple', 12, bold_first=True)
    s.box(400, 14, 356, 44, ['a wall: L gains T × its emission,', 'then T dims by its albedo; the next ray'], 'green', 12)
    s.box(400, 68, 356, 30, ['nothing: L gains T × the sky; the path is over'], 'grey', 12)
    s.box(400, 108, 356, 30, ['a wall, k = maxBounces: L gains T × its emission; over'], 'amber', 11)
    s.arrow(160, 65, 198, 65)
    s.arrow(350, 58, 398, 40)
    s.arrow(350, 70, 398, 83)
    s.arrow(350, 82, 398, 120)
    s.path('M575,14 C575,0 275,0 275,38')
    s.text(262, 22, 'k + 1', 10, SOFT, 'end')
    s.text(10, 168, 'T, the throughput: how much of whatever light the path finds next still reaches the camera.', 12, INK)
    s.text(10, 192, "The test '0 bounces is what the camera sees directly': three walls, each emitting 1 and reflecting 0.5.", 12, INK, bold=True)
    cols = [(10, 'step 0'), (200, 'step 1'), (390, 'step 2')]
    for k, (x, name) in enumerate(cols):
        t_in = 0.5 ** k
        l_out = sum(0.5 ** j for j in range(k + 1))
        s.box(x, 206, 170, 70, [name, f'L += {t_in:g} × 1: L = {l_out:g}', f'T = {t_in:g} × 0.5 = {t_in * 0.5:g}'],
              'green', 12, bold_first=True)
        if k:
            s.arrow(x - 18, 241, x - 2, 241)
    s.box(580, 206, 170, 70, ['maxBounces 0: 1', 'maxBounces 1: 1.5', 'maxBounces 2: 1.75'], 'grey', 12)
    s.text(10, 304, 'Emission is added before the albedo multiplies: a wall\'s own light is not dimmed by the wall.', 12, INK)
    s.text(10, 322, 'At most maxBounces + 1 steps count: 0 bounces is the first wall alone.', 12, INK)
    return s.html()


def camera():
    """Steps 2 and 8: the camera ray, from the side and from the front."""
    s = Svg(760, 330, 'l134-camera')
    s.text(20, 18, 'from the side: the image one unit in front of the camera', 12, INK, bold=True)
    ex, ey, px = 40, 160, 300
    half = 110
    s.line(px, ey - half, px, ey + half, col=BLUE)
    s.rect(ex - 6, ey - 6, 12, 12, 'grey', rx=6)
    s.arrow(ex + 6, ey, px - 2, ey)
    s.arrow(ex + 6, ey - 2, px - 2, ey - half + 2)
    s.line(ex, ey, px, ey + half, dashed=True)
    s.text(170, ey + 16, 'forward: 1 unit', 11, SOFT, 'middle')
    s.text(px + 8, ey - half + 4, 'v = 1: the top edge,', 11, BLUE)
    s.text(px + 8, ey - half + 18, 'tan(fov / 2) up; row 0', 11, BLUE)
    s.text(px + 8, ey + 4, 'v = 0: the centre', 11, BLUE)
    s.text(px + 8, ey + half, 'v = -1: the bottom edge', 11, BLUE)
    s.text(ex + 70, ey - 10, 'fov / 2', 11, SOFT)
    s.text(20, 312, 'v: 1 at the top edge, -1 at the bottom edge, then times tan(fov / 2)', 12, INK)
    s.text(470, 18, 'from the front: a 4 x 2 image', 12, INK, bold=True)
    gx, gy, cw = 470, 70, 66
    for j in range(2):
        for i in range(4):
            s.rect(gx + i * cw, gy + j * cw, cw, cw, 'blue' if (i, j) == (2, 0) else 'grey', rx=2)
    s.rect(gx + 2 * cw + 0.5 * cw - 3, gy + 0.5 * cw - 3, 6, 6, 'red', rx=3)
    s.rect(gx + 2 * cw + 0.25 * cw - 3, gy + 0.75 * cw - 3, 6, 6, 'green', rx=3)
    s.text(gx, gy - 8, 'column 0 on the left, row 0 at the top', 11, SOFT)
    s.text(gx, gy + 2 * cw + 22, 'pixel (2, 0): red, jitter (0.5, 0.5), its centre;', 11, INK)
    s.text(gx, gy + 2 * cw + 38, 'green, jitter (0.25, 0.75)', 11, INK)
    s.text(gx, gy + 2 * cw + 62, 'u: -1 at the left edge, 1 at the right,', 11, INK)
    s.text(gx, gy + 2 * cw + 78, 'times tan(fov / 2) × width / height', 11, INK)
    s.text(gx, gy + 2 * cw + 102, 'direction: forward + u of right + v of', 11, INK)
    s.text(gx, gy + 2 * cw + 118, '  the true up, made unit length', 11, INK)
    return s.html()


def furnace():
    """Steps 3 and 9: the furnace's series, the measured frame's numbers, per channel."""
    s = Svg(760, 300, 'l134-furnace')
    s.text(20, 18, 'every wall emits E = 0.2 and reflects a = (0.8, 0.5, 0.2); 4 bounces: E + aE + a²E + a³E + a⁴E', 12, INK, bold=True)
    x0, y0, scale, bw = 90, 250, 300, 90
    s.line(x0 - 10, y0, 700, y0, col=SOFT)
    for v in (0.0, 0.2, 0.4, 0.6):
        s.text(x0 - 16, y0 - v * scale + 4, f'{v:.1f}', 10, SOFT, 'end')
    cols = ['blue', 'green', 'amber', 'purple', 'red']
    for c, (name, a) in enumerate((('red', 0.8), ('green', 0.5), ('blue', 0.2))):
        x = x0 + 20 + c * 200
        y = y0
        total = 0.0
        for k in range(5):
            part = 0.2 * a ** k
            total += part
            h = part * scale
            s.rect(x, y - h, bw, h, cols[k], rx=0)
            if h >= 12:
                s.text(x + bw / 2, y - h / 2 + 4, f'a{"⁰¹²³⁴"[k]}E = {part:.4g}', 10, INK, 'middle')
            y -= h
        exact = 0.2 * (1 - a ** 5) / (1 - a)
        s.text(x + bw / 2, y - 8, f'{exact:.4f}: {round(exact * 255)} of 255', 11, INK, 'middle', bold=True)
        s.text(x + bw / 2, y0 + 16, f'{name}, a = {a}', 11, SOFT, 'middle')
    s.text(20, 290, 'The formula: E (1 - a⁵) / (1 - a). Where a is 1 it divides 0 by 0; the sum is then E x 5.', 12, INK)
    return s.html()
