"""Lesson 129's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A'


def route():
    s = Svg(760, 92, 'l129-route')
    boxes = [(170, ['Steps 1 to 6', 'the rays, measured'], 'purple'), (80, ['Step 7', 'one file'], 'grey'),
             (120, ['Step 8', 'the offset'], 'blue'), (110, ['Step 9', 'the lift'], 'blue'),
             (110, ['Step 10', 'ray and lights'], 'blue'), (90, ['Step 11', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def spacing():
    """Step 1: the floats near 1,024, 16,384 and 65,536, drawn to one scale, against a tmin of 0.001."""
    s = Svg(760, 250, 'l129-spacing')
    s.text(20, 18, 'the floats around three magnitudes, on one scale: each tick is a float, 0.02 of the world is 600 px', 12, INK, bold=True)
    rows = [('near 1,024', 0.0001220703125), ('near 16,384', 0.001953125), ('near 65,536', 0.0078125)]
    x0, scale = 140, 600 / 0.02                         # 0.02 world units across the line
    for r, (name, step) in enumerate(rows):
        y = 60 + r * 50
        s.text(20, y + 4, name, 11, INK, bold=True)
        s.line(x0, y, x0 + 600, y, col=SOFT)
        k = 0
        while k * step <= 0.02 + 1e-12:
            x = x0 + k * step * scale
            s.line(x, y - 6, x, y + 6, col=BLUE)
            k += 1
        s.text(x0 + 604 - 4, y + 22, f'one step {step:g}', 10, SOFT, 'end')
    y = 210
    s.line(x0, y - 8, x0, y + 8, col=RED)
    s.line(x0 + 0.001 * scale, y - 8, x0 + 0.001 * scale, y + 8, col=RED)
    s.line(x0, y, x0 + 0.001 * scale, y, col=RED)
    s.text(x0 + 0.001 * scale + 8, y + 4, 'a tmin of 0.001: under one step at 16,384, an eighth of one at 65,536', 11, RED)
    s.text(20, y + 4, 'tmin 0.001', 11, RED, bold=True)
    return s.html()


def selfhit():
    """Step 2: a point computed in float lands a step behind its triangle, and the ray meets the triangle again."""
    s = Svg(760, 260, 'l129-selfhit')
    s.text(20, 18, 'the hit point, rounded to floats, can lie behind the surface it was computed on', 12, INK, bold=True)
    for k in range(7):                                   # the grid of floats near the point
        for j in range(4):
            s.rect(170 + k * 50 - 2, 60 + j * 40 - 2, 4, 4, 'grey', rx=2)
    s.line(140, 180, 600, 70, col=INK)                   # the triangle, seen edge on
    s.text(604, 74, 'the triangle', 11, INK)
    s.rect(366, 136, 8, 8, 'red', rx=4)                   # p as stored: a float, just behind the line
    s.text(386, 206, 'p as stored: a float, behind the surface', 11, RED)
    s.line(372, 146, 384, 196, col=RED)
    s.arrow(370, 140, 470, 40)
    s.text(480, 44, 'the shadow ray meets the triangle again,', 11, INK)
    s.text(480, 60, 'a little way along', 11, INK)
    s.text(20, 232, 'At 16,384 the floats are 0.002 apart: rounded, a point lands a fraction of a step behind, and is met again beyond a tmin of 0.001.', 11, INK)
    s.text(20, 250, 'The offset origin starts 256 steps along the normal, so no rounding leaves it behind the surface.', 11, INK)
    return s.html()


def offset():
    """Steps 3 and 8: what OffsetRayOrigin does to one coordinate."""
    s = Svg(760, 250, 'l129-offset')
    s.text(20, 18, 'one coordinate, OffsetRayOrigin(p, n): two cases', 12, INK, bold=True)
    s.box(20, 40, 350, 120, ['|p| under 1/32', '', 'p + n / 65536', '', 'floats there are tiny: 256 steps', 'would move almost nothing'],
          'green', 12, bold_first=True)
    s.box(390, 40, 350, 120, ['|p| from 1/32', '', 'bits(p) + 256 x n, as a float', '(minus it when p is negative)', '',
                              'the move grows with p: 256 floats'], 'blue', 12, bold_first=True)
    s.text(20, 190, 'bits(p): the float\'s 32 bits read as an int. One more is the next float away from zero, for either sign:', 11, INK)
    s.text(20, 210, 'so a negative p takes -256 x n, and both cases move the way n points.', 11, INK)
    s.text(20, 236, 'Wächter and Binder, Ray Tracing Gems (2019), chapter 6: origin() 1/32, float_scale() 1/65536, int_scale() 256.', 11, SOFT)
    return s.html()


def lift():
    """Steps 5 and 9: the lift against the magnitude, and where it passes a gap of 0.1."""
    s = Svg(760, 290, 'l129-lift')
    s.text(20, 18, 'OffsetLift, a normal component of 1: it doubles at each power of two, and grows just under it', 12, INK, bold=True)
    x0, y0, w = 90, 230, 600                             # log2 magnitude 9 .. 17 across; lift 2^-7 .. 2^2 up (log)
    import math
    def X(m): return x0 + (math.log2(m) - 9) / 8 * w
    def Y(l): return y0 - (math.log2(l) + 7) / 9 * 180
    s.line(x0, y0, x0 + w, y0, col=SOFT)
    s.line(x0, y0, x0, y0 - 180, col=SOFT)
    for e, lab in [(10, '1,024'), (12, '4,096'), (14, '16,384'), (16, '65,536')]:
        s.line(X(2 ** e), y0, X(2 ** e), y0 + 5, col=SOFT)
        s.text(X(2 ** e), y0 + 18, lab, 10, SOFT, 'middle')
    for l, lab in [(1 / 64, '0.016'), (0.125, '0.125'), (0.5, '0.5'), (2, '2')]:
        s.text(x0 - 6, Y(l) + 4, lab, 10, SOFT, 'end')
    pts = []
    for e in range(9, 17):
        lo, hi = 2.0 ** e, 2.0 ** (e + 1)
        step = 2.0 ** (e - 23)
        pts += [(X(lo), Y(256 * step)), (X(hi - 256 * step), Y(256 * step)), (X(hi * 0.99999), Y(511 * step))]
    d = 'M' + ' L'.join(f'{x:.1f},{y:.1f}' for x, y in pts)
    s.path(d, arrow=False)
    s.line(x0, Y(0.1), x0 + w, Y(0.1), col=RED, dashed=True)
    s.text(x0 + w + 4, Y(0.1) + 4, 'gap 0.1', 10, RED)
    s.line(X(2048), Y(0.1) - 40, X(2048), y0, col=GREEN, dashed=True)
    s.text(X(2048) - 4, Y(0.1) - 46, 'LargestMagnitudeFor(0.1) = 2,048', 10, GREEN, 'middle')
    s.text(20, 276, 'Just under 4,096 the 256 steps cross into steps twice as wide: 0.115 at 4,095.99, more than 0.1.', 11, INK)
    return s.html()


def ray():
    """Step 10: MakeShadowRay, for a light in front of and behind the surface."""
    s = Svg(760, 250, 'l129-ray')
    s.text(20, 18, 'MakeShadowRay(p, n, light): the origin goes to the light\'s side; the ray stops just short of it', 12, INK, bold=True)
    for k, (title, ly, flip) in enumerate([('light in front', 50, False), ('light behind: n flipped', 200, True)]):
        x = 40 + k * 370
        s.text(x, 44, title, 11, INK, bold=True)
        s.line(x, 130, x + 300, 130, col=INK)                       # the surface
        s.arrow(x + 80, 130, x + 80, 100)                           # n as given
        s.text(x + 86, 104, 'n', 11, INK)
        if flip:                                                    # the normal the origin is offset along
            s.arrow(x + 40, 130, x + 40, 160)
            s.text(x + 46, 164, '-n, used', 11, RED)
        oy = 122 if not flip else 138
        s.rect(x + 146, oy - 4, 8, 8, 'red', rx=4)
        s.rect(x + 146, 126, 8, 8, 'grey', rx=4)
        s.text(x + 136, 128 + (0 if not flip else -6), 'p', 10, SOFT, 'end')
        s.rect(x + 256, ly - 6, 12, 12, 'amber', rx=6)
        s.text(x + 272, ly + 4, 'light', 10, INK)
        s.line(x + 150, oy, x + 258, ly + (6 if not flip else -6), col=RED, dashed=True)
        s.text(x + 120, oy + (-10 if not flip else 20), 'origin', 10, RED, 'end')
    s.text(20, 226, 'tmin 0; tmax the distance from the origin to the light, times (1 - 1e-4): a bulb at the light is not an occluder.', 11, INK)
    return s.html()


def lights():
    """Step 10: ChooseShadowedLights, three lights and a budget of two."""
    s = Svg(760, 200, 'l129-lights')
    s.text(20, 18, 'ChooseShadowedLights(lights, point, 2): the largest intensity / distance squared get the rays', 12, INK, bold=True)
    rows = [('light 0', '1 at distance 1', '1', 'second: traced', 'blue'), ('light 1', '10 at distance 5', '0.4', 'third: not traced', 'grey'),
            ('light 2', '4 at distance 1', '4', 'first: traced', 'green')]
    for r, (name, what, score, verdict, col) in enumerate(rows):
        y = 40 + r * 44
        s.box(20, y, 140, 34, [name], col, 12, bold_first=True)
        s.text(180, y + 22, what, 11, INK)
        s.text(360, y + 22, f'score {score}', 11, INK, bold=True)
        s.text(480, y + 22, verdict, 11, INK)
    s.text(20, 184, 'Returned: 2, 0. Equal scores keep index order; a light at the point itself scores the most.', 11, INK)
    return s.html()
