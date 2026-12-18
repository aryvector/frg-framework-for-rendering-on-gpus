"""Lesson 140's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN, AMBER = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A', '#B7791F'


def route():
    s = Svg(760, 150, 'l140-route')
    rows = [[(150, ['Steps 1 to 4', 'one lamp, measured'], 'purple'), (150, ['Steps 5 to 7', 'two apps, measured'], 'purple'),
             (110, ['Step 8', 'two apps'], 'grey'), (150, ['Steps 9 to 14', 'App A: the box'], 'blue'),
             (150, ['Steps 15 to 19', 'App B: the lamps'], 'blue')],
            [(110, ['Step 20', 'run it'], 'grey')]]
    y = 14
    for row in rows:
        x = 10
        for k, (w, text, col) in enumerate(row):
            if k:
                s.arrow(x - 9, y + 25, x - 1, y + 25)
            s.box(x, y, w - 10, 50, text, col, 11, bold_first=True)
            x += w
        y += 70
    s.text(130, 110, 'App A: brute force against next event estimation, a shadow ray at every bounce, averaged over frames.', 11, SOFT)
    s.text(130, 128, 'App B: 48 of 64 lamps, one chosen a sample, uniformly or by power, from a table of recycled slots.', 11, SOFT)
    return s.html()


def scene():
    """Steps 1 and 2: the floor, the lamp, and what each half sends from a floor point."""
    s = Svg(760, 350, 'l140-scene')
    # Side view: floor at y=250, lamp at height 1 = 160 px above, lamp half-width 0.25 = 40 px.
    fy, scale = 250, 160
    def X(x): return 380 + x * scale
    def Y(y): return fy - y * scale
    s.line(40, fy, 720, fy, col=INK)
    s.text(44, fy + 18, 'the floor, albedo 0.5, at y = 0', 11, SOFT)
    s.rect(X(-0.25), Y(1) - 6, 0.5 * scale, 6, 'amber', 1)
    s.text(X(-0.25), Y(1) - 16, 'the lamp: side 0.5, emission 8, at y = 1, facing down', 11, AMBER)
    # Left: a floor point off to the side of the lamp, BRDF bounces.
    p = (-0.8, 0.0)
    s.text(X(p[0]) - 40, fy + 36, 'left half: BRDF sampling', 11, RED, bold=True)
    for deg in (-60, -35, -12, 8, 30, 52, 70):
        a = math.radians(deg)
        s.line(X(p[0]), fy, X(p[0]) + 90 * math.sin(a), fy - 90 * math.cos(a), col=RED, dashed=True)
    s.text(X(p[0]) - 120, Y(0.75), 'cosine-weighted bounces:', 11, RED)
    s.text(X(p[0]) - 120, Y(0.75) + 14, 'they score only if they', 11, RED)
    s.text(X(p[0]) - 120, Y(0.75) + 28, 'happen to hit the lamp', 11, RED)
    # Right: a floor point, a point on the lamp, the shadow ray, theta and theta'.
    q, l = (0.3, 0.0), (-0.1, 1.0)
    s.text(X(q[0]) - 30, fy + 36, 'right half: next event estimation', 11, GREEN, bold=True)
    s.line(X(q[0]), Y(0), X(l[0]), Y(l[1]), col=GREEN)
    s.text((X(q[0]) + X(l[0])) / 2 - 12, (Y(0) + Y(1)) / 2 + 30, 'the shadow ray, length d', 11, GREEN, 'end')
    s.line(X(q[0]), Y(0), X(q[0]), Y(0.45), col=SOFT, dashed=True)
    s.text(X(q[0]) - 18, Y(0.3), 'θ', 13, INK)
    s.line(X(l[0]), Y(1), X(l[0]), Y(0.55), col=SOFT, dashed=True)
    s.text(X(l[0]) + 6, Y(0.75), 'θ′', 13, INK)
    s.text(X(l[0]) - 115, Y(1) + 18, 'a point on the lamp', 11, GREEN)
    # The plate: y = 0.51, x 0.34 to 0.62, above the cameras' start (0.5), so no camera ray meets it.
    s.rect(X(0.34), Y(0.51) - 4, 0.28 * scale, 4, 'grey', 1)
    s.text(X(0.62) + 8, Y(0.51) + 2, 'the plate, y = 0.51: only its shadow shows', 11, SOFT)
    s.text(40, 310, 'From under the lamp\'s centre, 7.35% of cosine-weighted bounces hit it; from (2, 2), 1.0%.', 12, INK)
    s.text(40, 332, 'Both halves show this same floor under this same lamp: the two ways are drawn apart only to be seen.', 12, INK)
    return s.html()


def samples():
    """Steps 2 and 3: what one sample brings back in each half, under the lamp and far from it."""
    s = Svg(760, 230, 'l140-samples')
    s.box(20, 20, 350, 140, ['BRDF sampling', 'a hit: albedo x emission = 4; a miss: 0',
                             'under the lamp: a hit 7.35% of the time', 'spread 1.04 a sample',
                             'at (2, 2): a hit 1.0% of the time; spread 0.40'], 'red', 12, bold_first=True)
    s.box(390, 20, 350, 140, ['next event estimation', 'f x L_e x cos θ x cos θ′ x area / d²',
                              'under the lamp: 0.252 to 0.318', 'spread 0.0146 a sample, 71 times less',
                              'at (2, 2): 0.021 to 0.079; spread 0.011'], 'green', 12, bold_first=True)
    s.text(20, 188, 'Both average the exact value, 0.294 under the lamp, 0.040 at (2, 2). On the left the average is made of', 12, INK)
    s.text(20, 208, 'a few 4s among many 0s; on the right every sample is near it, because every sample reaches the lamp.', 12, INK)
    return s.html()


def twice():
    """Steps 2 and 13: the next event counts the lamp; the bounce must not count it again."""
    s = Svg(760, 200, 'l140-twice')
    s.box(10, 20, 220, 64, ['at the floor point', 'one sample'], 'grey', 12, bold_first=True)
    s.arrow(230, 52, 258, 52)
    s.box(260, 20, 230, 64, ['the next event', 'a point on the lamp: counted here'], 'green', 12, bold_first=True)
    s.arrow(490, 52, 518, 52)
    s.box(520, 20, 230, 64, ['the bounce', 'hits the lamp: adds nothing'], 'amber', 12, bold_first=True)
    s.text(10, 120, 'The next event already counted all the light the lamp sends to this point, every direction that reaches it.', 12, INK)
    s.text(10, 142, 'A bounce that also hits the lamp is one of those directions: counted again, the lamp lights the floor twice.', 12, INK)
    s.text(10, 164, 'Measured in Part 1\'s program (Step 4): the right half\'s mean 0.2667, against the exact 0.1345.', 12, RED)
    return s.html()


def pathnee():
    """Steps 12 and 13: one path in the box; on the right, a next event at every bounce."""
    s = Svg(760, 300, 'l140-pathnee')
    # The box, side on: floor y=250, ceiling y=40, lamp at the ceiling's middle.
    s.line(40, 250, 360, 250, col=INK); s.line(40, 40, 360, 40, col=INK); s.line(40, 40, 40, 250, col=INK)
    s.line(400, 250, 720, 250, col=INK); s.line(400, 40, 720, 40, col=INK); s.line(400, 40, 400, 250, col=INK)
    for x0 in (40, 400):
        s.rect(x0 + 140, 42, 44, 6, 'amber', 1)
    s.text(40, 24, 'left: brute force', 12, RED, bold=True)
    s.text(400, 24, 'right: next event estimation', 12, GREEN, bold=True)
    # Left: a path of two bounces; only a bounce that hits the lamp adds light.
    s.line(120, 250, 40, 150, col=RED, dashed=True)
    s.line(40, 150, 190, 48, col=RED, dashed=True)
    s.text(48, 200, 'bounce 1', 11, RED); s.text(110, 120, 'bounce 2: hits the lamp,', 11, RED)
    s.text(110, 134, 'adds its light (by chance)', 11, RED)
    # Right: the same path; at each point a shadow ray to a point on the lamp.
    s.line(480, 250, 400, 150, col=SOFT, dashed=True)
    s.line(400, 150, 550, 48, col=SOFT, dashed=True)
    s.line(480, 250, 555, 48, col=GREEN); s.line(400, 150, 570, 48, col=GREEN)
    s.text(500, 200, 'next event 1:', 11, GREEN); s.text(500, 214, 'a point on the lamp', 11, GREEN)
    s.text(470, 104, 'next event 2', 11, GREEN)
    s.text(560, 80, 'bounce 2 hits the lamp:', 11, AMBER); s.text(560, 94, 'adds nothing, counted', 11, AMBER)
    s.text(560, 108, 'already by next event 2', 11, AMBER)
    s.text(40, 280, 'Every next event reaches the lamp unless something is in the way; most bounces never do.', 12, INK)
    return s.html()


def slots():
    """Step 17: the table's slots over the first frames."""
    s = Svg(760, 250, 'l140-slots')
    cols = {0: 'lamps of column 0', 1: 'column 1', 6: 'column 6', 7: 'column 7'}
    frames = [('frame 0', [('0 to 47', 'columns 0 to 5', 'green'), ('48 to 55', 'never used', 'grey')]),
              ('frame 1', [('0 to 7', 'given back: waiting', 'amber'), ('8 to 47', 'columns 1 to 5', 'green'), ('48 to 55', 'column 6', 'green')]),
              ('frame 2', [('0 to 7', 'column 7', 'green'), ('8 to 15', 'given back: waiting', 'amber'), ('16 to 55', 'columns 2 to 6', 'green')]),
              ('frame 3', [('0 to 15', 'columns 7, 0', 'green'), ('16 to 23', 'given back: waiting', 'amber'), ('24 to 55', 'columns 3 to 6', 'green')])]
    y = 16
    for name, parts in frames:
        s.text(10, y + 26, name, 12, INK, bold=True)
        x = 90
        for slotsText, what, col in parts:
            w = 210 if len(parts) == 3 else 315
            s.box(x, y, w - 8, 42, ['slots ' + slotsText, what], col, 11, bold_first=True)
            x += w
        y += 52
    s.text(10, 232, 'A slot given back waits one frame (1 frame in flight) before it is given out again. 56 slots: 48 lit + 8 changed x 1.', 11, SOFT)
    return s.html()


def choose():
    """Steps 18 and 19: a lamp chosen uniformly, or by its power through the running total."""
    s = Svg(760, 210, 'l140-choose')
    weights = [1, 1, 10, 1, 1, 1, 10, 1]
    total = sum(weights)
    s.text(10, 24, 'uniformly: each lamp the same share of [0, 1)', 12, INK, bold=True)
    x = 10
    for w in weights:
        s.rect(x, 34, 740 / len(weights) - 2, 26, 'grey', 2); x += 740 / len(weights)
    s.text(10, 92, 'by power: each lamp a share of [0, 1) as wide as its weight, so its chance is its weight over the total', 12, INK, bold=True)
    x, run = 10.0, 0
    for k, w in enumerate(weights):
        width = 740 * w / total
        s.rect(x, 102, width - 2, 26, 'amber' if w > 1 else 'grey', 2)
        run += w
        s.text(x + width - 4, 144, f'{run}/{total}', 10, SOFT, 'end')
        x += width
    u = 0.7
    s.line(10 + 740 * u, 96, 10 + 740 * u, 134, col=RED)
    s.text(10, 170, 'u = 0.7, and 0.7 x 26 = 18.2: the first running total above it is 25/26, a lamp of weight 10', 11, RED)
    s.text(10, 196, 'The cdf in the list is these running totals over the total; a binary search finds the entry in a few steps.', 11, SOFT)
    return s.html()
