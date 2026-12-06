"""Lesson 141's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN, AMBER = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A', '#B7791F'


def route():
    s = Svg(760, 150, 'l141-route')
    rows = [[(170, ['Steps 1 to 4', 'two strategies, measured'], 'purple'), (140, ['Steps 5 to 7', 'two apps, measured'], 'purple'),
             (110, ['Step 8', 'two apps'], 'grey'), (150, ['Steps 9 to 14', "App A: Veach's plates"], 'blue'),
             (150, ['Steps 15 to 19', 'App B: the weights'], 'blue')],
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
    s.text(130, 110, 'App A: four plates, four lights, three panels: BRDF sampling, light sampling, and the two weighed together.', 11, SOFT)
    s.text(130, 128, 'App B: a ball under a sunset sky, its MIS estimate taken apart into what each strategy brought.', 11, SOFT)
    return s.html()


def rows():
    """Step 1: the two rows, each drawn as the lobe (blue) and the light's cone (amber) over a floor point."""
    s = Svg(760, 280, 'l141-rows')
    for k, (title, n, deg, notes) in enumerate([
            ('top: a small sun over a broad lobe', 4, 5.0, ['n = 4, a 5-degree sun, L_e 40', 'the light is the sharp part', 'exact 0.4523']),
            ('bottom: a large light over a sharp lobe', 256, 60.0, ['n = 256, a 60-degree light, L_e 1', 'the BRDF is the sharp part', 'exact 0.5'])]):
        ox, oy, r = 110 + k * 380, 190, 120
        s.text(ox - 90, 20, title, 12, INK, bold=True)
        s.line(ox - 100, oy, ox + 140, oy, col=INK)
        # The light's cone: two edges at deg from the zenith.
        a = math.radians(deg)
        s.path(f'M{ox},{oy} L{ox - r * math.sin(a):.1f},{oy - r * math.cos(a):.1f} '
               f'A{r},{r} 0 0 1 {ox + r * math.sin(a):.1f},{oy - r * math.cos(a):.1f} Z', arrow=False)
        s.text(ox + r * math.sin(a) + 6, oy - r * math.cos(a) + 4, 'the light', 11, AMBER)
        # The lobe, cos^n as a polar curve.
        pts = []
        for i in range(0, 181):
            t = math.radians(-90 + i)
            rr = 100 * math.cos(t) ** n if math.cos(t) > 0 else 0.0
            pts.append((ox + rr * math.sin(t), oy - rr * math.cos(t)))
        s.path('M' + ' L'.join(f'{x:.1f},{y:.1f}' for x, y in pts), arrow=False)
        s.text(ox + 30, oy - 40, 'the lobe', 11, BLUE)
        for j, line in enumerate(notes):
            s.text(ox - 90, 222 + j * 18, line, 11, INK if j != 1 else RED)
    return s.html()


def mis():
    """Step 2: the balance heuristic, one sample from each strategy, each over the sum of both pdfs."""
    s = Svg(760, 250, 'l141-mis')
    s.box(10, 20, 230, 64, ['a pair', 'one direction from each'], 'grey', 12, bold_first=True)
    s.arrow(240, 40, 268, 34)
    s.arrow(240, 64, 268, 94)
    s.box(270, 10, 230, 50, ['from the lobe: w1', 'g(w1) / (p_lobe + p_light)'], 'blue', 12, bold_first=True)
    s.box(270, 74, 230, 50, ['from the light: w2', 'g(w2) / (p_lobe + p_light)'], 'amber', 12, bold_first=True)
    s.arrow(500, 35, 528, 52)
    s.arrow(500, 99, 528, 66)
    s.box(530, 30, 220, 50, ['added: the pair\'s estimate', 'g = f x L_i x cos'], 'green', 12, bold_first=True)
    s.text(10, 160, 'Each pdf is taken at that sample\'s own direction. The lobe\'s sample counts p_lobe / (p_lobe + p_light) of what', 12, INK)
    s.text(10, 180, 'it alone would, the light\'s p_light / (p_lobe + p_light): for any one direction the two shares add up to 1,', 12, INK)
    s.text(10, 200, 'so the pair averages the exact answer. Where one pdf is large, its strategy gets nearly all the weight, and', 12, INK)
    s.text(10, 220, 'a sample the other strategy drew there, which would have been huge on its own, counts for almost nothing.', 12, INK)
    return s.html()


def weights():
    """Step 2: the lobe's share of the weight in the bottom row, by the angle from the normal."""
    s = Svg(760, 260, 'l141-weights')
    s.text(20, 18, "the bottom row: the lobe's share, p_lobe / (p_lobe + p_light), by the angle from the normal", 12, INK, bold=True)
    x0, w, y0, h = 80, 600, 190, 140
    def X(deg): return x0 + deg / 60.0 * w
    def Y(v): return y0 - v * h
    s.line(x0, y0, x0 + w, y0, col=SOFT)
    s.line(x0, y0, x0, y0 - h, col=SOFT)
    for deg in (0, 10, 20, 30, 40, 50, 60):
        s.line(X(deg), y0, X(deg), y0 + 4, col=SOFT)
        s.text(X(deg), y0 + 16, f'{deg}', 10, SOFT, 'middle')
    for v in (0.0, 0.5, 1.0):
        s.text(x0 - 8, Y(v) + 4, f'{v:g}', 10, SOFT, 'end')
    pts = []
    for i in range(0, 601):
        deg = i / 10.0
        mu = math.cos(math.radians(deg))
        pb = 257 / (2 * math.pi) * mu ** 256
        pl = 1 / math.pi
        pts.append((X(deg), Y(pb / (pb + pl))))
    s.path('M' + ' L'.join(f'{x:.1f},{y:.1f}' for x, y in pts), arrow=False)
    s.line(X(11.1), y0, X(11.1), Y(1.0), col=SOFT, dashed=True)
    s.text(X(11.1) + 6, Y(0.9), 'equal at 11.1 degrees', 11, INK)
    s.text(X(1) , Y(1.0) - 8, '0.992 at the top of the lobe', 11, BLUE)
    s.text(X(20), Y(0.3), "beyond 15 degrees the lobe's share is under 2%:", 11, AMBER)
    s.text(X(20), Y(0.3) + 14, "the light's samples carry it", 11, AMBER)
    s.text(20, 236, 'The top row inside the sun: the light\'s share is 0.98 everywhere, its pdf 41.8 against the lobe\'s at most 0.80.', 12, INK)
    return s.html()


def cells():
    """Step 3: the six cells as measured, each a mean and a spread."""
    s = Svg(760, 230, 'l141-cells')
    heads = ['BRDF sampling', 'light sampling', 'MIS']
    data = [[('spread 0.41', '12.3% white, 54% black', 'red'), ('0.4513, spread 0.0010', 'all 32 rays well spent', 'green'),
             ('0.4516, spread 0.0151', 'right, quiet', 'blue')],
            [('0.5001, spread 0.0020', 'all 32 rays well spent', 'green'), ('spread 0.40', '20.0% white, 16% black', 'red'),
             ('0.5001, spread 0.0234', 'right, quiet', 'blue')]]
    for c, head in enumerate(heads):
        s.text(190 + c * 190 + 85, 18, head, 12, INK, 'middle', bold=True)
    for r, (label, exact) in enumerate([('top: the small sun', 'exact 0.4523'), ('bottom: the large light', 'exact 0.5')]):
        y = 30 + r * 80
        s.text(10, y + 30, label, 11, INK, bold=True)
        s.text(10, y + 46, exact, 11, SOFT)
        for c in range(3):
            a, b, col = data[r][c]
            s.box(190 + c * 190, y, 170, 66, [a, b], col, 11, bold_first=True)
    s.text(10, 214, 'Here MIS is not the best in either row, and not the worst: the right single strategy spends all 32 rays well.', 12, INK)
    return s.html()


# App A's scene, as plates.comp and VeachScene.cpp give it.
_EYE = (0.0, 7.0, 18.0)
_PLATES = [((0.0, 2.0, -1.4), 20.3, 0.06), ((0.0, 1.55, 0.6), 11.3, 0.13), ((0.0, 1.1, 2.6), 5.8, 0.25),
           ((0.0, 0.65, 4.6), 1.4, 0.4)]
_LIGHTS = [((-3.0, 5.0, -3.5), 0.03), ((-1.0, 5.0, -3.5), 0.1), ((1.0, 5.0, -3.5), 0.3), ((3.0, 5.0, -3.5), 0.9)]


def _sub(a, b): return tuple(x - y for x, y in zip(a, b))
def _dot(a, b): return sum(x * y for x, y in zip(a, b))
def _unit(a):
    m = math.sqrt(_dot(a, a))
    return tuple(x / m for x in a)


def plate_shares():
    """For each plate and light: at the centre of the light's mirror image in the plate, the lobe's pdf and the light
    strategy's pdf of the direction to the light's centre, and the lobe's share p_lobe / (p_lobe + p_light)."""
    out = []
    for centre, tilt, roughness in _PLATES:
        t = math.radians(tilt)
        n = (0.0, math.cos(t), math.sin(t))
        # The mirror point: where the line from the eye's mirror image (through the plate's plane) to the light's
        # centre crosses the plane; there the plate's normal is the half vector of the eye and the light.
        mirrored = tuple(e - 2.0 * _dot(_sub(_EYE, centre), n) * c for e, c in zip(_EYE, n))
        a = roughness * roughness
        row = []
        for light, radius in _LIGHTS:
            dm, dl = _dot(_sub(mirrored, centre), n), _dot(_sub(light, centre), n)
            f = dm / (dm - dl)
            p = tuple(m + f * (l - m) for m, l in zip(mirrored, light))
            v = _unit(_sub(_EYE, p))
            dist = math.sqrt(_dot(_sub(light, p), _sub(light, p)))
            d_lobe = 1.0 / (math.pi * a * a)             # D at n . h = 1
            p_lobe = d_lobe / (4.0 * _dot(v, n))          # D cos / (4 (v . h)), h = n
            d = dist - radius                             # to the near point of the light, where cos' = 1
            p_light = 0.25 * d * d / (4.0 * math.pi * radius * radius)
            row.append((p_lobe, p_light, p_lobe / (p_lobe + p_light)))
        out.append(row)
    return out


def plates():
    """Steps 5 and 14: who carries each highlight in App A: the lobe's share at the centre of each light's image."""
    s = Svg(760, 318, 'l141-plates')
    shares = plate_shares()
    s.text(20, 18, "the lobe's share, p_lobe / (p_lobe + p_light), at the centre of each light's image in each plate", 12, INK, bold=True)
    heads = ['radius 0.03', 'radius 0.1', 'radius 0.3', 'radius 0.9']
    for j, h in enumerate(heads):
        s.text(250 + j * 120 + 55, 44, h, 11, INK, 'middle', bold=True)
    for k, (centre, tilt, roughness) in enumerate(_PLATES):
        y = 54 + k * 46
        s.text(20, y + 26, f'plate {k}, roughness {roughness:g}', 11, INK, bold=True)
        for j in range(4):
            p_lobe, p_light, w = shares[k][j]
            col = 'blue' if w >= 0.9 else 'amber' if w <= 0.1 else 'grey'
            s.box(250 + j * 120, y, 110, 40, [f'{w:.3f}', f'{p_lobe:.0f} : {p_light:.1f}' if p_light >= 1 else f'{p_lobe:.0f} : {p_light:.2f}'],
                  col, 11, bold_first=True)
    s.text(20, 254, 'Blue: the lobe carries the highlight (90% or more). Amber: the light does (90% or more). Grey: both share it.', 11, INK)
    s.text(20, 272, 'Under each share, the two pdfs of the direction to the light\'s centre, the lobe\'s : the light strategy\'s.', 11, SOFT)
    s.text(20, 290, 'The far plate is so sharp that its lobe wins even for the smallest light. On the near plate the light strategy', 11, SOFT)
    s.text(20, 306, 'carries the two smallest lights and 72% of the third; the lobe still carries 80% of the largest.', 11, SOFT)
    return s.html()


def shares():
    """Steps 5 and 19: App B's pair, its two weighted samples, and the three panels they make."""
    s = Svg(760, 240, 'l141-shares')
    s.box(10, 70, 150, 64, ['one pair', 'per pixel, 32 times'], 'grey', 12, bold_first=True)
    s.arrow(160, 90, 200, 50)
    s.arrow(160, 114, 200, 160)
    s.box(200, 20, 250, 56, ['cosine-weighted: l1', 'g1 / (p_cos(l1) + p_map(l1))'], 'blue', 12, bold_first=True)
    s.box(200, 132, 250, 56, ["from the map's light: l2", 'g2 / (p_cos(l2) + p_map(l2))'], 'amber', 12, bold_first=True)
    s.arrow(450, 48, 520, 48)
    s.arrow(450, 160, 520, 160)
    s.box(520, 20, 230, 56, ['the middle panel', "the cosine directions' share"], 'blue', 12, bold_first=True)
    s.box(520, 132, 230, 56, ['the right panel', "the map's directions' share"], 'amber', 12, bold_first=True)
    s.box(520, 84, 230, 40, ['the left panel: the two added'], 'green', 12, bold_first=True)
    s.text(10, 222, 'The three panels draw the same numbers pixel for pixel, so the middle and the right add up to the left.', 12, INK)
    return s.html()
