"""Lesson 102's figures."""
from pathlib import Path
import re
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
OUT = Path(__file__).with_name('renders').joinpath('make.out').read_text().splitlines()
RATE_COL = {10: 'green', 5: 'amber', 0: 'grey'}
SPECK = (5, 2)                                                   # the tile of the black pixel at (47, 23)


def case(n):
    """make.out's lines for case n: the quadrants' codes, the invocations, the emulation."""
    start = next(k for k, l in enumerate(OUT) if l.startswith(f'{n}. '))
    end = next((k for k, l in enumerate(OUT) if k > start and re.match(r'\d\. ', l)), len(OUT))
    return OUT[start:end]


def route():
    s = Svg(760, 92, 'l102-route')
    boxes = [(160, ['Steps 1 to 6', 'rates, measured'], 'purple'), (80, ['Step 7', 'the files'], 'grey'),
             (190, ['Steps 8 to 13', 'App A, the street'], 'blue'), (190, ['Steps 14 to 18', 'App B, the mandala'], 'green'),
             (70, ['Step 19', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def areas():
    """Step 1: three fragment areas over a 4 x 4 block of pixels, where each is shaded, and the byte that names each."""
    s = Svg(760, 300, 'l102-areas')
    s.text(20, 18, 'a 4 x 4 block of pixels at three rates: one fragment shader invocation for each fragment area', 12, INK, bold=True)
    c = 24
    for k, (size, code, bits) in enumerate([(1, 0, '00 00'), (2, 5, '01 01'), (4, 10, '10 10')]):
        x0, y0 = 102 + k * 230, 40
        for y in range(4):
            for xx in range(4):
                s.parts.append(f'<rect x="{x0 + xx * c}" y="{y0 + y * c}" width="{c}" height="{c}" fill="#FFFFFF" stroke="#CBD5E0" stroke-width="1"/>')
        fill, stroke, _ = COL['blue']
        for y in range(0, 4, size):
            for xx in range(0, 4, size):
                s.parts.append(f'<rect x="{x0 + xx * c + 1}" y="{y0 + y * c + 1}" width="{size * c - 2}" height="{size * c - 2}" fill="{fill}" fill-opacity="0.6" stroke="{stroke}" stroke-width="1.5"/>')
                s.parts.append(f'<circle cx="{x0 + (xx + size / 2) * c}" cy="{y0 + (y + size / 2) * c}" r="3" fill="#1A365D"/>')
        s.text(x0 + 2 * c, y0 + 4 * c + 20, f'{size} x {size}: {16 // (size * size)} invocation{"s" if size < 4 else ""}', 11, INK, 'middle', bold=True)
        far = (size - 1) / 2
        s.text(x0 + 2 * c, y0 + 4 * c + 36, f'a pixel up to {far:g} each way from its dot', 11, INK, 'middle')
        s.text(x0 + 2 * c, y0 + 4 * c + 52, f'code {code}: bits {bits}', 11, SOFT, 'middle')
    s.text(20, 222, 'The dot is where the colour is computed, the centre of the fragment area; every covered pixel of the area takes it.', 11, INK)
    s.text(20, 240, 'The code: bits 3 and 2 are log2 of the width, bits 1 and 0 log2 of the height. Decoded, as the specification', 11, INK)
    s.text(20, 258, 'does it, width 2^((code / 4) & 3) and height 2^(code & 3): so 20, the sizes written as they are, (4 << 2) | 4,', 11, INK)
    s.text(20, 276, 'decodes as 2 x 1.', 11, INK)
    return s.html()


def budget():
    """Step 2: the two limits on the step, and where each quadrant's step falls (make.out 3-6)."""
    s = Svg(760, 200, 'l102-budget')
    s.text(20, 18, 'the tile\'s step, the largest difference of luminance between neighbours, against the two limits', 12, INK, bold=True)
    x0, x1, top = 40, 720, 0.02
    X = lambda v: x0 + (x1 - x0) * v / top  # noqa: E731
    s.parts.append(f'<rect x="{X(0)}" y="60" width="{X(2 / 255 / 1.5) - X(0)}" height="22" fill="{COL["green"][0]}" stroke="{COL["green"][1]}"/>')
    s.parts.append(f'<rect x="{X(2 / 255 / 1.5)}" y="60" width="{X(2 / 255 / 0.5) - X(2 / 255 / 1.5)}" height="22" fill="{COL["amber"][0]}" stroke="{COL["amber"][1]}"/>')
    s.parts.append(f'<rect x="{X(2 / 255 / 0.5)}" y="60" width="{X(top) - X(2 / 255 / 0.5)}" height="22" fill="{COL["grey"][0]}" stroke="{COL["grey"][1]}"/>')
    s.text((X(0) + X(2 / 255 / 1.5)) / 2, 76, '4 x 4', 11, INK, 'middle', bold=True)
    s.text((X(2 / 255 / 1.5) + X(2 / 255 / 0.5)) / 2, 76, '2 x 2', 11, INK, 'middle', bold=True)
    s.text((X(2 / 255 / 0.5) + X(top)) / 2, 76, '1 x 1', 11, INK, 'middle', bold=True)
    for v, label in [(2 / 255 / 1.5, '0.0052'), (2 / 255 / 0.5, '0.0157')]:
        s.line(X(v), 84, X(v), 96)
        s.text(X(v), 110, label, 10, SOFT, 'middle')
    s.text(X(2 / 255 / 1.5), 52, '(2/255) / 1.5', 10, SOFT, 'middle')
    s.text(X(2 / 255 / 0.5), 52, '(2/255) / 0.5', 10, SOFT, 'middle')
    assert '10 (4 x 4) x 63, 0 (1 x 1) x 1' in OUT[2] and '5 (2 x 2) x 64' in OUT[3] and '0 (1 x 1) x 64' in OUT[4]
    for v, label, y in [(0, 'flat: 0', 140), (2 / 255, 'gradient: 2 levels, 0.0078', 140)]:
        s.arrow(X(v), y - 12, X(v), 86)
        s.text(X(v) + (4 if v == 0 else 0), y + 4, label, 11, INK, 'start' if v == 0 else 'middle')
    s.arrow(X(top) - 70, 128, X(top), 128)
    s.text(X(top) - 74, 132, 'stripes: 0.6, far off the scale', 11, INK, 'end')
    s.text(20, 176, 'A fragment of size s puts a pixel up to (s - 1) / 2 pixels from its colour, each way; a colour changing one way, a step', 11, INK)
    s.text(20, 192, 'a pixel, is that many steps off. Two levels, 2/255, is the budget: 1.5 pixels at 4 x 4, half a pixel at 2 x 2.', 11, INK)
    return s.html()


def grids():
    """Steps 3 and 4: the rate image, right, across only, and past the tile's edge (make.out cases 1, 2, 4)."""
    s = Svg(760, 368, 'l102-grids')
    s.text(20, 18, 'the 16 x 16 rate images: a square for each 8 x 8 tile, coloured by its rate', 12, INK, bold=True)
    c = 12
    right = case(1)
    assert right[1].endswith('10 (4 x 4) x 63, 0 (1 x 1) x 1') and right[2].endswith('5 (2 x 2) x 64')
    across = case(2)
    assert across[3].endswith('10 (4 x 4) x 64')
    past = case(4)
    assert past[1].endswith('10 (4 x 4) x 48, 0 (1 x 1) x 16') and past[2].endswith('5 (2 x 2) x 56, 0 (1 x 1) x 8')

    def base(tx, ty):
        if (tx, ty) == SPECK:
            return 0
        if ty < 8:
            return 10 if tx < 8 else 5
        return 0

    def rate(variant, tx, ty):
        r = base(tx, ty)
        if variant == 'across' and ty >= 8 and tx < 8:
            return 10
        if variant == 'past' and ty < 8 and (ty == 7 or tx == 7):   # the tiles whose right or lower neighbour is another quadrant's
            return 0
        return r
    for k, (variant, title, lines) in enumerate([('right', 'across and down, inside the tile', right),
                                                 ('across', 'across only', across), ('past', 'past the tile\'s edge', past)]):
        x0, y0 = 20 + k * 250, 50
        s.text(x0, 42, title, 11, INK, bold=True)
        counts = {}
        for ty in range(16):
            for tx in range(16):
                r = rate(variant, tx, ty)
                counts[r] = counts.get(r, 0) + 1
                fill, stroke, _ = COL[RATE_COL[r]]
                s.parts.append(f'<rect x="{x0 + tx * c}" y="{y0 + ty * c}" width="{c - 1}" height="{c - 1}" fill="{fill}" stroke="{stroke}" stroke-width="0.6"/>')
        inv = next(l for l in lines if 'invocations' in l).split(': ')[1]
        assert inv.split(' of ')[0] == str(sum(n * 64 // {10: 16, 5: 4, 0: 1}[r] for r, n in counts.items())), (variant, inv)
        worst = next(l for l in lines if 'by quadrant' in l)
        s.text(x0, y0 + 16 * c + 20, f'invocations: {inv}', 11, INK)
        s.text(x0, y0 + 16 * c + 36, 'most levels off, emulated:', 11, SOFT)
        a, b, c3, d = worst.split('the most: ')[1].split(', ')
        s.text(x0, y0 + 16 * c + 52, f'flat {a}, gradient {b}, stripes {c3} and {d}', 11, SOFT)
    for k, (r, label) in enumerate([(10, '4 x 4, code 10'), (5, '2 x 2, code 5'), (0, '1 x 1, code 0')]):
        s.rect(20 + k * 160, 312, 12, 12, RATE_COL[r], rx=2)
        s.text(38 + k * 160, 322, label, 11, INK)
    s.text(20, 344, 'make.out counts each quadrant\'s codes; the full-rate tiles are drawn where the rule puts them: the speck\'s, (5, 2),', 10, SOFT)
    s.text(20, 358, 'and past the edge the 15 and 8 whose right or lower neighbour is another quadrant\'s, worked out, not read back tile by tile', 10, SOFT)
    return s.html()


# ---- The two apps (Steps 5, 8 to 18). The decisions below are the apps' own rules, written again in Python. App A's,
# with the street's shading, gives every pixel of its reference capture within 2 levels (renders/check_figures.py,
# renders/figures.out); App B's tile counts are its own log line's.
import math  # noqa: E402

def beam(u):
    def smooth(e0, e1, x):
        t = min(max((x - e0) / (e1 - e0), 0.0), 1.0)
        return t * t * (3 - 2 * t)
    return (1 - 0.3 * smooth(0, 0.4, u)) * (1 - smooth(0.6, 1, u))

BEAM = [round(beam((i + 0.5) / 256) * 255) / 255 for i in range(256)]

def beam_texture(u):
    """The beam's 1D image read with linear filtering, clamped to the edge, as the sampler reads it."""
    x = u * 256 - 0.5
    i = math.floor(x)
    f = x - i
    a, b = BEAM[min(max(i, 0), 255)], BEAM[min(max(i + 1, 0), 255)]
    return a + (b - a) * f

LAMP = (300.0, 228.0, 210.0)   # the point under the lamp, and its pool's radius

def street_code(tx, ty):
    """App A's rates.comp: the tile's light at its point nearest the lamp."""
    x0, y0 = tx * 8, ty * 8
    n = (min(max(LAMP[0], x0), x0 + 8), min(max(LAMP[1], y0), y0 + 8))
    light = beam_texture(math.hypot(n[0] - LAMP[0], n[1] - LAMP[1]) / LAMP[2])
    return 0 if light >= 0.30 else (4 if light >= 0.04 else 5)

def mandala_code(tx, ty):
    """App B's MakeRateImage: the tile's centre, against 100 and 180 pixels from the target's centre."""
    d = math.hypot((tx + 0.5) * 8 - 256, (ty + 0.5) * 8 - 256)
    return 0 if d < 100 else (4 if d < 180 else 5)

CODE_COL = {0: 'grey', 4: 'amber', 5: 'green'}
CODE_NAME = {0: '1 x 1, code 0', 4: '2 x 1, code 4', 5: '2 x 2, code 5'}


def tilemap(name, title, code, marks, notes):
    """A 64 x 64 rate image, a square a tile, coloured by its code; the checks' pixels marked."""
    s = Svg(760, 470, name)
    s.text(20, 18, title, 12, INK, bold=True)
    c, x0, y0 = 6, 20, 34
    counts = {}
    for ty in range(64):
        tx = 0
        while tx < 64:   # one rectangle for each run of tiles of one code along a row
            k = code(tx, ty)
            end = tx
            while end < 64 and code(end, ty) == k:
                counts[k] = counts.get(k, 0) + 1
                end += 1
            fill, stroke, _ = COL[CODE_COL[k]]
            s.parts.append(f'<rect x="{x0 + tx * c}" y="{y0 + ty * c}" width="{(end - tx) * c}" height="{c}" fill="{fill}" stroke="{stroke}" stroke-width="0.25"/>')
            tx = end
    for (px, py, label) in marks:
        cx, cy = x0 + (px + 0.5) * c / 8, y0 + (py + 0.5) * c / 8
        s.parts.append(f'<circle cx="{cx:.1f}" cy="{cy:.1f}" r="4" fill="none" stroke="#1A202C" stroke-width="1.6"/>')
        s.text(cx + 6, cy + 4, label, 10, INK, bold=True)
    lx = 420
    for k, key in enumerate((0, 4, 5)):
        s.rect(lx, 44 + k * 24, 14, 14, CODE_COL[key], rx=2)
        s.text(lx + 22, 56 + k * 24, f'{CODE_NAME[key]}: {counts.get(key, 0)} tiles', 11, INK)
    for k, line in enumerate(notes):
        s.text(lx, 136 + k * 18, line, 11, INK if not line.startswith('(') else SOFT)
    return s.html(), counts


def street():
    """Steps 5 and 10: App A's rate image, and the pixels its checks read."""
    marks = [(338, 208, '1'), (472, 181, '2'), (142, 6, '3'), (288, 432, '4'), (464, 268, '5')]
    notes = ['the lamp hangs over (300, 228); its pool', 'of light is 210 pixels in radius', '',
             'the checks of the rates, by their pixel:', '1  (338, 208): 1 x 1, in the pool',
             '2  (472, 181): 2 x 1, at its edge', '3  (142, 6): 2 x 2, in the dark',
             '4  (288, 432): the dark stone, one colour', '5  (464, 268): a tile decided by its corner',
             '', '(one square for each 8 x 8 tile, 64 x 64;', '(worked out from rates.comp\'s rule)']
    html, counts = tilemap('l102-street', "App A's rate image: full rate where the lamp's light falls", street_code, marks, notes)
    assert counts == {0: 1521, 4: 496, 5: 2079}, counts
    return html


def rings():
    """Steps 5 and 15: App B's rate image, and the pixels its checks of the rates read."""
    marks = [(257, 165, '1'), (412, 215, '2'), (254, 40, '3'), (136, 62, '4')]
    notes = ['tiles whose centre is nearer the middle', 'than 100 pixels: 1 x 1; nearer than 180: 2 x 1', '',
             'the checks by their pixel:', '1  (257, 165): 1 x 1, a teal petal', '2  (412, 215): 2 x 1, a gold petal',
             '3  (254, 40): 2 x 2, a red petal', '4  (136, 62): a red petal\'s edge, four samples',
             '', '(one square for each 8 x 8 tile, 64 x 64;', '(the counts are the app\'s own log line)']
    html, counts = tilemap('l102-rings', "App B's rate image: rings of rates round the middle", mandala_code, marks, notes)
    assert counts == {0: 484, 4: 1092, 5: 2520}, counts
    return html


def grain():
    """Step 5: the grain at three rates, on a 4 x 4 block of pixels from an even corner."""
    s = Svg(760, 262, 'l102-grain')
    s.text(20, 18, 'the grain, 0.5 (sin(\u03c0 mod(x, 2)) + sin(\u03c0 mod(y, 2))), at the point each pixel is shaded at', 12, INK, bold=True)
    c = 34

    def g(v):
        return math.sin(math.pi * (v % 2))
    for k, (w, h, title) in enumerate([(1, 1, '1 x 1: each pixel\'s centre'), (2, 1, '2 x 1: rows of pairs'),
                                       (2, 2, '2 x 2: one value')]):
        x0, y0 = 40 + k * 240, 44
        s.text(x0 + 2 * c, 38, title, 11, INK, 'middle', bold=True)
        for y in range(4):
            for x in range(4):
                p = ((math.floor((x + 0.5) / w) + 0.5) * w, (math.floor((y + 0.5) / h) + 0.5) * h)
                t = 0.5 * (g(p[0]) + g(p[1]))
                t = 0.0 if abs(t) < 1e-6 else t
                col = 'blue' if t > 0 else ('amber' if t < 0 else 'grey')
                fill, stroke, _ = COL[col]
                s.parts.append(f'<rect x="{x0 + x * c}" y="{y0 + y * c}" width="{c}" height="{c}" fill="{fill}" stroke="#CBD5E0" stroke-width="1"/>')
                s.text(x0 + (x + 0.5) * c, y0 + (y + 0.5) * c + 4, f'{t:+g}' if t else '0', 11, INK, 'middle')
        for y in range(0, 4, h):
            for x in range(0, 4, w):
                s.parts.append(f'<rect x="{x0 + x * c + 2}" y="{y0 + y * c + 2}" width="{w * c - 4}" height="{h * c - 4}" fill="none" stroke="#2B6CB0" stroke-width="1.5"/>')
    s.text(20, 206, 'A pixel\'s centre is a half: there the grain is +1 or -1 each way. A 2-wide fragment area\'s centre is a whole number', 11, INK)
    s.text(20, 222, 'across, where it is 0: 2 x 1 keeps only the rows\' part, 2 x 2 keeps nothing. Whatever whole number the area starts', 11, INK)
    s.text(20, 238, 'at, its centre is a whole number: so a check of the grain holds on any GPU, which the specification lets lay its areas.', 11, INK)
    return s.html()


def paths():
    """Step 5: the rate image, and the two ways it is applied."""
    s = Svg(760, 262, 'l102-paths')
    s.text(20, 18, 'one rate image, two ways to apply it; the app logs which', 12, INK, bold=True)
    s.box(250, 34, 260, 52, ['the rate image, R8_UINT', 'one texel for each 8 x 8 tile: 0, 4 or 5'], 'amber', 11, bold_first=True)
    s.arrow(330, 88, 160, 118)
    s.arrow(430, 88, 600, 118)
    s.box(20, 120, 330, 92, ['the GPU offers VK_KHR_fragment_shading_rate', 'the rate image is the rendering\'s shading rate',
                             'attachment; the rasterizer makes one fragment', 'for each fragment area: the shader runs once,',
                             'gl_FragCoord at the area\'s centre'], 'blue', 11, bold_first=True)
    s.box(410, 120, 330, 92, ['it does not (lavapipe, here)', 'the fragment shader reads its tile\'s code,',
                              'works out its fragment area, laid from the', 'target\'s corner, and shades at the area\'s',
                              'centre: every pixel of the area, one colour'], 'green', 11, bold_first=True)
    s.text(20, 236, 'Both shade at the centre of the fragment area, so both draw the picture the checks expect. The GPU\'s path also', 11, INK)
    s.text(20, 252, 'saves the work: one invocation for an area. The emulation runs one for every pixel, and saves nothing.', 11, INK)
    return s.html()
