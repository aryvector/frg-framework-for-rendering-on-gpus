"""Lesson 135's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A'


def route():
    s = Svg(760, 92, 'l135-route')
    boxes = [(132, ['Steps 1 to 6', 'read and measured'], 'purple'), (74, ['Step 7', 'the files'], 'grey'),
             (230, ['Steps 8 to 13', 'App A: a ball in a furnace'], 'blue'),
             (210, ['Steps 14 to 18', 'App B: a Cornell box'], 'green'), (66, ['Step 19', 'run'], 'grey')]
    x = 6
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def terms():
    """Step 1: the equation's terms, on the floor of this lesson."""
    s = Svg(760, 300, 'l135-terms')
    s.text(20, 20, 'L  =  the integral over the hemisphere of  f x L_i(w) x cos(theta) dw', 13, INK, bold=True)
    cx, cy, r = 230, 250, 170
    s.line(cx - r - 20, cy, cx + r + 20, cy, col=INK)
    s.text(cx - r - 20, cy + 16, 'the floor', 11, SOFT)
    s.path(f'M{cx - r},{cy} A{r},{r} 0 0 1 {cx + r},{cy}', arrow=False, dashed=True)
    s.arrow(cx, cy, cx, cy - r - 10)
    s.text(cx + 6, cy - r - 2, 'the normal', 11, SOFT)
    th = math.radians(50)
    ex, ey = cx + r * math.sin(th), cy - r * math.cos(th)
    s.arrow(cx, cy, ex, ey)
    s.text(ex + 6, ey - 4, 'w: a direction', 11, BLUE)
    s.path(f'M{cx},{cy - 60} A60,60 0 0 1 {cx + 60 * math.sin(th):.1f},{cy - 60 * math.cos(th):.1f}', arrow=False)
    s.text(cx + 14, cy - 66, 'theta', 11, SOFT)
    s.rect(cx - 4, cy - 4, 8, 8, 'red', rx=4)
    s.text(cx - 90, cy + 20, 'the pixel\'s point', 11, RED)
    x0 = 460
    rows = [('f', 'the BRDF: for a matte floor, albedo / pi,', 'the same for every pair of directions'),
            ('L_i(w)', 'the light arriving along w: trace a ray;', 'if it escapes, the sky\'s cos(theta), else 0'),
            ('cos(theta)', 'light at a slant spreads over more floor,', 'so it lights each bit of it less'),
            ('dw', 'every direction of the hemisphere, added up:', '2 pi of solid angle')]
    for k, (name, a, b) in enumerate(rows):
        y = 60 + k * 58
        s.text(x0, y, name, 12, BLUE, bold=True)
        s.text(x0, y + 17, a, 11, INK)
        s.text(x0, y + 32, b, 11, INK)
    s.text(20, 292, 'Here: (0.75 / pi) x the integral of cos(theta) x cos(theta) dw = (0.75 / pi) x (2 pi / 3) = 0.5, at every pixel.', 12, INK)
    return s.html()


def directions():
    """Steps 2 and 12: two ways to choose a direction, and what one sample then is."""
    s = Svg(760, 330, 'l135-directions')
    for k, (title, col, cosines, lines) in enumerate((
            ('uniform: cos(theta) uniform in [0, 1)', 'red', [i / 8 + 1 / 16 for i in range(8)],
             ['pdf = 1 / (2 pi), the same everywhere', 'one sample: f x cos x cos / pdf = 1.5 cos(theta)^2',
              'from 0 at the horizon to 1.5 overhead: spread 0.447']),
            ('cosine-weighted: more near the normal', 'green', [math.sqrt(i / 8 + 1 / 16) for i in range(8)],
             ['pdf = cos(theta) / pi', 'one sample: f x cos x cos / pdf = 0.75 cos(theta)',
              'the albedo times the sky: spread 0.177']))):
        x0 = 20 + k * 380
        cx, cy, r = x0 + 170, 200, 130
        s.text(x0, 20, title, 12, INK, bold=True)
        s.line(cx - r - 10, cy, cx + r + 10, cy, col=INK)
        s.path(f'M{cx - r},{cy} A{r},{r} 0 0 1 {cx + r},{cy}', arrow=False, dashed=True)
        for j, c in enumerate(cosines):
            th = math.acos(c) * (1 if j % 2 else -1)
            s.line(cx, cy, cx + r * math.sin(th), cy - r * math.cos(th), col=RED if k == 0 else GREEN)
        s.text(x0, 232, '8 draws, evenly spaced, seen from the side', 11, SOFT)
        for i, t in enumerate(lines):
            s.text(x0, 256 + i * 20, t, 12, INK)
    s.text(20, 322, 'Both average 0.5. Lesson 134\'s loop multiplies by the albedo alone because its directions are cosine-weighted.', 11, INK)
    return s.html()


def furnace():
    """Steps 5 and 11: one path in App A's furnace, and what it collects."""
    s = Svg(760, 250, 'l135-furnace')
    s.text(20, 20, 'one path in the furnace: every surface gives off E, and adds it times what has survived', 12, INK, bold=True)
    pts = [(40, 120, 'the eye'), (190, 150, 'the ball'), (330, 60, 'a wall'), (470, 170, 'a wall'), (600, 70, 'a wall'),
           (720, 160, 'a wall')]
    for k in range(len(pts) - 1):
        s.arrow(pts[k][0], pts[k][1], pts[k + 1][0], pts[k + 1][1])
    for k, (x, y, name) in enumerate(pts):
        s.rect(x - 5, y - 5, 10, 10, 'grey' if k == 0 else 'amber', rx=5)
        s.text(x, y + 22, name, 11, SOFT, anchor='middle')
        if k:
            s.text(x, y - 12, f'+ T{k - 1} E', 11, RED, anchor='middle')
    s.text(20, 216, 'T is the throughput: 1 at the eye, then times f x cos(theta) / pdf at every bounce. Where every', 11, INK)
    s.text(20, 234, 'surface is white and the weights are right, T stays 1: 4 bounces collect 5 E, at every pixel, with no grain.', 11, INK)
    return s.html()


def coat():
    """Step 13: the clear coat, two ways out, each chosen with its own probability."""
    s = Svg(760, 230, 'l135-coat')
    s.text(20, 20, 'a white surface under a clear coat: two ways out, chosen at random', 12, INK, bold=True)
    s.box(20, 50, 170, 56, ['a ray arrives', 'F = Schlick(cos)'], 'grey', 11, bold_first=True)
    s.arrow(192, 70, 262, 50)
    s.arrow(192, 86, 262, 140)
    s.box(264, 24, 230, 56, ['probability F: the mirror', 'reflects F: weight F / F = 1'], 'blue', 11, bold_first=True)
    s.box(264, 114, 230, 70, ['probability 1 - F: the white', 'f = (1 - F) / pi', 'pdf = (1 - F) cos / pi: weight 1'], 'green', 11, bold_first=True)
    s.box(530, 60, 210, 70, ['the whole coat', 'F + (1 - F) = 1:', 'it vanishes in the furnace'], 'amber', 11, bold_first=True)
    s.arrow(496, 52, 528, 80)
    s.arrow(496, 150, 528, 112)
    s.text(20, 214, 'Leave out the (1 - F) in f, and the white sends back F + 1: at a slant, where F is large, more than arrives.', 11, INK)
    return s.html()


def lamp():
    """Steps 5 and 17: the integral over the hemisphere, taken over the lamp."""
    s = Svg(760, 270, 'l135-lamp')
    s.text(20, 20, 'a direction towards the lamp is a point of the lamp: dw = cos(theta\') dA / r^2', 12, INK, bold=True)
    s.line(60, 230, 460, 230, col=INK)
    s.text(60, 250, 'the surface', 11, SOFT)
    s.rect(236, 225, 10, 10, 'red', rx=5)
    s.text(254, 250, 'x, with its normal n', 11, RED)
    s.arrow(241, 230, 241, 150)
    s.line(250, 60, 450, 60, col=INK)
    s.text(300, 50, 'the lamp, facing down', 11, SOFT)
    s.rect(395, 55, 10, 10, 'amber', rx=5)
    s.text(410, 82, 'q: one of 16', 11, '#C05621')
    s.arrow(241, 230, 398, 64)
    s.text(330, 150, 'r', 12, BLUE, bold=True)
    s.text(246, 182, 'theta', 11, SOFT)
    s.arrow(400, 60, 400, 120, dashed=True)
    s.text(406, 116, "theta'", 11, SOFT)
    x0 = 500
    rows = [('cos(theta)', "Lambert's cosine at x (Lesson 09)"), ("cos(theta')", 'the lamp seen at a slant is smaller'),
            ('A / 16', 'the area each point stands for'), ('1 / r^2', 'farther is smaller')]
    for k, (name, words) in enumerate(rows):
        y = 70 + k * 44
        s.text(x0, y, name, 12, BLUE, bold=True)
        s.text(x0, y + 17, words, 11, INK)
    return s.html()


def views():
    """Steps 5 and 15: App B's six views, one term each."""
    s = Svg(760, 200, 'l135-views')
    names = [('L_e', 'what it gives off'), ('f x pi', 'the albedo'), ('L_i', 'the lamp in sight'),
             ('cos(theta)', 'Lambert'), ('dw x 4', 'the lamp\'s solid angle'), ('L_o', 'what leaves')]
    for k, (name, words) in enumerate(names):
        x, y = 20 + (k % 3) * 160, 20 + (k // 3) * 84
        s.box(x, y, 150, 74, [name, words, f'term {k}'], 'blue' if k < 5 else 'amber', 11, bold_first=True)
    s.text(520, 50, 'one draw of the whole box', 11, INK)
    s.text(520, 68, 'in each view: its own viewport,', 11, INK)
    s.text(520, 86, 'scissor and term pushed', 11, INK)
    s.text(520, 120, 'all six into one image of', 11, INK)
    s.text(520, 138, 'four samples a pixel, resolved', 11, INK)
    s.text(520, 156, 'into the target at the end', 11, INK)
    return s.html()
