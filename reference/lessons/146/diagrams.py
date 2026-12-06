"""Lesson 146's figures."""
from pathlib import Path
import math
import re
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT, RED, BLUE, GREEN, AMBER = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A', '#B7791F'


def route():
    s = Svg(760, 150, 'l146-route')
    rows = [[(150, ['Steps 1 to 4', '32 lights, measured'], 'purple'), (150, ['Steps 5 to 7', 'two apps, measured'], 'purple'),
             (110, ['Step 8', 'two apps'], 'grey'), (150, ['Steps 9 to 13', 'App A: 1,024 lights'], 'blue'),
             (150, ['Steps 14 to 18', 'App B: the reservoirs'], 'blue')],
            [(110, ['Step 19', 'run it'], 'grey')]]
    y = 14
    for row in rows:
        x = 10
        for k, (w, text, col) in enumerate(row):
            if k:
                s.arrow(x - 9, y + 25, x - 1, y + 25)
            s.box(x, y, w - 10, 50, text, col, 11, bold_first=True)
            x += w
        y += 70
    s.text(130, 110, 'App A: 4 shadow rays a pixel, to lights chosen uniformly (left) or kept by a reservoir of 32 (right).', 11, SOFT)
    s.text(130, 128, 'App B: a reservoir a pixel, stored; the floor lit through it, a heat-map of it, and every one checked.', 11, SOFT)
    return s.html()


def bands():
    """Step 1: the four ways to choose the light for one shadow ray."""
    s = Svg(760, 250, 'l146-bands')
    rows = [('A: uniformly', 'each light 1 / 32', '', 'counts 32 x c_k x V', 'red'),
            ('B: by power', 'light k: I_k / 15.13', '', 'counts c_k x V / p_k', 'amber'),
            ('C: RIS of 8', '8 uniform candidates,', 'one kept by c_k', 'counts W x c_y x V', 'blue'),
            ('D: RIS of 32', '32 candidates,', 'one kept by c_k', 'counts W x c_y x V', 'green')]
    for k, (a, b, c, d, col) in enumerate(rows):
        x = 10 + k * 187
        s.box(x, 20, 180, 92, [a, b, c, d] if c else [a, b, d], col, 11, bold_first=True)
    s.text(10, 146, 'c_k, the light\'s contribution without its shadow, is a few multiplications: the reservoir can afford', 12, INK)
    s.text(10, 166, '8 or 32 of them. V, the shadow ray, is the cost, and every band traces the same four a pixel.', 12, INK)
    s.text(10, 196, 'Power knows a light is bright; c_k also knows it is near, and above this point rather than off to the side.', 12, INK)
    s.text(10, 216, 'Neither knows whether the box is in the way: only V does.', 12, INK)
    return s.html()


def _lights():
    """The table of 32 lights, (x, y, z, power), read from Part 1's shader itself."""
    src = (Path(__file__).resolve().parent / 'renders' / 'shaders' / 'shader.comp').read_text()
    table = src.split('const vec4 kLights[32] = vec4[](', 1)[1].split(');', 1)[0]
    lights = [tuple(float(v) for v in m.split(',')) for m in re.findall(r'vec4\(([^)]*)\)', table)]
    assert len(lights) == 32
    return lights


def _pixel_rows(p, count):
    """For floor point p: the lights with the largest c_k, as (light, power, power's share, c_k's share, hidden), c_k the
    shader's Contribution and 'hidden' a segment-box test against x [-0.5, 0.5], y [0.25, 0.55], z [-0.35, 0.35]."""
    lights = _lights()
    def c(l):
        d = [l[i] - p[i] for i in range(3)]
        d2 = sum(v * v for v in d)
        return 0.5 / math.pi * l[3] * max(d[1], 0.0) / math.sqrt(d2) / d2
    def hidden(l):
        lo, hi, t0, t1 = (-0.5, 0.25, -0.35), (0.5, 0.55, 0.35), 0.0, 1.0
        for i in range(3):
            d = l[i] - p[i]
            if d == 0.0:
                if not lo[i] <= p[i] <= hi[i]:
                    return False
                continue
            a, b = sorted(((lo[i] - p[i]) / d, (hi[i] - p[i]) / d))
            t0, t1 = max(t0, a), min(t1, b)
        return t0 <= t1
    cs = [c(l) for l in lights]
    total_c, total_p = sum(cs), sum(l[3] for l in lights)
    order = sorted(range(32), key=lambda k: -cs[k])[:count]
    return [(k, lights[k][3], lights[k][3] / total_p, cs[k] / total_c, hidden(lights[k])) for k in order]


def pixel():
    """Step 2: at a floor point in the box's shadow, the eight largest c_k, power's share and c_k's share."""
    s = Svg(760, 330, 'l146-pixel')
    rows = _pixel_rows((0.203, 0.0, 0.492), 8)
    s.text(10, 18, 'pixel (38, 95) of a band, the floor at (0.203, 0, 0.492), in the shadow: each light\'s chance by power and by c_k', 12, INK, bold=True)
    s.text(10, 40, 'light, power', 11, SOFT)
    s.text(150, 40, 'by power', 11, AMBER)
    s.text(400, 40, 'by c_k', 11, BLUE)
    for k, (light, power, pp, pc, hidden) in enumerate(rows):
        y = 52 + k * 28
        s.text(10, y + 14, f'light {light}, {power:.3f}', 11, INK)
        s.rect(150, y + 2, pp * 1100, 16, 'amber', 2)
        s.text(150 + pp * 1100 + 6, y + 14, f'{pp:.3f}', 10, SOFT)
        s.rect(400, y + 2, pc * 1100, 16, 'blue', 2)
        s.text(400 + pc * 1100 + 6, y + 14, f'{pc:.3f}' + (', hidden by the box' if hidden else ''), 10, RED if hidden else SOFT)
    top = rows[0]
    assert top[4], 'the largest c_k is meant to be hidden'
    s.text(10, 300, f'Light {top[0]} gives this point the most, {100 * top[3]:.1f}% of all c_k, and the box hides it: RIS sends many shadow rays', 12, INK)
    s.text(10, 320, 'here to lights that come back dark. c_k leaves the shadow out; only the shadow ray sees the box.', 12, INK)
    return s.html()


def ris():
    """Steps 5 and 13: one shadow ray of App A's right half."""
    s = Svg(760, 230, 'l146-ris')
    s.box(10, 20, 150, 64, ['32 candidates', 'drawn uniformly,', 'chance 1 / 1024 each'], 'grey', 11, bold_first=True)
    s.arrow(162, 52, 178, 52)
    s.box(180, 20, 170, 64, ['each weighed', 'w = target x 1024', 'target = b cos / d^2'], 'blue', 11, bold_first=True)
    s.arrow(352, 52, 368, 52)
    s.box(370, 20, 170, 64, ['the reservoir', 'sum += w; kept when', 'u x sum < w'], 'purple', 11, bold_first=True)
    s.arrow(542, 52, 558, 52)
    s.box(560, 20, 190, 64, ['one shadow ray', 'to the light kept;', 'adds c x V x W'], 'green', 11, bold_first=True)
    s.text(10, 116, 'A candidate costs a few multiplications and no ray: its target is what the light would give this point', 12, INK)
    s.text(10, 136, 'if nothing were in the way. The shadow ray, the costly part, goes only to the light kept.', 12, INK)
    s.text(10, 166, 'W = sum / (32 x target of the light kept). The light kept came up in proportion to its weight, and W', 12, INK)
    s.text(10, 186, 'divides that out again: c x V x W averages the light at the point, whatever was drawn (Lesson 145).', 12, INK)
    s.text(10, 214, 'The left half spends the same ray on one light drawn uniformly, counted 1,024 times.', 12, SOFT)
    return s.html()


def passes():
    """Steps 5 and 17: App B's frame."""
    s = Svg(760, 250, 'l146-passes')
    s.box(10, 20, 170, 64, ['frame k starts', 'the CPU checks frame', "k - 1's reservoirs"], 'amber', 11, bold_first=True)
    s.arrow(182, 52, 198, 52)
    s.box(200, 20, 150, 64, ['the lamps change', 'a row out, a row lit;', 'the list written'], 'grey', 11, bold_first=True)
    s.arrow(352, 52, 368, 52)
    s.box(370, 20, 180, 64, ['pass 0: left half', 'a reservoir a pixel,', 'stored; one shadow ray'], 'blue', 11, bold_first=True)
    s.arrow(552, 52, 568, 52)
    s.box(570, 20, 180, 64, ['pass 1: right half', 'the heat-map of the', 'buffer; the 7 tiles'], 'purple', 11, bold_first=True)
    s.box(370, 120, 380, 40, ['the reservoirs: 65,536 of 16 bytes: kept slot, sum, count, W'], 'green', 11)
    s.arrow(460, 86, 460, 118)
    s.arrow(660, 118, 660, 86)
    s.path('M 370 140 L 95 140 L 95 86')
    s.text(10, 186, 'Pass 1 reads what pass 0 wrote: a barrier between them. The CPU reads it at the start of the next frame,', 12, INK)
    s.text(10, 206, 'after the fence, before the lamps change, so the slots it checks against are the ones the reservoirs chose from.', 12, INK)
    s.text(10, 232, 'weightSum / count: the reservoir\'s estimate of all the light that could reach the point; W = that / target kept.', 11, SOFT)
    return s.html()


def slots():
    """Step 16: the table's slots over the four frames."""
    s = Svg(760, 250, 'l146-slots')
    frames = [('frame 0', [('0 to 39', 'rows 0 to 4', 'green'), ('40 to 47', 'never used', 'grey')]),
              ('frame 1', [('0 to 7', 'given back: waiting', 'amber'), ('8 to 39', 'rows 1 to 4', 'green'), ('40 to 47', 'row 5', 'green')]),
              ('frame 2', [('0 to 7', 'row 6', 'green'), ('8 to 15', 'given back: waiting', 'amber'), ('16 to 47', 'rows 2 to 5', 'green')]),
              ('frame 3', [('0 to 15', 'rows 6, 7', 'green'), ('16 to 23', 'given back: waiting', 'amber'), ('24 to 47', 'rows 3 to 5', 'green')])]
    y = 16
    for name, parts in frames:
        s.text(10, y + 26, name, 12, INK, bold=True)
        x = 90
        for slotsText, what, col in parts:
            w = 210 if len(parts) == 3 else 315
            s.box(x, y, w - 8, 42, ['slots ' + slotsText, what], col, 11, bold_first=True)
            x += w
        y += 52
    s.text(10, 232, 'A slot given back waits one frame (1 frame in flight), then is given out first. 48 slots: 40 lit + 8 changed x 1.', 11, SOFT)
    return s.html()
