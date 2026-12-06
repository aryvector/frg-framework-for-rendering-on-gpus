"""Lesson 132's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A'


def route():
    s = Svg(760, 160, 'l132-route')
    rows = [
        (22, [(150, ['Steps 1 to 7', 'the seams, measured'], 'purple'), (90, ['Step 8', 'the files'], 'grey'),
              (100, ['Steps 9 to 11', 'two moons'], 'blue'), (110, ['Step 12', 'the shadow ray'], 'green'),
              (110, ['Step 13', "Hanika's shift"], 'green'), (110, ['Step 14', 'the seams'], 'green')]),
        (96, [(100, ['Steps 15, 16', 'a salt flat'], 'blue'), (130, ['Step 17', 'pipeline and table'], 'blue'),
              (130, ['Step 18', 'shadow rays'], 'green'), (130, ['Step 19', 'the mirror'], 'green'),
              (90, ['Step 20', 'run it'], 'grey')]),
    ]
    for y, boxes in rows:
        x = 10
        for k, (w, text, col) in enumerate(boxes):
            if k:
                s.arrow(x - 9, y + 25, x - 1, y + 25)
            s.box(x, y, w, 50, text, col, 11, bold_first=True)
            x += w + 10
    s.text(10, 14, 'App A, two moons: Steps 9 to 14', 10, SOFT)
    s.text(10, 90, 'App B, a salt flat at sundown: Steps 15 to 19', 10, SOFT)
    return s.html()


def terminator():
    """Steps 1 and 12: facets near the terminator, and a shadow ray from a facet that faces just away from the light."""
    s = Svg(760, 330, 'l132-terminator')
    s.text(20, 18, 'a slice through a low-poly sphere at the terminator, heights drawn twice as tall', 12, INK, bold=True)
    cx, cy, r = 380, 640, 560
    def V(deg): return (cx + r * math.cos(math.radians(deg)), cy - r * math.sin(math.radians(deg)))
    def Y(pt): return (pt[0], 80 + 2.0 * (pt[1] - 80))          # heights drawn twice as tall
    arc = 'M' + ' L'.join(f'{Y(V(d))[0]:.1f},{Y(V(d))[1]:.1f}' for d in range(62, 119, 1))
    s.path(arc, dashed=True, arrow=False)
    s.text(40, 110, 'the round surface the normals describe', 10, SOFT)
    for a, b in ((62, 90), (90, 118)):
        s.line(*Y(V(a)), *Y(V(b)), col=INK)
    s.text(470, 236, 'the flat facets the rays meet', 10, INK)
    top, left = V(90), V(118)
    # p 0.3 of the way from the top vertex to the left one: its blended normal, at 98.3 degrees, faces the light (at
    # 11.3 degrees, slope 0.2) just, by 0.052; its facet's normal, at 104 degrees, faces just away, by -0.047.
    p = (0.7 * top[0] + 0.3 * left[0], 0.7 * top[1] + 0.3 * left[1])
    # the ray towards the light, slope 0.2 upwards, until it meets the facet from 62 to 90 degrees
    a, b = V(62), top
    d = (1.0, -0.2)
    ex, ey = a[0] - b[0], a[1] - b[1]
    den = d[0] * ey - d[1] * ex
    t = ((b[0] - p[0]) * ey - (b[1] - p[1]) * ex) / den
    hit = Y((p[0] + t * d[0], p[1] + t * d[1]))
    p = Y(p)
    s.arrow(p[0], p[1], hit[0] - 3, hit[1] + 1.2)
    s.path(f'M{hit[0]:.1f},{hit[1]:.1f} L{hit[0] + 130:.1f},{hit[1] - 52:.1f}', dashed=True, arrow=True)
    s.text(hit[0] + 136, hit[1] - 50, 'towards the light', 11, INK)
    s.rect(p[0] - 4, p[1] - 4, 8, 8, 'red', rx=4)
    s.text(p[0], p[1] + 24, 'p', 11, RED, 'middle')
    s.rect(hit[0] - 4, hit[1] - 4, 8, 8, 'amber', rx=4)
    s.text(470, 140, 'orange: the next facet,', 10, RED, 'end')         # inside the mesh, below both facets
    s.text(470, 154, 'met from inside', 10, RED, 'end')
    s.text(20, 270, 'At p the smooth normal faces the light, just: the pixel should be dimly lit.', 11, INK)
    s.text(20, 288, 'But p\'s own facet faces just away from it, so the ray towards the light runs inside the mesh,', 11, RED)
    s.text(20, 306, 'meets the next facet, and the pixel is drawn in shadow: a step along the terminator.', 11, RED)
    return s.html()


def shift():
    """Steps 2 and 13: Hanika's shift, for one vertex of the triangle."""
    s = Svg(760, 280, 'l132-shift')
    s.text(20, 18, 'Hanika\'s shift: for each vertex, p lifted onto that vertex\'s tangent plane if it lies below it', 12, INK, bold=True)
    s.line(60, 220, 700, 220, col=INK)
    s.text(704, 224, 'the facet', 10, INK)
    s.rect(96, 216, 8, 8, 'grey', rx=4)
    s.text(84, 244, 'vertex A', 10, INK)
    s.arrow(100, 220, 60, 140)
    s.text(40, 132, 'nA', 11, INK)
    s.line(100, 220, 420, 60, col=BLUE)                       # the tangent plane at A, perpendicular to nA
    s.text(330, 84, 'A\'s tangent plane', 10, BLUE)
    s.rect(316, 216, 8, 8, 'red', rx=4)
    s.text(300, 244, 'p, on the facet', 10, RED)
    s.path('M320,220 L278,136', dashed=True, arrow=True)
    s.rect(272, 128, 8, 8, 'green', rx=4)
    s.text(262, 132, 'A + tA', 10, GREEN, 'end')
    s.text(420, 150, 'tA: from A to p; if it points below the', 11, INK)
    s.text(420, 168, 'plane, its part along nA is taken away', 11, INK, bold=True)
    s.text(420, 196, 'the same for B and C; the three lifted points', 11, INK)
    s.text(420, 212, 'blended by the barycentrics; then the offset', 11, INK)
    s.text(20, 268, 'The shifted point lands about as far outside the round surface as the facet sags inside: less on a finer mesh.', 11, INK)
    return s.html()

def grazing():
    """Steps 5 and 18: a ray that leaves a surface, started a hair below it, steeply and at a grazing angle."""
    s = Svg(760, 320, 'l132-grazing')
    s.text(20, 18, 'the start a hair below the flat, h, drawn far larger than it is', 12, INK, bold=True)
    s.line(40, 150, 690, 150, col=INK)
    s.text(694, 154, 'the flat', 10, INK)
    # the start p, h below the flat
    px, py = 120, 166
    s.rect(px - 4, py - 4, 8, 8, 'red', rx=4)
    s.text(px - 10, py + 4, 'p', 11, RED, 'end')
    s.line(px + 18, 150, px + 18, 166, col=SOFT)
    s.text(px + 24, 164, 'h', 10, SOFT)
    # steep: crosses the flat soon, inside tmin
    s.arrow(px, py, px + 40, 40)
    s.text(px + 46, 44, 'steep: back above the flat at h / sin(steep),', 10, GREEN)
    s.text(px + 46, 58, 'inside tmin: that crossing is ignored', 10, GREEN)
    # tmin marked along the grazing ray
    ex, ey = 680, 122                     # the grazing ray's end
    dx, dy = ex - px, ey - py
    t = (150 - py) / dy                    # where it crosses the flat
    cx = px + t * dx
    s.arrow(px, py, ex, ey)
    s.rect(cx - 4, 146, 8, 8, 'amber', rx=4)
    s.text(cx, 210, 'grazing: it crosses the flat out here, at h / sin(grazing),', 10, RED, 'middle')
    s.text(cx, 224, 'past tmin: a hit on the surface it left', 10, RED, 'middle')
    tm = 0.18                              # tmin, drawn along the ray
    s.line(px + tm * dx, py + tm * dy - 8, px + tm * dx, py + tm * dy + 8, col=BLUE)
    s.text(px + tm * dx, py + tm * dy + 22, 'tmin', 10, BLUE, 'middle')
    s.text(20, 260, 'A fixed tmin clears a start h below only where h / sin(angle) is shorter than tmin: at a grazing angle it is not.', 11, INK)
    s.text(20, 278, "Lesson 129's OffsetRayOrigin moves the start above the flat, past anything rounding can do there, and the ray", 11, INK)
    s.text(20, 296, 'leaves with tmin 0: at any angle it is already on the right side.', 11, INK, bold=True)
    return s.html()


def records():
    """Step 16: App B's hit records: the flat's block of 2, the cairns' shared block of 4."""
    s = Svg(760, 230, 'l132-records')
    s.text(20, 18, "App B's six hit records: offset + geometry x 2 + ray type", 12, INK, bold=True)
    names = [('0', 'flat', 'colour', 'green'), ('1', 'flat', 'shadow', 'grey'), ('2', 'stone', 'colour', 'blue'),
             ('3', 'stone', 'shadow', 'grey'), ('4', 'cap', 'colour', 'blue'), ('5', 'cap', 'shadow', 'grey')]
    x0, w = 40, 110
    for k, (n, geo, ray, col) in enumerate(names):
        s.box(x0 + k * w, 40, w - 6, 56, ['record ' + n, geo + ', ' + ray], col, 11, bold_first=True)
    s.line(x0, 108, x0 + 2 * w - 6, 108, col=GREEN)
    s.text(x0, 124, 'the flat: offset 0, its own block', 10, GREEN)
    s.line(x0 + 2 * w, 108, x0 + 6 * w - 6, 108, col=BLUE)
    s.text(x0 + 2 * w, 124, 'every cairn: offset 2, one shared block', 10, BLUE)
    s.text(20, 156, 'A colour ray (ray type 0) that hits a cairn\'s cap (geometry 1): 2 + 1 x 2 + 0 = record 4.', 11, INK)
    s.text(20, 174, 'A shadow ray (ray type 1) that hits the same cap: 2 + 1 x 2 + 1 = record 5, the shadow group.', 11, INK)
    s.text(20, 192, 'Records 0, 2 and 4 carry a material after their handle: a colour, and a stone\'s centre.', 11, INK)
    s.text(20, 210, 'Traced with a stride of 1, the cap\'s colour ray reads 2 + 1 + 0 = record 3: the stone\'s shadow record.', 11, RED)
    return s.html()
