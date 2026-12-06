"""Lesson 38's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED, BLUE, GREEN = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A'


def route():
    s = Svg(760, 92, 'l38-route')
    s.box(10, 22, 168, 50, ['Steps 1 to 7', 'Fresnel, measured'], 'purple', 11, bold_first=True)
    s.arrow(179, 47, 191, 47)
    s.box(192, 22, 110, 50, ['Step 8', 'the task'], 'grey', 11, bold_first=True)
    s.arrow(303, 47, 315, 47)
    s.box(316, 22, 140, 50, ['Steps 9 and 10', 'the model, numbers'], 'blue', 11, bold_first=True)
    s.arrow(457, 47, 469, 47)
    s.box(470, 22, 130, 50, ['Step 11', 'your shader'], 'blue', 11, bold_first=True)
    s.arrow(601, 47, 613, 47)
    s.box(614, 22, 136, 50, ['Step 12', '4 of 4 checks'], 'green', 11, bold_first=True)
    return s.html()


def schlick():
    """Step 2: F against the angle, F0 = 0.04."""
    s = Svg(760, 296, 'l38-schlick')
    s.text(20, 22, 'Schlick\'s F against the angle at which the light meets the surface, F0 = 0.04', 13, INK, bold=True)
    x0, y0, w, h = 70, 230, 620, 180
    s.line(x0, y0, x0 + w, y0, col=INK)
    s.line(x0, y0, x0, y0 - h, col=INK)
    for d in (0, 30, 45, 60, 70, 80, 90):
        s.text(x0 + w * d / 90, y0 + 18, f'{d}', 11, INK, 'middle')
    s.text(x0 + w, y0 + 34, 'degrees', 11, SOFT, 'middle')
    for v in (0.0, 0.5, 1.0):
        s.text(x0 - 6, y0 - h * v + 4, f'{v:g}', 11, INK, 'end')
    pts = []
    for i in range(181):
        d = i / 2
        F = 0.04 + 0.96 * (1 - math.cos(math.radians(d))) ** 5
        pts.append(f'{x0 + w * d / 90:.1f},{y0 - h * F:.1f}')
    s.parts.append(f'<polyline points="{" ".join(pts)}" fill="none" stroke="{BLUE}" stroke-width="2"/>')
    s.text(x0 + 10, y0 - h * 0.04 - 8, 'F0 = 0.04 up to about 45 degrees', 11, BLUE)
    s.text(x0 + w * 80 / 90 - 8, y0 - h * 0.41, '0.41 at 80', 11, BLUE, 'end')
    s.text(x0 + w * 89 / 90 - 8, y0 - h * 0.92 + 4, '0.92 at 89', 11, BLUE, 'end')
    s.text(20, 282, 'The curve from Step 2\'s table: flat near F0, then almost all the rise in the last 30 degrees.', 12, INK)
    return s.html()


def angle():
    """Step 3: the parts of the surface that send L to V face H; the light meets them at the angle between H and L."""
    s = Svg(760, 290, 'l38-angle')
    s.text(20, 22, 'the parts of the surface that send the light to the eye face H; the light meets them at the angle H to L', 13, INK, bold=True)
    cx, cy = 380, 200
    s.line(160, cy + 18, 600, cy + 18, col=INK)   # the surface, with a small part of it tilted to face H sitting on it
    s.text(610, cy + 22, 'the surface', 11, SOFT)
    def at(deg, length):
        a = math.radians(deg)
        return cx + length * math.cos(a), cy - length * math.sin(a)
    # a small part of the surface facing H: at right angles to H, through the point
    (x1, y1), (x2, y2) = at(115 - 90, 46), at(115 + 90, 42)
    s.parts.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{BLUE}" stroke-width="5"/>')
    s.text(x1 + 6, y1 + 4, 'a part facing H', 11, BLUE)
    def ray(deg, length, label, col):
        x, y = at(deg, length)
        s.arrow(cx, cy, x, y)
        right = math.cos(math.radians(deg)) >= 0
        s.text(x + (8 if right else -8), y - 4, label, 12, col, 'start' if right else 'end')
    ray(165, 170, 'L, to the light', INK)
    ray(65, 150, 'V, to the eye', INK)
    ray(115, 140, 'H, half-way between L and V', BLUE)
    ray(90, 70, 'N', SOFT)
    def arc(d1, d2, r, label):
        (ax, ay), (bx, by) = at(d1, r), at(d2, r)
        s.parts.append(f'<path d="M {ax:.1f} {ay:.1f} A {r} {r} 0 0 0 {bx:.1f} {by:.1f}" fill="none" stroke="{RED}" stroke-width="1.5"/>')
        mx, my = at((d1 + d2) / 2, r + 14)
        s.text(mx, my + 4, label, 12, RED, 'middle')
    arc(65, 115, 100, 'θ')
    arc(115, 165, 100, 'θ')
    s.text(20, 258, 'H is half-way between L and V, so the angle θ from H to L equals the angle θ from H to V:', 12, INK)
    s.text(20, 276, 'Schlick\'s cosine is cos θ = H · V.', 12, INK)
    return s.html()


def split():
    """Step 4: the light arriving, split by F."""
    s = Svg(760, 200, 'l38-split')
    s.text(20, 22, 'the light arriving, split once: F of it reflected at the surface, 1 - F let in', 13, INK, bold=True)
    s.box(20, 50, 200, 60, ['the light arriving', 'times the cosine to it'], 'amber', 12, bold_first=True)
    s.box(280, 40, 220, 44, ['F: reflected at the surface', 'the specular lobe'], 'blue', 12, bold_first=True)
    s.box(280, 96, 220, 44, ['1 - F: let in', 'the diffuse, the albedo of it back'], 'green', 12, bold_first=True)
    s.arrow(221, 70, 278, 62)
    s.arrow(221, 90, 278, 118)
    s.box(560, 60, 180, 60, ['sent back', 'about 1 of it, at most'], 'grey', 12, bold_first=True)
    s.arrow(501, 62, 558, 82)
    s.arrow(501, 118, 558, 98)
    s.text(20, 170, 'Without 1 - F on the diffuse, the light F reflects is counted twice: once as specular, once as diffuse.', 12, INK)
    return s.html()
