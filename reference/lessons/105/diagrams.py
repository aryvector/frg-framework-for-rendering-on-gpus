"""Lesson 105's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
HERE = Path(__file__).resolve().parent
OUT = (HERE / 'renders' / 'make.out').read_text().splitlines()
SAMPLES = [(0.375, 0.125), (0.875, 0.375), (0.125, 0.625), (0.625, 0.875)]   # Vulkan's standard locations, 4 samples
LEAF, BACK = (51, 204, 51), (26, 51, 204)


def route():
    s = Svg(760, 92, 'l105-route')
    boxes = [(150, ['Steps 1 to 6', 'coverage, measured'], 'purple'), (80, ['Step 7', 'the files'], 'grey'),
             (170, ['Steps 8 to 11', 'App A: stippled glass'], 'blue'), (170, ['Steps 12 to 15', 'App B: a meadow path'], 'green'),
             (90, ['Step 16', 'run both'], 'grey')]
    x = 12
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 11, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 12
    return s.html()


def masks():
    """Steps 1 and 8: a pixel's four samples for n = 0 to 4, the mask (1 << n) - 1, and the resolved colour (make.out 3-4)."""
    s = Svg(760, 250, 'l105-masks')
    s.text(20, 18, 'one pixel\'s four samples: the foliage keeps the samples its mask has a 1 for, the plane keeps the rest', 12, INK, bold=True)
    resolved = {4: OUT[2].split('(31, 31) ')[1].split('   ')[0], 3: OUT[2].split('(28, 18) ')[1].split('   ')[0],
                2: OUT[2].split('(23, 18) ')[1].strip(), 1: OUT[3].split('(27, 14) ')[1].split('   ')[0],
                0: OUT[3].split('(21, 11) ')[1].split('   ')[0]}
    for n in range(5):
        exp = tuple(round((n * LEAF[k] + (4 - n) * BACK[k]) / 4) for k in range(3))
        got = tuple(int(v) for v in resolved[n].split())
        assert all(abs(a - b) <= 1 for a, b in zip(exp, got)), (n, exp, got)
        x0, y0, c = 40 + n * 145, 40, 80
        s.parts.append(f'<rect x="{x0}" y="{y0}" width="{c}" height="{c}" fill="#FFFFFF" stroke="#A0AEC0" stroke-width="1"/>')
        mask = (1 << n) - 1
        for i, (sx, sy) in enumerate(SAMPLES):
            col = LEAF if (mask >> i) & 1 else BACK
            s.parts.append(f'<circle cx="{x0 + sx * c:.1f}" cy="{y0 + sy * c:.1f}" r="9" fill="rgb{col}" stroke="#2D3748" stroke-width="0.8"/>')
            s.text(x0 + sx * c, y0 + sy * c + 4, str(i), 9, '#FFFFFF', 'middle', bold=True)
        s.text(x0 + c / 2, y0 + c + 20, f'alpha {n / 4:g}: n = {n}', 11, INK, 'middle', bold=True)
        s.text(x0 + c / 2, y0 + c + 36, f'mask {mask:04b}', 11, SOFT, 'middle')
        s.parts.append(f'<rect x="{x0 + 20}" y="{y0 + c + 46}" width="40" height="20" fill="rgb{got}" stroke="#2D3748" stroke-width="0.8"/>')
        s.text(x0 + c / 2, y0 + c + 82, ' '.join(str(v) for v in got), 10, SOFT, 'middle')
    s.text(20, 224, 'Sample i is bit i of the mask (written bit 3 first), at Vulkan\'s standard positions. The resolve averages the four: n/4 leaf,', 11, INK)
    s.text(20, 240, '(4 - n)/4 plane. The count written as the mask instead, 4 = 0100, keeps sample 2 alone.', 11, INK)
    return s.html()


def _capture(name, x, y):
    from PIL import Image
    return Image.open(HERE / 'renders' / f'{name}.png').convert('RGB').getpixel((x, y))


# App A's panes, as its README gives them: name, colour (8 bits), alpha, depth, first sample.
PANES = [('ruby', (230, 38, 51), 0.5, 0.3, 2), ('emerald', (38, 191, 77), 0.75, 0.5, 1), ('sapphire', (38, 89, 230), 0.375, 0.7, 0)]
THRESHOLD = [0.125, 0.625, 0.875, 0.375]   # (0, 0), (1, 0), (0, 1), (1, 1)


def _mask(alpha, first, x, y):
    kept = int(alpha * 4 + THRESHOLD[(x & 1) + 2 * (y & 1)])
    bits = (1 << kept) - 1
    return ((bits << first) | (bits >> (4 - first))) & 15


def stipple():
    """Steps 9 and 10: pixel (256, 128) of the lower half, where all three panes cover every sample: each pane's mask,
    and which pane each sample keeps. The resolved colour is read from the reference app's capture (renders/reference-a.png)."""
    s = Svg(760, 300, 'l105-stipple')
    x, y = 256, 128
    s.text(20, 18, 'pixel (256, 128) of the lower half: all three panes cover all four samples', 12, INK, bold=True)
    for row, (name, col, alpha, depth, first) in enumerate(PANES):
        m = _mask(alpha, first, x, y)
        y0 = 40 + row * 50
        s.text(20, y0 + 22, f'{name}: alpha {alpha:g}, depth {depth:g}, first sample {first}', 11, INK)
        s.text(20, y0 + 38, f'kept {bin(m).count("1")}, mask {m:04b}', 11, SOFT)
        for i in range(4):
            cx = 330 + i * 46
            on = (m >> i) & 1
            fill = f'rgb{col}' if on else '#FFFFFF'
            s.parts.append(f'<circle cx="{cx}" cy="{y0 + 22}" r="15" fill="{fill}" stroke="#2D3748" stroke-width="0.8"/>')
            s.text(cx, y0 + 26, str(i), 10, '#FFFFFF' if on else SOFT, 'middle', bold=True)
    winners = []
    for i in range(4):
        best = min((p for p in PANES if (_mask(p[2], p[4], x, y) >> i) & 1), key=lambda p: p[3], default=None)
        winners.append(best)
    y0 = 200
    s.text(20, y0 + 22, 'the depth test keeps the nearest', 11, INK, bold=True)
    s.text(20, y0 + 38, 'that keeps the sample', 11, INK, bold=True)
    for i, w in enumerate(winners):
        cx = 330 + i * 46
        s.parts.append(f'<circle cx="{cx}" cy="{y0 + 22}" r="15" fill="rgb{w[1]}" stroke="#2D3748" stroke-width="0.8"/>')
        s.text(cx, y0 + 52, w[0], 9, SOFT, 'middle')
    mean = tuple(round(sum(w[1][k] for w in winners) / 4) for k in range(3))
    got = _capture('reference-a', x, y + 256)
    assert all(abs(a - b) <= 1 for a, b in zip(mean, got)), (mean, got)
    s.arrow(530, y0 + 22, 570, y0 + 22)
    s.parts.append(f'<rect x="580" y="{y0 + 4}" width="60" height="36" fill="rgb{got}" stroke="#2D3748" stroke-width="0.8"/>')
    s.text(610, y0 + 56, 'resolved: ' + ' '.join(str(v) for v in got), 10, SOFT, 'middle')
    s.text(20, 272, 'Each pane\'s mask is its lowest bits, turned to start at its first sample. Started all at 0,', 11, INK)
    s.text(20, 288, 'the emerald would keep the sapphire\'s samples too, and the sapphire would not show here.', 11, INK)
    return s.html()


def coverage():
    """Steps 13 to 15: what a cut-out and alpha to coverage keep of a pixel's four samples, for five alphas."""
    s = Svg(760, 250, 'l105-coverage')
    s.text(20, 18, 'one pixel\'s four samples, for a fragment of each alpha', 12, INK, bold=True)
    s.text(20, 62, 'cut-out', 11, INK, bold=True)
    s.text(20, 78, 'alpha below 0.5: discard', 10, SOFT)
    s.text(20, 152, 'alpha to coverage', 11, INK, bold=True)
    s.text(20, 168, 'about alpha x 4 samples', 10, SOFT)
    green, empty = 'rgb(73, 136, 42)', '#FFFFFF'
    for k, alpha in enumerate([0.0, 0.25, 0.5, 0.75, 1.0]):
        x0 = 200 + k * 110
        s.text(x0 + 30, 36, f'alpha {alpha:g}', 11, INK, 'middle', bold=True)
        for row, kept in enumerate([4 if alpha >= 0.5 else 0, round(alpha * 4)]):
            y0 = 50 + row * 90
            s.parts.append(f'<rect x="{x0}" y="{y0}" width="60" height="60" fill="#FFFFFF" stroke="#A0AEC0" stroke-width="1"/>')
            for i, (sx, sy) in enumerate(SAMPLES):
                fill = green if i < kept else empty
                s.parts.append(f'<circle cx="{x0 + sx * 60:.1f}" cy="{y0 + sy * 60:.1f}" r="7" fill="{fill}" stroke="#2D3748" stroke-width="0.8"/>')
            s.text(x0 + 30, y0 + 76, f'{kept} of 4', 10, SOFT, 'middle')
    s.text(20, 226, 'Which samples alpha to coverage keeps is the GPU\'s choice, and "may be different at different framebuffer coordinates"', 11, INK)
    s.text(20, 242, '(the specification, 1.4.357, Multisample Coverage): the figure fills them in order only to show how many.', 11, INK)
    return s.html()
