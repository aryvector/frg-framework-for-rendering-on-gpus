"""Lesson 07's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

def route():
    s = Svg(760, 92, 'l07-route')
    boxes = [(['Steps 1 to 7', 'w and derivatives'], 'purple'), (['Step 8', 'the task'], 'purple'),
             (['Steps 9 to 11', 'a measured edge'], 'blue'), (['Step 12', '9 of 9 checks'], 'green'),
             (['Step 13', 'lines of your own'], 'amber')]
    for i, (lines, col) in enumerate(boxes):
        x = 6 + i * 151
        s.box(x, 22, 139, 50, lines, col, 12, bold_first=True)
        if i < len(boxes) - 1: s.arrow(x + 140, 47, x + 150, 47)
    return s.html()

def quad():
    """One quad: which neighbour each pixel's derivative comes from, under the fine rule and one choice the coarse rule allows."""
    s = Svg(760, 290, 'l07-quad')
    cells = [('P0', '0.30', 0, 0), ('P1', '0.34', 1, 0), ('P2', '0.31', 0, 1), ('P3', '0.37', 1, 1)]
    x0, y0, cw, ch = 24, 40, 110, 72
    s.text(x0, 26, 'One quad: v at four neighbouring pixels', 13, '#1A202C', bold=True)
    for name, v, cx, cy in cells:
        s.box(x0 + cx * cw, y0 + cy * ch, cw - 6, ch - 6, [name, f'v = {v}'], 'blue', 13, bold_first=True, rx=2)
    s.text(x0, y0 + 2 * ch + 20, 'P0 top left, P1 top right,', 12, '#4A5568')
    s.text(x0, y0 + 2 * ch + 38, 'P2 bottom left, P3 bottom right', 12, '#4A5568')
    tx = 290
    s.text(tx, 26, 'Fine: each pixel subtracts within its own row or column', 13, '#1A202C', bold=True)
    rows = [
        ('dFdx(v) at P0 and P1', 'P1 - P0 = 0.04'),
        ('dFdx(v) at P2 and P3', 'P3 - P2 = 0.06'),
        ('dFdy(v) at P0 and P2', 'P2 - P0 = 0.01'),
        ('dFdy(v) at P1 and P3', 'P3 - P1 = 0.03'),
        ('fwidth(v)', 'P0 0.05, P1 0.07, P2 0.07, P3 0.09'),
    ]
    for i, (a, b) in enumerate(rows):
        y = 56 + i * 28
        s.text(tx, y, a, 13, '#2D3748')
        s.text(tx + 180, y, b, 13, '#1C4532' if i < 4 else '#44337A', bold=(i == 4))
    s.text(tx, 212, 'Coarse, one possible choice: P0\'s for all four', 13, '#1A202C', bold=True)
    s.text(tx, 238, 'dFdx 0.04, dFdy 0.01, fwidth 0.05 everywhere', 13, '#44337A', bold=True)
    s.text(tx, 268, 'dFdx: across, left to right. dFdy: down, top to bottom.', 12, '#4A5568')
    return s.html()

def helpers():
    """A triangle's edge across a grid of quads: covered pixels, helper pixels, pixels not run."""
    cols, rows, c = 12, 6, 34
    x0, y0 = 14, 30
    s = Svg(760, 300, 'l07-helpers')
    s.text(x0, 20, 'Pixels run in whole quads, so a quad the edge crosses runs all four.', 13, '#1A202C', bold=True)
    def covered(px, py):          # pixel centre below the edge line, which falls from left to right
        cxp, cyp = px + 0.5, py + 0.5
        return cyp > 0.6 + 0.42 * cxp
    for qy in range(0, rows, 2):
        for qx in range(0, cols, 2):
            quad_cells = [(qx + i, qy + j) for j in range(2) for i in range(2)]
            any_in = any(covered(px, py) for px, py in quad_cells)
            for px, py in quad_cells:
                col = 'blue' if covered(px, py) else ('amber' if any_in else 'grey')
                s.rect(x0 + px * c + 1, y0 + py * c + 1, c - 2, c - 2, col, rx=2, dashed=(col == 'amber'))
    for qy in range(0, rows + 1, 2):
        s.line(x0, y0 + qy * c, x0 + cols * c, y0 + qy * c, col='#2D3748')
    for qx in range(0, cols + 1, 2):
        s.line(x0 + qx * c, y0, x0 + qx * c, y0 + rows * c, col='#2D3748')
    s.line(x0, y0 + 0.6 * c, x0 + cols * c, y0 + (0.6 + 0.42 * cols) * c, col='#C53030')
    lx = x0 + cols * c + 24
    s.rect(lx, 48, 22, 22, 'blue', rx=2); s.text(lx + 32, 64, 'covered: shaded and written', 13)
    s.rect(lx, 88, 22, 22, 'amber', rx=2, dashed=True); s.text(lx + 32, 104, 'helper: runs, writes nothing', 13)
    s.rect(lx, 128, 22, 22, 'grey', rx=2); s.text(lx + 32, 144, 'not run at all', 13)
    s.line(lx, 176, lx + 22, 176, col='#C53030'); s.text(lx + 32, 181, "the triangle's edge", 13)
    s.text(lx, 214, 'Dark lines: the quads.', 12, '#4A5568')
    s.text(lx, 232, 'A helper exists only so its', 12, '#4A5568')
    s.text(lx, 250, 'neighbours have a value to', 12, '#4A5568')
    s.text(lx, 268, 'subtract.', 12, '#4A5568')
    return s.html()

def branch():
    """A derivative inside a branch the quad does not take together."""
    s = Svg(760, 180, 'l07-branch')
    x0, y0, cw, ch = 14, 44, 128, 64
    s.text(x0, 26, "A quad on the disc's edge, inside the if:", 13, '#1A202C', bold=True)
    s.box(x0, y0, cw - 6, ch - 6, ['P0', 'inside: has r'], 'green', 12, bold_first=True, rx=2)
    s.box(x0 + cw, y0, cw - 6, ch - 6, ['P1', 'inside: has r'], 'green', 12, bold_first=True, rx=2)
    s.box(x0, y0 + ch, cw - 6, ch - 6, ['P2', 'outside: no r'], 'grey', 12, bold_first=True, rx=2, dashed=True)
    s.box(x0 + cw, y0 + ch, cw - 6, ch - 6, ['P3', 'outside: no r'], 'grey', 12, bold_first=True, rx=2, dashed=True)
    tx = 290
    s.text(tx, 26, 'if (d < 0.0)  { float r = length(p); w = fwidth(r); }', 13, '#2D3748', bold=True)
    s.text(tx, 62, "P0's fwidth needs dFdy(r): P2's r minus P0's r.", 13, '#2D3748')
    s.text(tx, 86, "P2 never ran the line that makes r: there is nothing", 13, '#2D3748')
    s.text(tx, 108, 'to subtract, so the result is undefined.', 13, '#742A2A')
    return s.html()

def band():
    """Step 11's coverage against d, measured in pixels: 1 inside, 0 outside, a smoothstep across one pixel."""
    s = Svg(760, 230, 'l07-band')
    x0, x1, yb, yt = 80, 680, 170, 50                     # d from -2 to +2 pixels across x0..x1; coverage 0 at yb, 1 at yt
    def X(d): return x0 + (d + 2.0) / 4.0 * (x1 - x0)
    def Y(c): return yb - c * (yb - yt)
    s.line(x0, yb, x1, yb, col='#2D3748')
    s.line(x0, yb, x0, yt - 10, col='#2D3748')
    s.text(x0 - 8, Y(1) + 4, '1', 12, '#4A5568', 'end'); s.text(x0 - 8, Y(0) + 4, '0', 12, '#4A5568', 'end')
    s.text(20, 30, 'coverage', 12, '#4A5568')
    s.text(x1 + 4, yb + 4, 'd (pixels)', 12, '#4A5568')
    s.text(x0, yb + 18, '← inside', 12, '#4A5568')
    s.text(x1, yb + 18, 'outside →', 12, '#4A5568', 'end')
    pts = []
    for k in range(0, 201):
        d = -2.0 + 4.0 * k / 200
        t = min(max((d + 0.5) / 1.0, 0.0), 1.0)
        c = 1.0 - t * t * (3.0 - 2.0 * t)
        pts.append(f'{X(d):.1f},{Y(c):.1f}')
    s.path('M' + ' L'.join(pts), arrow=False)
    for d, lab in ((-0.5, '-0.5 * w'), (0.0, 'd = 0, the edge'), (0.5, '0.5 * w')):
        s.line(X(d), yb, X(d), yt - 6, dashed=True)
        s.text(X(d), yb + 18, lab, 12, '#2D3748', 'middle')
    s.rect(X(-0.5), yb + 30, X(0.5) - X(-0.5), 10, 'amber', rx=0)
    s.text(X(0), yb + 56, 'one pixel: w = fwidth(d) is how much d changes across it', 12, '#652B19', 'middle')
    s.text(X(-1.4), Y(1) - 8, 'inside: 1, white', 12, '#2D3748', 'middle')
    s.text(X(1.4), Y(0) - 8, 'outside: 0, black', 12, '#2D3748', 'middle')
    return s.html()
