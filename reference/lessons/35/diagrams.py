"""Lesson 35's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED, BLUE = '#2D3748', '#718096', '#C53030', '#2B6CB0'


def route():
    s = Svg(760, 92, 'l35-route')
    s.box(14, 22, 150, 50, ['Steps 1 to 8', 'the rule, measured'], 'purple', 12, bold_first=True)
    s.arrow(166, 47, 180, 47)
    s.box(182, 22, 120, 50, ['Step 9', 'the task'], 'grey', 12, bold_first=True)
    s.arrow(304, 47, 318, 47)
    s.box(320, 22, 240, 50, ['Steps 10 to 12', 'maths, numbers, your shader'], 'blue', 12, bold_first=True)
    s.arrow(562, 47, 576, 47)
    s.box(578, 22, 168, 50, ['Step 13', '4 of 4 checks'], 'green', 12, bold_first=True)
    return s.html()


def rule():
    """What a BRDF is, how a shader uses it, and the rule it must keep."""
    s = Svg(760, 192, 'l35-rule')
    s.text(20, 22, 'a BRDF: of the light arriving from L, how much leaves towards V, per unit of solid angle', 13, INK, bold=True)
    s.box(20, 46, 210, 64, ['the light arriving', 'kLight: per unit of area,', 'facing the light square on'], 'amber', 12, bold_first=True)
    s.box(275, 46, 210, 64, ['on this surface', 'times cos(angle to L):', 'it is spread out'], 'blue', 12, bold_first=True)
    s.box(530, 46, 210, 64, ['leaving towards V', 'times f(L, V),', 'the BRDF'], 'green', 12, bold_first=True)
    s.arrow(231, 78, 273, 78)
    s.arrow(486, 78, 528, 78)
    s.box(20, 126, 720, 52, ['colour = f × kLight × cos(angle to L), never below 0', 'the BRDF, times the light arriving, once'], 'grey', 12)
    return s.html()


def lobe():
    """pow(cos a, s) for s = 8 and 128, plain and times (s + 8) / (8 pi): narrower, and taller only with the factor."""
    s = Svg(760, 300, 'l35-lobe')
    s.text(20, 22, 'the lobe against the angle between N and H, plain (left) and times (s + 8) / (8 pi) (right)', 13, INK, bold=True)
    for x0, peak, title in ((50, 1.0, 'plain: the peak is 1 for every s'), (420, 6.0, 'normalised: the peak grows with s')):
        w, h, y0 = 280, 170, 240
        s.text(x0, 50, title, 11, INK)
        s.line(x0, y0, x0 + w, y0, col=INK)
        s.line(x0, y0, x0, y0 - h, col=INK)
        s.text(x0, y0 + 18, '0', 11, INK, 'middle')
        s.text(x0 + w, y0 + 18, '90 degrees', 11, INK, 'middle')
        s.text(x0 - 6, y0 - h + 4, f'{peak:g}', 11, INK, 'end')
        for sh, col in ((8, BLUE), (128, RED)):
            k = 1.0 if peak == 1.0 else (sh + 8) / (8 * math.pi)
            pts = []
            for i in range(91):
                v = k * math.cos(math.radians(i)) ** sh
                pts.append(f'{x0 + w * i / 90:.1f},{y0 - h * min(v, peak) / peak:.1f}')
            s.parts.append(f'<polyline points="{" ".join(pts)}" fill="none" stroke="{col}" stroke-width="2"/>')
        # each label beside its own curve, with no line through it
        if peak == 1.0:
            # s = 8 right of where it has fallen to half; s = 128 right of where it has fallen to 0.35, which is
            # between the two curves (the s = 8 curve is still above 0.5 there)
            a8 = math.degrees(math.acos(0.5 ** (1 / 8)))
            s.text(x0 + w * a8 / 90 + 8, y0 - h * 0.5, 's = 8', 11, BLUE)
            a128 = math.degrees(math.acos(0.35 ** (1 / 128)))
            s.text(x0 + w * a128 / 90 + 8, y0 - h * 0.35, 's = 128', 11, RED)
        else:
            # s = 8 low and broad: just above its curve, right of where s = 128 has come down to the axis
            s.text(x0 + 60, y0 - 26, 's = 8', 11, BLUE)
            k128 = 136 / (8 * math.pi)
            s.text(x0 + 24, y0 - h * k128 / peak + 10, 's = 128', 11, RED)
    s.text(20, 284, 'Narrower and no taller, the plain lobe reflects less as s grows; the factor makes the narrow lobe taller.', 12, INK)
    return s.html()


def whole():
    """Step 10: the model, in the order it is worked out, in words."""
    return flow('l35-whole', [
        ('start', ['N, L, V and H', 'each made unit length, as in Lesson 09']),
        ('do', ['the diffuse part', 'the albedo over π: the same towards every V']),
        ('do', ['the specular part', 'kSpecular, times the factor (s + 8) / (8π), times the cosine', 'from N to H, never below 0, to the power s: white'], 'amber'),
        ('do', ['f, the BRDF', 'the two parts added']),
        ('end', ['the colour', 'f times the light arriving: kLight times the cosine to L, never below 0']),
    ], main_w=560, side_w=150, size=12)
