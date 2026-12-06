"""Lesson 12's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402


def route():
    s = Svg(760, 92, 'l12-route')
    s.box(10, 22, 170, 50, ['Steps 1 to 5', 'lanes, branches, cost'], 'purple', 11, bold_first=True)
    s.arrow(181, 47, 197, 47)
    s.box(198, 22, 150, 50, ['Step 6', 'the task'], 'purple', 11, bold_first=True)
    s.arrow(349, 47, 365, 47)
    s.box(366, 22, 190, 50, ['Steps 7 to 9', 'maths, numbers, your shader'], 'blue', 11, bold_first=True)
    s.arrow(557, 47, 573, 47)
    s.box(574, 22, 176, 50, ['Step 10', '8 of 8 checks'], 'green', 11, bold_first=True)
    return s.html()


def lanes():
    """One instruction stream, eight lanes, each with its own values."""
    s = Svg(760, 168, 'l12-lanes')
    s.box(20, 20, 210, 56, ['one instruction:', '`x = x * k + 1.0`'], 'purple', 13, bold_first=True)
    s.arrow(231, 48, 268, 48)
    for i in range(8):
        x = 270 + i * 60
        s.box(x, 26, 52, 44, [f'lane {i}'], 'blue', 11)
        s.box(x, 84, 52, 44, [f'x{i}'], 'green', 12)
        s.arrow(x + 26, 71, x + 26, 82)
    s.text(20, 152, 'Each lane has its own registers, so its own x; the instruction is fetched once for all eight.', 12, '#2D3748')
    return s.html()


def masks():
    """An if the lanes disagree on: both sides run, one after the other, each with half the lanes switched off."""
    s = Svg(760, 240, 'l12-masks')
    s.text(20, 20, 'lanes 0 to 3 take one side of an if, lanes 4 to 7 the other: a subgroup of 8 lanes', 13, '#2D3748', bold=True)
    rows = [('the condition', ['T', 'T', 'T', 'T', 'F', 'F', 'F', 'F'], None),
            ('one side: lanes 0 to 3 on', ['run', 'run', 'run', 'run', '', '', '', ''], 'green'),
            ('then the other: 4 to 7 on', ['', '', '', '', 'run', 'run', 'run', 'run'], 'amber'),
            ('joined again: all on', ['on'] * 8, 'grey')]
    for r, (label, cells, col) in enumerate(rows):
        y = 34 + r * 44
        s.text(20, y + 24, label, 12, '#2D3748')
        for i, c in enumerate(cells):
            x = 250 + i * 56
            colour = col if c else 'grey'
            if col is None:
                colour = 'blue'
            s.box(x, y + 4, 48, 30, [c] if c else ['idle'] if col in ('green', 'amber') else [''], colour, 11, dashed=(not c and col in ('green', 'amber')))
    s.text(20, 228, 'Time for the subgroup: one side, then the other. Every lane waits through both, switched off or not.', 12, '#742A2A')
    return s.html()


def groups():
    """Which subgroups split, for the two conditions measured in Step 3: subgroups drawn as two 2 by 2 quads."""
    s = Svg(760, 276, 'l12-groups')
    s.text(20, 20, '16 by 8 pixels; green takes one side of the if, amber the other; each thick outline is one subgroup', 13, '#2D3748', bold=True)
    c = 21
    panels = [(20, 'an edge, x < 6: neighbours mostly agree', lambda x, y: x < 6),
              (400, 'a checkerboard: every neighbour differs', lambda x, y: (x + y) % 2 == 0)]
    for px, label, pick in panels:
        s.text(px, 44, label, 12, '#2D3748')
        for y in range(8):
            for x in range(16):
                s.rect(px + x * c, 54 + y * c, c - 2, c - 2, 'green' if pick(x, y) else 'amber', rx=1)
        for gy in range(4):
            for gx in range(4):
                gx0, gy0 = px + gx * 4 * c - 2, 54 + gy * 2 * c - 2
                s.parts.append(f'<rect x="{gx0}" y="{gy0}" width="{4 * c + 2}" height="{2 * c + 2}" rx="2" fill="none" '
                               f'stroke="#1A202C" stroke-width="2.5"/>')
                s.line(gx0 + 2 * c + 1, gy0 + 2, gx0 + 2 * c + 1, gy0 + 2 * c, col='#4A5568', dashed=True)
    s.text(20, 248, 'A subgroup here is two quads side by side (dashed: where they meet); which quads share one is the driver\'s choice.', 12, '#4A5568')
    s.text(20, 268, 'Left: only the column of subgroups the edge crosses runs both sides. Right: every subgroup does.', 12, '#2D3748')
    return s.html()


def curves():
    """t across the picture's width: step(0.5, x) and smoothstep(0.35, 0.65, x), with the five check pixels."""
    s = Svg(760, 268, 'l12-curves')
    s.text(20, 20, 'the blend factor t across the 320-pixel width: a hard edge, then the band', 13, '#2D3748', bold=True)
    x0, y0, w, h = 70, 200, 640, 150
    def X(px): return x0 + px * w / 320
    def Y(t): return y0 - t * h
    s.line(x0, y0, x0 + w, y0, col='#4A5568')
    s.line(x0, y0, x0, y0 - h - 6, col='#4A5568')
    for t, lab in ((0, '0'), (0.5, '0.5'), (1, '1')):
        s.text(x0 - 8, Y(t) + 4, lab, 11, '#2D3748', 'end')
        if t:
            s.line(x0, Y(t), x0 + w, Y(t), col='#E2E8F0')
    s.text(x0 - 44, Y(0.75), 't', 12, '#2D3748')
    for frac in (0.0, 0.35, 0.5, 0.65, 1.0):
        s.line(X(frac * 320), y0, X(frac * 320), y0 + 4, col='#4A5568')
        s.text(X(frac * 320), y0 + 17, f'{frac:g}', 11, '#2D3748', 'middle')
    s.text(x0 + w / 2, y0 + 33, 'x, the position across the width (pixel + 0.5) / 320', 12, '#2D3748', 'middle')
    def sm(u):
        t = min(1.0, max(0.0, (u - 0.35) / 0.3)); return t * t * (3 - 2 * t)
    pts = ' '.join(f'{X(px):.1f},{Y(sm((px + 0.5) / 320)):.1f}' for px in range(0, 321, 2))
    s.parts.append(f'<polyline points="{pts}" fill="none" stroke="#2B6CB0" stroke-width="2.5"/>')
    s.parts.append(f'<polyline points="{X(0):.1f},{Y(0):.1f} {X(160):.1f},{Y(0):.1f} {X(160):.1f},{Y(1):.1f} {X(320):.1f},{Y(1):.1f}" '
                   f'fill="none" stroke="#C05621" stroke-width="2" stroke-dasharray="6 4"/>')
    for px in (50, 135, 160, 185, 270):
        t = sm((px + 0.5) / 320)
        s.parts.append(f'<circle cx="{X(px):.1f}" cy="{Y(t):.1f}" r="4.5" fill="#1A365D"/>')
    s.text(X(135) - 8, Y(sm(135.5 / 320)) + 4, '135: 0.15', 11, '#1A365D', 'end')
    s.text(X(160) + 8, Y(sm(160.5 / 320)) + 14, '160: 0.51', 11, '#1A365D')
    s.text(X(185) + 8, Y(sm(185.5 / 320)) + 14, '185: 0.86', 11, '#1A365D')
    s.text(X(50), Y(0) - 10, '50', 11, '#1A365D', 'middle')
    s.text(X(270), Y(1) - 10, '270', 11, '#1A365D', 'middle')
    s.text(20, 252, 'Orange dashes: a hard edge at 0.5. Blue: the S-curve from 0.35 to 0.65. Dots: the pixels the checks read.', 12, '#2D3748')
    return s.html()
