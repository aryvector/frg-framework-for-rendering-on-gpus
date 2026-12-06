"""Lesson 14's figures. The timings are read from renders/make.out, so the bars are the measured ones."""
from pathlib import Path
import re
from decimal import Decimal, ROUND_HALF_UP
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

HERE = Path(__file__).resolve().parent


def measured(middle=False):
    """{name: (lowest, highest)} of the three runs' median ms per frame in make.out; with middle, the median of the three."""
    out, on = {}, False
    for line in (HERE / 'renders' / 'make.out').read_text().splitlines():
        if line.startswith('median ms per frame'):
            on = True
            continue
        if on:
            m = re.match(r'^  (\w+)\s+([\d.]+)\s+([\d.]+)\s+([\d.]+)$', line)
            if not m:
                break
            v = sorted(float(x) for x in m.groups()[1:])
            out[m.group(1)] = v[1] if middle else (v[0], v[2])
    return out


def ms(v, decimal=False):
    """A time as the page writes it, rounded half up (13.45 is 13.5): whole milliseconds from 20 up, one decimal
    below; with decimal, one decimal always."""
    q = Decimal('0.1') if decimal or v < 20 else Decimal('1')
    return str(Decimal(str(v)).quantize(q, rounding=ROUND_HALF_UP))


def route():
    s = Svg(760, 92, 'l14-route')
    s.box(10, 22, 190, 50, ['Steps 1 to 5', 'measure, change one thing'], 'purple', 11, bold_first=True)
    s.arrow(201, 47, 217, 47)
    s.box(218, 22, 150, 50, ['Step 6', 'the task'], 'purple', 11, bold_first=True)
    s.arrow(369, 47, 385, 47)
    s.box(386, 22, 190, 50, ['Steps 7 to 10', 'measure, maths, your shader'], 'blue', 11, bold_first=True)
    s.arrow(577, 47, 593, 47)
    s.box(594, 22, 156, 50, ['Step 11', '10 of 10, and --bench'], 'green', 11, bold_first=True)
    return s.html()


def costs():
    """The measured medians, one change at a time: a bar from the lowest to the highest of the three runs."""
    t = measured()
    rows = [('slow', "the colleague's shader, 64 lights", 'blue'),
            ('half', '32 lights instead of 64', 'grey'),
            ('noexp', 'without exp (a cheaper falloff)', 'grey'),
            ('nocos', 'without the colour\'s cos (one colour)', 'grey'),
            ('dots', 'only the 64 distances, nothing else', 'grey'),
            ('mul', '/ 8.0 written as * 0.125', 'amber')]
    s = Svg(760, 70 + 34 * len(rows), 'l14-costs')
    s.text(20, 20, 'median ms per frame at 1024 by 1024 on the course\'s machine; each bar spans three runs', 13, '#2D3748', bold=True)
    top = max(hi for _, hi in t.values())
    step = next(v for v in (1, 2, 5, 10, 20, 50, 100) if top * 1.35 / v <= 5)   # at most five gridlines past 0
    ticks = range(0, step * -(-int(top * 1.35) // step) + 1, step)
    x0, scale = 300, 400 / ticks[-1]
    for k, (name, label, col) in enumerate(rows):
        y = 40 + k * 34
        lo, hi = t[name]
        s.text(20, y + 16, label, 12, '#2D3748')
        s.rect(x0, y + 4, lo * scale, 18, col, rx=2)
        s.rect(x0 + lo * scale, y + 4, max(2.0, (hi - lo) * scale), 18, col, rx=0, dashed=True)
        s.text(x0 + hi * scale + 14, y + 17, f'{ms(lo)} to {ms(hi)} ms', 11, '#2D3748')
    for tick in ticks:
        s.line(x0 + tick * scale, 36, x0 + tick * scale, 40 + 34 * len(rows), col='#E2E8F0')
        s.text(x0 + tick * scale, 52 + 34 * len(rows), str(tick), 11, '#4A5568', 'middle')
    return s.html()


def grid():
    """The pixel, its cell, and the four light centres round it; why the others add nothing."""
    s = Svg(760, 318, 'l14-grid')
    s.text(20, 20, 'in grid units, uv × 8 - 0.5: every light centre on a whole number', 13, '#2D3748', bold=True)
    x0, y0, k = 40, 64, 52
    for gy in range(5):
        for gx in range(5):
            cx, cy = x0 + gx * k, y0 + gy * k
            s.parts.append(f'<circle cx="{cx}" cy="{cy}" r="9" fill="#FEEBC8" stroke="#C05621" stroke-width="1.5"/>')
    for gx in range(5):
        s.text(x0 + gx * k, y0 - 16, str(gx + 2), 11, '#4A5568', 'middle')
    for gy in range(5):
        s.text(x0 - 20, y0 + gy * k + 4, str(gy + 1), 11, '#4A5568', 'middle')
    # the pixel at grid (3.6, 2.3) in these labels: between columns 3 and 4, rows 2 and 3
    px, py = x0 + 1.6 * k, y0 + 1.3 * k
    sx, sy = x0 + 1 * k, y0 + 1 * k
    s.parts.append(f'<rect x="{sx}" y="{sy}" width="{k}" height="{k}" fill="none" stroke="#2B6CB0" stroke-width="2.5"/>')
    for cx, cy in ((sx, sy), (sx + k, sy), (sx, sy + k), (sx + k, sy + k)):
        s.parts.append(f'<circle cx="{cx}" cy="{cy}" r="9" fill="#BEE3F8" stroke="#2B6CB0" stroke-width="2"/>')
    s.parts.append(f'<circle cx="{px}" cy="{py}" r="5" fill="#C53030"/>')
    s.text(sx + k / 2, py + 22, 'the pixel', 10, '#742A2A', 'middle')
    tx = 330
    s.text(tx, 70, 'the pixel at grid (3.6, 2.3):', 13, '#2D3748', bold=True)
    s.text(tx, 94, 'corner, rounded down: (3, 2), the centre with the smaller x and y', 12, '#2D3748')
    s.text(tx, 116, 'its four lights: corner + (0, 0), (1, 0), (0, 1) and (1, 1)', 12, '#1A365D')
    s.text(tx, 150, 'every other centre is a whole step or more away in x or in y:', 12, '#2D3748')
    s.text(tx, 172, '1 / 8 = 0.125 of the picture, so d · d is at least 0.015625,', 12, '#2D3748')
    s.text(tx, 194, 'and e to the power -0.015625 × 800 = e^-12.5, under 0.000004', 12, '#2D3748')
    s.text(tx, 228, 'at the picture\'s edge a corner can be cell -1 or 8:', 12, '#742A2A')
    s.text(tx, 250, 'no light sits there, so that cell is skipped', 12, '#742A2A')
    s.text(20, 308, 'In the picture, y grows downwards: row 1 of the grid is above row 2.', 12, '#4A5568')
    return s.html()


def amdahl():
    """What the skip can save and what it cannot: the cost of visiting 64 lights stays."""
    t = measured(middle=True)
    slow, dots, skip, near = (t[n] for n in ('slow', 'dots', 'skip_all', 'near4'))
    s = Svg(760, 196, 'l14-amdahl')
    s.text(20, 20, 'where the time goes, ms per frame, the median of three runs; grey: visiting all 64 lights', 13, '#2D3748', bold=True)
    x0, scale = 230, 380 / slow
    rows = [("the colleague's shader", slow), ('skip far lights with an if', skip), ('visit only the four round it', near)]
    for k, (label, v) in enumerate(rows):
        y = 40 + k * 46
        s.text(20, y + 20, label, 12, '#2D3748')
        visit = min(v, dots) if k < 2 else 0
        if visit:
            s.rect(x0, y + 6, visit * scale, 22, 'grey', rx=2)
        s.rect(x0 + visit * scale, y + 6, max(2.0, (v - visit) * scale), 22, 'blue' if k == 0 else 'green', rx=2)
        s.text(x0 + v * scale + 8, y + 22, ms(v, decimal=True), 12, '#2D3748')   # as Step 9's question: 29.4
    s.text(20, 184, 'Visiting four lights instead of 64 removes most of the grey as well.', 12, '#2D3748')
    return s.html()


def edge():
    """The four corners the loop visits, for a pixel inside the grid and one beyond its first column."""
    s = Svg(760, 196, 'l14-edge')
    s.text(20, 20, 'the four cells round the pixel: its corner, one right, one down, and both; a cell outside 0 to 7 is skipped', 13, '#2D3748', bold=True)
    k = 56
    def panel(x0, y0, cols, pxg, label, note):
        # cols: the grid columns drawn, from cols[0], labelled above; rows 0 and 1, labelled at the left; pxg: the pixel in grid units
        s.text(x0, y0 - 12, label, 12, '#2D3748', bold=True)
        cx0 = x0 + 30
        for gi, gx in enumerate(cols):
            s.text(cx0 + gi * k, y0 + 2, str(gx), 11, '#4A5568', 'middle')
        corner = (int(pxg[0] // 1), int(pxg[1] // 1))
        for gy in (0, 1):
            s.text(cx0 - 22, y0 + 24 + gy * k + 4, str(gy), 11, '#4A5568', 'middle')
            for gi, gx in enumerate(cols):
                x, y = cx0 + gi * k, y0 + 24 + gy * k
                visited = gx in (corner[0], corner[0] + 1) and gy in (corner[1], corner[1] + 1)
                if gx < 0:
                    s.parts.append(f'<circle cx="{x}" cy="{y}" r="9" fill="none" stroke="#A0AEC0" stroke-width="1.5" stroke-dasharray="3 3"/>')
                    if visited:
                        s.parts.append(f'<line x1="{x - 7}" y1="{y - 7}" x2="{x + 7}" y2="{y + 7}" stroke="#C53030" stroke-width="2"/>')
                        s.parts.append(f'<line x1="{x - 7}" y1="{y + 7}" x2="{x + 7}" y2="{y - 7}" stroke="#C53030" stroke-width="2"/>')
                else:
                    fill, stroke = (('#BEE3F8', '#2B6CB0') if visited else ('#FEEBC8', '#C05621'))
                    s.parts.append(f'<circle cx="{x}" cy="{y}" r="9" fill="{fill}" stroke="{stroke}" stroke-width="1.5"/>')
        gi0 = cols.index(corner[0])
        sx, sy = cx0 + gi0 * k, y0 + 24 + corner[1] * k
        s.parts.append(f'<rect x="{sx}" y="{sy}" width="{k}" height="{k}" fill="none" stroke="#2B6CB0" stroke-width="2"/>')
        ppx = cx0 + (pxg[0] - cols[0]) * k
        ppy = y0 + 24 + pxg[1] * k
        s.parts.append(f'<circle cx="{ppx:.1f}" cy="{ppy:.1f}" r="5" fill="#C53030"/>')
        s.text(x0, y0 + 24 + k + 36, note, 12, '#2D3748')
    panel(20, 52, [2, 3, 4, 5], (3.6, 0.4), 'inside the grid: four lights', 'corner (3, 0): columns 3 and 4, rows 0 and 1')
    panel(400, 52, [-1, 0, 1, 2], (-0.3, 0.4), 'at the left edge: two lights', 'corner (-1, 0): column -1 has no light, skipped')
    s.text(20, 188, 'Dashed circle: where a light would be, beyond the grid. Blue: the lights the loop adds; the cross: a skipped cell.', 12, '#4A5568')
    return s.html()
