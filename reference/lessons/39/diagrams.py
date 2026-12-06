"""Lesson 39's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED, BLUE, GREEN = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A'


def route():
    s = Svg(760, 92, 'l39-route')
    s.box(10, 22, 168, 50, ['Steps 1 to 7', 'facets, measured'], 'purple', 11, bold_first=True)
    s.arrow(179, 47, 191, 47)
    s.box(192, 22, 110, 50, ['Step 8', 'the task'], 'grey', 11, bold_first=True)
    s.arrow(303, 47, 315, 47)
    s.box(316, 22, 140, 50, ['Steps 9 and 10', 'the model, numbers'], 'blue', 11, bold_first=True)
    s.arrow(457, 47, 469, 47)
    s.box(470, 22, 130, 50, ['Step 11', 'your shader'], 'blue', 11, bold_first=True)
    s.arrow(601, 47, 613, 47)
    s.box(614, 22, 136, 50, ['Step 12', '6 + 1 checks'], 'green', 11, bold_first=True)
    return s.html()


def facets():
    """Step 1: a rough surface as tiny mirrors; only those facing H send L to V."""
    s = Svg(760, 300, 'l39-facets')
    s.text(20, 22, 'a rough surface, close up: tiny flat mirrors, each facing its own way', 13, INK, bold=True)
    # the directions, drawn once: L and V 60 degrees either side of H, H 15 degrees right of straight up
    ox, oy = 220, 120
    def ray(deg, length, label, col):
        r = math.radians(deg)
        x, y = ox + length * math.cos(r), oy - length * math.sin(r)
        s.arrow(ox, oy, x, y)
        right = math.cos(r) >= 0
        s.text(x + (6 if right else -6), y - 2, label, 12, col, 'start' if right else 'end')
    ray(135, 70, 'L, to the light', INK)
    ray(15, 70, 'V, to the eye', INK)
    ray(75, 74, 'H', BLUE)
    # the surface: segments 40 wide, rising and falling by hand-picked amounts; those falling 11 to the right lie at
    # right angles to H (11 / 40 is tan 15 degrees, near enough), and are drawn blue with their normals
    dys = [-18, 11, -8, 20, 11, -25, 0, 11, -14, 18, -12, 11, -16, 6, 11, -10]
    pts = [(60, 210)]
    for dy in dys:
        pts.append((pts[-1][0] + 40, pts[-1][1] + dy))
    hdeg = 75
    for (x1, y1), (x2, y2) in zip(pts, pts[1:]):
        normal = math.degrees(math.atan2(-(y2 - y1), x2 - x1)) + 90   # the facet's normal, degrees from the right, up positive
        facing = abs(normal - hdeg) < 1
        if facing:
            s.parts.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="{BLUE}" stroke-width="4"/>')
            mx, my = (x1 + x2) / 2, (y1 + y2) / 2
            r = math.radians(normal)
            s.arrow(mx, my, mx + 44 * math.cos(r), my - 44 * math.sin(r))
        else:
            s.line(x1, y1, x2, y2, col=INK)
    s.text(20, 262, 'Each facet is a mirror: it sends the light from L to V only if its normal is H, half-way between them: the blue', 12, INK)
    s.text(20, 282, 'ones, their normals drawn. D says how densely the facets face H; G how many of those are reached.', 12, INK)
    return s.html()


def shadowing():
    """Step 4: part of a facet facing the light, in the shadow of the ridge before it; part of one facing the eye, hidden."""
    s = Svg(760, 250, 'l39-shadowing')
    s.text(20, 22, 'at a glancing angle, facets block one another: from the light (shadowing) and from the eye (masking)', 13, INK, bold=True)
    base, top = 150, 100
    pts = [(100 + 60 * i, base if i % 2 == 0 else top) for i in range(11)]
    for (x1, y1), (x2, y2) in zip(pts, pts[1:]):
        s.line(x1, y1, x2, y2, col=INK)
    k = 0.414   # how steeply the light, and the eye's line of sight, fall: down 0.414 for every 1 across
    # the light, from the upper left, grazing the peak at (160, 100); past it, the shadow's edge, on the slope 220 -> 280
    s.arrow(40, top - k * 120, 160, top)
    s.parts.append(f'<line x1="160" y1="100" x2="240.3" y2="133.2" stroke="{SOFT}" stroke-width="1.5" stroke-dasharray="5 4"/>')
    s.parts.append(f'<line x1="220" y1="150" x2="240.3" y2="133.2" stroke="{RED}" stroke-width="4"/>')
    s.text(40, top - k * 120 - 8, 'light at a slant', 11, INK)
    s.text(70, 180, 'faces the light, but in the shadow', 11, RED)
    s.text(70, 196, 'of the ridge before it', 11, RED)
    # the eye, from the upper right, its sight grazing the peak at (640, 100); past it, hidden, on the slope 520 -> 580
    s.arrow(740, top - k * 100, 640, top)
    s.parts.append(f'<line x1="640" y1="100" x2="560" y2="133.3" stroke="{SOFT}" stroke-width="1.5" stroke-dasharray="5 4"/>')
    s.parts.append(f'<line x1="560" y1="133.3" x2="580" y2="150" stroke="{RED}" stroke-width="4"/>')
    s.text(740, top - k * 100 - 8, 'eye at a slant', 11, INK, 'end')
    s.text(740, 180, 'faces the eye, but hidden', 11, RED, 'end')
    s.text(740, 196, 'behind the ridge before it', 11, RED, 'end')
    s.text(20, 232, 'G is the share of the facets facing H that both the light and the eye reach: near 1 square on, falling at a slant.', 12, INK)
    return s.html()


def terms():
    """Step 3: the three terms and the division, in words."""
    return flow('l39-terms', [
        ('start', ['the specular part of the BRDF', 'in the form renderers call Cook and Torrance\'s']),
        ('do', ['D: GGX, how densely the facets face H', 'written in a, the roughness squared']),
        ('do', ['G: Smith, the share of them reached', 'one factor for the light, one for the eye']),
        ('do', ['F: Schlick, Lesson 38', 'what each of them reflects']),
        ('end', ['D times G times F, over 4 cos(to L) cos(to V)', 'the 4 cos cos turns the facets\' density', 'into the surface\'s BRDF']),
    ], main_w=500, side_w=150, size=12)
