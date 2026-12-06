"""Lesson 13's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402


def route():
    s = Svg(760, 92, 'l13-route')
    s.box(10, 22, 190, 50, ['Steps 1 to 5', 'registers, waves, waiting'], 'purple', 11, bold_first=True)
    s.arrow(201, 47, 217, 47)
    s.box(218, 22, 150, 50, ['Step 6', 'the task'], 'purple', 11, bold_first=True)
    s.arrow(369, 47, 385, 47)
    s.box(386, 22, 190, 50, ['Steps 7 to 9', 'maths, numbers, your shader'], 'blue', 11, bold_first=True)
    s.arrow(577, 47, 593, 47)
    s.box(594, 22, 156, 50, ['Step 10', '8 of 8 checks'], 'green', 11, bold_first=True)
    return s.html()


def waiting():
    """One SIMD, four waves: each waits for memory in turn, and the SIMD runs whichever is ready."""
    s = Svg(760, 214, 'l13-waiting')
    s.text(20, 20, 'one SIMD, four resident waves; blue: the SIMD runs this wave; grey dashes: it waits for memory', 13, '#2D3748', bold=True)
    x0, unit = 110, 30
    plan = {0: [(0, 3, 'run'), (3, 12, 'wait'), (12, 15, 'run')],
            1: [(3, 6, 'run'), (6, 15, 'wait'), (15, 18, 'run')],
            2: [(6, 9, 'run'), (9, 18, 'wait'), (18, 20, 'run')],
            3: [(9, 12, 'run'), (12, 20, 'wait')]}
    for w, spans in plan.items():
        y = 36 + w * 34
        s.text(20, y + 18, f'wave {w}', 12, '#2D3748')
        for a, b, kind in spans:
            if kind == 'run':
                s.rect(x0 + a * unit, y + 4, (b - a) * unit, 22, 'blue', rx=2)
            else:
                s.rect(x0 + a * unit, y + 8, (b - a) * unit, 14, 'grey', rx=2, dashed=True)
    s.text(20, 192, 'With one wave, the SIMD would sit idle through every grey stretch; with four, one is nearly always ready.', 12, '#2D3748')
    s.text(20, 210, 'A picture of the idea, not a measurement: how long a wait lasts, and which wave runs next, are the GPU\'s own.', 12, '#4A5568')
    return s.html()


def live():
    """Which values are live, line by line: eight terms kept, or one sum."""
    s = Svg(760, 236, 'l13-live')
    s.text(20, 20, 'values live at each point of the loop, for the eight lights', 13, '#2D3748', bold=True)
    s.text(20, 46, 'kept in an array, added at the end', 12, '#742A2A', bold=True)
    for i in range(8):
        for j in range(i, 8):
            s.rect(20 + j * 44, 56 + i * 9, 40, 7, 'red', rx=1)
    for j in range(8):
        s.text(40 + j * 44, 140, f'{j + 1}', 11, '#2D3748', 'middle')
    s.text(380, 92, 'after the eighth light: eight values live at once', 12, '#742A2A')
    s.text(20, 168, 'added as they are made', 12, '#1C4532', bold=True)
    for j in range(8):
        s.rect(20 + j * 44, 178, 40, 7, 'green', rx=1)
        s.rect(20 + j * 44, 187, 18, 7, 'amber', rx=1)
    s.text(380, 190, 'the sum (green), and one term while it is made', 12, '#1C4532')
    s.text(20, 222, 'Each bar is one value held in a register; the columns are the loop\'s eight passes.', 12, '#4A5568')
    return s.html()


def occupancy():
    """AMD's CDNA4 arithmetic: waves per SIMD = min(8, floor(512 / VGPRs rounded up to 8))."""
    s = Svg(760, 250, 'l13-occupancy')
    s.text(20, 20, 'MI355X (CDNA4), from AMD: 512 VGPRs per lane per SIMD, at most 8 waves, VGPRs allocated in groups of 8', 12, '#2D3748', bold=True)
    x0, y0, h = 60, 200, 150
    def waves(v):
        alloc = (v + 7) // 8 * 8
        return min(8, 512 // alloc)
    xs = list(range(8, 513, 8))
    width = 680 / len(xs)
    for k, v in enumerate(xs):
        w = waves(v)
        s.rect(x0 + k * width, y0 - w * h / 8, width - 1, w * h / 8, 'blue', rx=0)
    for w in range(0, 9, 2):
        s.text(x0 - 8, y0 - w * h / 8 + 4, str(w), 11, '#2D3748', 'end')
    for v in (64, 128, 256, 384, 512):
        k = xs.index(v)
        s.text(x0 + k * width + width / 2, y0 + 16, str(v), 11, '#2D3748', 'middle')
    s.text(x0 + 340, y0 + 34, 'VGPRs a lane uses', 12, '#2D3748', 'middle')
    s.text(20, 110, 'waves', 12, '#2D3748')
    s.text(300, 70, '96 VGPRs: 5 waves; 100 round up to 104: 4 waves; 128: 4', 12, '#1A365D')
    return s.html()


def ring():
    """Where the eight lights sit in the 200 by 200 picture, and the six pixels the checks read."""
    import math
    s = Svg(760, 300, 'l13-ring')
    s.text(20, 20, 'the task\'s picture, 200 by 200: eight light centres on a ring; red rings: the pixels the checks read', 13, '#2D3748', bold=True)
    x0, y0, k = 30, 40, 1.2
    s.rect(x0, y0, 200 * k, 200 * k, 'grey', rx=0)
    def P(px, py): return x0 + px * k, y0 + py * k
    cx, cy = P(100, 100)
    s.parts.append(f'<circle cx="{cx}" cy="{cy}" r="{70 * k}" fill="none" stroke="#A0AEC0" stroke-width="1" stroke-dasharray="4 3"/>')
    for i in range(8):
        a = 0.7853982 * i
        u, v = 0.5 + 0.35 * math.cos(a), 0.5 + 0.35 * math.sin(a)
        x, y = P(u * 200, v * 200)
        s.parts.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="11" fill="#FEEBC8" stroke="#C05621" stroke-width="1.5"/>')
        s.text(x, y + 4, str(i), 11, '#652B19', 'middle')
    for px, py, r in ((169, 100, 15), (149, 149, 15), (29, 100, 15), (149, 50, 15), (159, 124, 5), (100, 100, 5)):
        x, y = P(px + 0.5, py + 0.5)
        s.parts.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{r}" fill="none" stroke="#C53030" stroke-width="2"/>')
    s.text(x0, y0 + 200 * k + 16, '(0, 0) top left; y grows downwards', 11, '#4A5568')
    tx = 300
    s.text(tx, 70, 'light i, for i = 0 to 7:', 13, '#2D3748', bold=True)
    s.text(tx, 94, 'its angle  a = i × 45 degrees, i × π/4 in radians', 12, '#2D3748')
    s.text(tx, 116, 'its centre  (0.5, 0.5) + 0.35 × (cos a, sin a)', 12, '#2D3748')
    s.text(tx, 138, 'its term  e to the power -120 × d · d, d = uv minus the centre', 12, '#2D3748')
    s.text(tx, 172, 'checks: light 0 at (169, 100); light 1 at (149, 149);', 12, '#742A2A')
    s.text(tx, 192, 'light 4 at (29, 100); light 7 at (149, 50);', 12, '#742A2A')
    s.text(tx, 212, 'between 0 and 1 at (159, 124); the dark middle at (100, 100)', 12, '#742A2A')
    s.text(tx, 246, 'Light 1 is below light 0, not above: gl_FragCoord counts', 12, '#4A5568')
    s.text(tx, 264, 'rows from the top, so a positive sin moves a light down.', 12, '#4A5568')
    return s.html()
