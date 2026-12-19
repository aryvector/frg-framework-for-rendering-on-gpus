"""Lesson 143's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN, AMBER = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A', '#B7791F'


def fresnel(cosi, eta):
    sint2 = eta * eta * (1.0 - cosi * cosi)
    if sint2 >= 1.0:
        return 1.0
    cost = math.sqrt(1.0 - sint2)
    rs = (eta * cosi - cost) / (eta * cosi + cost)
    rp = (cosi - eta * cost) / (cosi + eta * cost)
    return 0.5 * (rs * rs + rp * rp)


def route():
    s = Svg(760, 92, 'l143-route')
    boxes = [(130, ['Steps 1 to 7', 'glass, measured'], 'purple'), (70, ['Step 8', 'two apps'], 'grey'),
             (150, ['Steps 9 to 13', 'A: a glass ball'], 'blue'), (150, ['Steps 14 to 18', "B: Snell's window"], 'green'),
             (70, ['Step 19', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def window():
    """Steps 5 and 17: Snell's window. Rays from an eye under water meet the surface; inside 48.8 degrees they leave for
    the sky, bent away from the normal; past it they reflect, all of them."""
    s = Svg(760, 300, 'l143-window')
    top, eye_x, eye_y = 90, 260, 260
    depth = eye_y - top
    s.rect(20, top, 560, depth + 20, 'blue', 0)
    s.line(20, top, 580, top, col=INK)
    s.text(30, top - 66, 'air, index 1: the sky', 11, SOFT)
    s.text(30, top + depth + 14, 'water, index 1.33', 11, BLUE)
    s.line(eye_x, top - 70, eye_x, eye_y, col=SOFT, dashed=True)
    s.text(eye_x + 6, eye_y + 4, 'the eye', 11, INK)
    crit = math.asin(1 / 1.33)
    for deg in (0.0, 30.0):
        a = math.radians(deg)
        for sgn in (1, -1) if deg else (1,):
            hx = eye_x + sgn * depth * math.tan(a)
            s.line(eye_x, eye_y, hx, top, col=GREEN)
            out = math.asin(min(1.0, 1.33 * math.sin(a)))
            s.arrow(hx, top, hx + sgn * 60 * math.sin(out), top - 60 * math.cos(out))
    for sgn in (1, -1):
        hx = eye_x + sgn * depth * math.tan(crit)
        s.line(eye_x, eye_y, hx, top, col=AMBER)
        s.arrow(hx, top, hx + sgn * 62, top - 2)
    a = math.radians(55)
    hx = eye_x + depth * math.tan(a)
    s.line(eye_x, eye_y, hx, top, col=RED)
    s.arrow(hx, top, hx + 50 * math.sin(a), top + 50 * math.cos(a))
    s.text(eye_x + 6, top + 16, "Snell's window", 11, GREEN)
    s.text(470, top + 44, 'past the edge:', 11, RED)
    s.text(470, top + 60, 'every ray reflects', 11, RED)
    for k, line in enumerate(['Inside 48.8 degrees a', 'ray leaves for the air,', 'bent away from the', 'normal; at 48.8 it skims',
                              'the water. The whole sky', 'is squeezed into that', 'one circle.', '',
                              'Past 48.8 degrees no', 'refracted ray exists:', 'the surface is a mirror,', 'and shows the pool',
                              'upside down.']):
        if line:
            s.text(592, 30 + 18 * k, line, 12, INK)
    return s.html()


def lens():
    """Steps 5 and 11: the floor finds the light two ways; through the ball only its own directions reach it."""
    s = Svg(760, 300, 'l143-lens')
    fy = 250
    s.line(20, fy, 560, fy, col=INK)
    s.text(30, fy + 18, 'the floor', 11, SOFT)
    bx, by, br = 330, 150, 52
    s.parts.append(f'<circle cx="{bx}" cy="{by}" r="{br}" fill="#EBF8FF" stroke="{BLUE}" stroke-width="1.5"/>')
    s.text(bx + br + 6, by + 4, 'glass', 11, BLUE)
    lx, ly, lr = 150, 40, 22
    s.parts.append(f'<circle cx="{lx}" cy="{ly}" r="{lr}" fill="#FEFCBF" stroke="{AMBER}" stroke-width="1.5"/>')
    s.text(lx + lr + 6, ly + 4, 'the light', 11, AMBER)
    # A lit point: both ways reach the light.
    px = 90
    s.arrow(px, fy, lx - 6, ly + lr - 2)
    s.text(px - 60, fy - 120, 'lit floor: both', 11, GREEN)
    s.text(px - 60, fy - 106, 'ways, weighed', 11, GREEN)
    # A point in the caustic: the point on the light is blocked by the glass; the floor's own direction goes through.
    cx = 430
    s.line(cx, fy, 358, 196, dashed=True, col=RED)
    s.text(368, 196, 'x', 14, RED, bold=True)
    s.path(f'M{cx},{fy} L{bx - 5},{by + 52} L{bx - 45},{by - 26} L{lx + 14},{ly + 16}')
    s.text(cx + 14, fy - 30, 'in the caustic: the point', 11, RED)
    s.text(cx + 14, fy - 16, 'on the light is blocked', 11, RED)
    for k, line in enumerate(['At the floor the light', 'is found two ways: a', 'point on the light, and',
                              "the floor's own direction,", 'each over the sum of', 'both pdfs (Lesson 141).', '',
                              'Through the glass only', "the floor's own direction", 'reaches the light; met',
                              'right after the glass,', 'the light counts in full.']):
        if line:
            s.text(592, 30 + 18 * k, line, 12, INK)
    return s.html()


def surface():
    """Steps 1 and 12: one surface, entering the glass at 45 degrees: the reflected and the refracted ray."""
    s = Svg(760, 280, 'l143-surface')
    cx, cy, r = 250, 140, 110
    s.rect(60, cy, 380, 110, 'blue', 0)
    s.text(70, cy + 100, 'glass, index 1.5', 11, BLUE)
    s.text(70, cy - 100, 'air, index 1', 11, SOFT)
    s.line(60, cy, 440, cy, col=INK)
    s.line(cx, cy - 120, cx, cy + 110, col=SOFT, dashed=True)
    s.text(cx + 4, cy - 108, 'the normal', 10, SOFT)
    a = math.radians(45)
    t = math.asin(math.sin(a) / 1.5)
    s.arrow(cx - r * math.sin(a), cy - r * math.cos(a), cx - 2, cy - 2)
    s.text(cx - r * math.sin(a) - 20, cy - r * math.cos(a) - 8, 'in, 45 degrees', 11, INK)
    s.arrow(cx + 2, cy - 2, cx + r * math.sin(a), cy - r * math.cos(a))
    s.text(cx + r * math.sin(a) - 10, cy - r * math.cos(a) - 8, 'reflected: F = 0.050', 11, AMBER)
    s.arrow(cx + 2, cy + 2, cx + r * math.sin(t), cy + r * math.cos(t))
    s.text(cx + r * math.sin(t) + 8, cy + r * math.cos(t) - 20, f'refracted, {math.degrees(t):.1f} degrees', 11, GREEN)
    s.text(cx + r * math.sin(t) + 8, cy + r * math.cos(t) - 6, '1 - F = 0.950', 11, GREEN)
    s.text(500, 40, "Snell's law: sin(t) = eta sin(i),", 12, INK)
    s.text(500, 58, 'eta = index in / index out:', 12, INK)
    s.text(500, 76, '1 / 1.5 going in, 1.5 coming out.', 12, INK)
    s.text(500, 112, 'Fresnel: F is the share that', 12, INK)
    s.text(500, 130, 'reflects, 0.050 here; the', 12, INK)
    s.text(500, 148, 'curve below has every angle.', 12, INK)
    s.text(500, 184, 'Coming out, past 41.8 degrees', 12, INK)
    s.text(500, 202, 'sin(t) would be above 1: no', 12, INK)
    s.text(500, 220, 'refracted ray, F = 1: total', 12, INK)
    s.text(500, 238, 'internal reflection.', 12, INK)
    return s.html()


def curve():
    """Step 1: F by the angle of incidence, going into the glass and coming out of it."""
    s = Svg(760, 270, 'l143-curve')
    s.text(20, 18, 'F, the share reflected, by the angle from the normal', 12, INK, bold=True)
    x0, w, y0, h = 70, 620, 210, 170
    def X(deg): return x0 + deg / 90.0 * w
    def Y(v): return y0 - v * h
    s.line(x0, y0, x0 + w, y0, col=SOFT)
    s.line(x0, y0, x0, y0 - h, col=SOFT)
    for deg in (0, 15, 30, 45, 60, 75, 90):
        s.line(X(deg), y0, X(deg), y0 + 4, col=SOFT)
        s.text(X(deg), y0 + 16, f'{deg}', 10, SOFT, 'middle')
    for v in (0.0, 0.5, 1.0):
        s.text(x0 - 8, Y(v) + 4, f'{v:g}', 10, SOFT, 'end')
    for eta, col in ((1 / 1.5, BLUE), (1.5, RED)):
        pts = []
        for i in range(0, 901):
            deg = min(i / 10.0, 89.999)
            pts.append((X(deg), Y(fresnel(math.cos(math.radians(deg)), eta))))
        d = 'M' + ' L'.join(f'{x:.1f},{y:.1f}' for x, y in pts)
        s.parts.append(f'<path d="{d}" fill="none" stroke="{col}" stroke-width="1.5"/>')   # each curve in its label's colour
    s.text(X(47), Y(0.45), 'going in: 0.040 head on,', 11, BLUE)
    s.text(X(47), Y(0.45) + 14, 'rising to 1 only at grazing', 11, BLUE)
    s.text(X(43), Y(0.92), 'coming out: 1 past 41.8 degrees, total internal reflection', 11, RED)
    s.line(X(41.81), y0, X(41.81), Y(1.0), col=SOFT, dashed=True)
    s.text(20, 252, 'Both start at 0.04 head on, ((1.5 - 1) / (1.5 + 1))^2; coming out, F climbs to 1 by 41.8 degrees.', 12, INK)
    return s.html()


def _likeliest(px, py):
    """The shader's camera, slab test and Fresnel, in double, for pixel (px, py), taking at each surface the likelier
    branch. Returns each surface met, as (axis, outward normal positive, inside, angle from the normal in degrees, F),
    the leaving direction's y, and the share of the pixel this one path carries."""
    def norm(v):
        n = math.sqrt(sum(c * c for c in v))
        return [c / n for c in v]
    def cross(a, b):
        return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]
    eye = [1.8, 0.45, 2.2]
    fwd = norm([-c for c in eye])
    right = norm(cross(fwd, [0.0, 1.0, 0.0]))
    up = cross(right, fwd)
    u = ((px % 128 + 0.5) / 128.0 * 2.0 - 1.0) * 0.45
    v = (1.0 - (py + 0.5) / 128.0 * 2.0) * 0.45
    d = norm([fwd[i] + u * right[i] + v * up[i] for i in range(3)])
    o, inside, share, surfaces = eye[:], False, 1.0, []
    for _ in range(64):
        t0 = [(-0.5 - o[i]) / d[i] for i in range(3)]
        t1 = [(0.5 - o[i]) / d[i] for i in range(3)]
        lo, hi = [min(a, b) for a, b in zip(t0, t1)], [max(a, b) for a, b in zip(t0, t1)]
        tn, tf = max(lo), min(hi)
        if not inside and (tn > tf or tf < 1e-6):
            return surfaces, d[1], share                      # left the glass for good: the sky
        axis = hi.index(tf) if inside else lo.index(tn)
        n = [0.0, 0.0, 0.0]
        n[axis] = math.copysign(1.0, d[axis]) if inside else -math.copysign(1.0, d[axis])
        t = tf if inside else tn
        p = [o[i] + d[i] * t for i in range(3)]
        facing = [-c for c in n] if inside else n
        cosi = -sum(d[i] * facing[i] for i in range(3))
        eta = 1.5 if inside else 1.0 / 1.5
        F = fresnel(cosi, eta)
        surfaces.append(('xyz'[axis], n[axis] > 0, inside, math.degrees(math.acos(min(1.0, cosi))), F))
        if F >= 0.5:
            d = [d[i] + 2.0 * cosi * facing[i] for i in range(3)]
            o = [p[i] + facing[i] * 1e-4 for i in range(3)]
            share *= F
        else:
            cost = math.sqrt(1.0 - eta * eta * (1.0 - cosi * cosi))
            d = norm([eta * d[i] + (eta * cosi - cost) * facing[i] for i in range(3)])
            o = [p[i] - facing[i] * 1e-4 for i in range(3)]
            inside = not inside
            share *= 1.0 - F
    return surfaces, d[1], share


def paths():
    """Step 3: the likeliest path through two pixels, followed with the shader's own arithmetic (_likeliest)."""
    s = Svg(760, 250, 'l143-paths')
    names = {('z', True, False): 'in at the front, z = 0.5', ('y', False, True): 'the bottom, inside',
             ('x', False, True): 'the side x = -0.5, inside', ('z', False, True): 'out at the back, z = -0.5'}
    shares = []
    for r, (title, px, py, split) in enumerate([('the chevron, pixel (193, 92), in the split sky', 193, 92, True),
                                                 ('pixel (43, 61), in the uniform sky', 43, 61, False)]):
        surfaces, ly, share = _likeliest(px, py)
        assert len(surfaces) == 3, (px, py, surfaces)
        shares.append(share)
        steps = []
        for axis, positive, inside, deg, F in surfaces:
            total = F >= 1.0
            steps.append((names[(axis, positive, inside)], f'{deg:.1f} deg: F 1, total' if total else f'{deg:.1f} deg, F {F:.3f}',
                          'red' if total else 'blue'))
        value = (0.8 if ly > 0 else 0.1) if split else 0.6
        steps.append((f'the sky, going {"up" if ly > 0 else "down"}', f'y {ly:.3f}: {value:g}', 'green'))
        y = 34 + r * 86
        s.text(10, y - 8, title, 12, INK, bold=True)
        for k, (a, b, col) in enumerate(steps):
            x = 10 + k * 188
            if k:
                s.arrow(x - 16, y + 25, x - 2, y + 25)
            s.box(x, y, 170, 50, [a, b], col, 11, bold_first=True)
    s.text(10, 212, f'These two paths carry {shares[0]:.3f} and {shares[1]:.3f} of their pixels; the rest is what reflects where they go in', 12, INK)
    s.text(10, 232, 'and out. In the split sky the same ray as (43, 61)\'s, pixel (171, 61), would leave going down, into 0.1.', 12, INK)
    return s.html()


def choice():
    """Steps 2 and 13: reflect with probability F, else refract; the weight stays 1."""
    s = Svg(760, 250, 'l143-choice')
    s.box(10, 40, 200, 60, ['at a surface', 'F from Fresnel'], 'grey', 12, bold_first=True)
    s.arrow(210, 60, 268, 34)
    s.arrow(210, 80, 268, 110)
    s.box(270, 10, 220, 50, ['u < F: reflect', 'the weight stays 1'], 'amber', 12, bold_first=True)
    s.box(270, 86, 220, 50, ['else: refract', 'the weight stays 1'], 'green', 12, bold_first=True)
    s.text(510, 30, 'chosen F of the time, so on', 11, INK)
    s.text(510, 46, 'average it counts F: right', 11, INK)
    s.text(510, 106, 'chosen 1 - F of the time:', 11, INK)
    s.text(510, 122, 'it counts 1 - F: right', 11, INK)
    s.text(10, 170, 'Choosing with the probability already weighs each branch by it. Multiplying the weight by F as well counts it', 12, INK)
    s.text(10, 190, 'twice: each branch F^2 or (1 - F)^2, less than 1 in all, so light disappears wherever a surface both reflects', 12, INK)
    s.text(10, 210, 'and refracts. Where it reflects totally, F is 1 and 1^2 is 1: nothing is lost there.', 12, INK)
    s.text(10, 232, 'Measured: the uniform half 0.5667, not 0.6, with its darkest pixel 90 of 255.', 12, RED)
    return s.html()
