"""Lesson 96's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l96-route')
    boxes = [(150, ['Steps 1 to 6', 'measured'], 'purple'), (90, ['Step 7', 'the files'], 'grey'),
             (200, ['Steps 8 to 12', 'App A: the corridor'], 'blue'), (200, ['Steps 13 to 17', 'App B: the mosaic'], 'green'),
             (70, ['Step 18', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def block():
    """Steps 1 and 2: a 2 x 2 block across a tile edge, and the rate of change the hardware takes over it."""
    s = Svg(760, 280, 'l96-block')
    s.text(20, 18, 'the hardware\'s rate of change: a pixel\'s value less its neighbour\'s in its 2 x 2 block (values for example)', 12, INK, bold=True)
    cell = 70
    for side, (x0, title, us, note) in enumerate([
            (40, 'drawn forward: the block in one triangle', ['0.50', '0.52', '0.50', '0.52'], 'du/dx 0.02: 1.3 texels of 64 a pixel, level 0 or near it'),
            (420, 'in the resolve, across a tile edge', ['0.98', '0.00', '0.98', '0.00'], 'du/dx -0.98: 63 texels a pixel, level 6, the 1 x 1 average')]):
        s.text(x0, 46, title, 12, INK, bold=True)
        for k in range(4):
            cx, cy = x0 + (k % 2) * cell, 60 + (k // 2) * cell
            col = 'blue' if side == 0 or k % 2 == 0 else 'green'
            s.box(cx, cy, cell - 6, cell - 6, [f'u {us[k]}'], col, 11)
        s.text(x0, 220, note, 11, INK)
    s.text(420, 240, 'blue: one tile, green: the next, its u starting again at 0', 11, SOFT)
    s.text(40, 262, 'from the pixel\'s own triangle, the rate is the forward one, wherever the pixel is', 11, SOFT)
    return s.html()


def rates():
    """App B, Step 15: the coordinate here, one pixel right and one pixel down, all from this pixel's triangle. In words;
    drawn in the left 350 units of 600."""
    return flow('l96-rates', [
        ('start', ['the id less 1: the triangle;', 'its three corners, projected', 'and put on the screen']),
        ('do', ['each corner\'s coordinate from', 'its vertex\'s number: corner', 'k is (k & 1, k >> 1)']),
        ('do', ['here: Lesson 95\'s rebuild,', 'made a function of a screen', 'position, at the pixel\'s centre']),
        ('do', ['the same function one pixel', 'right, and one pixel down,', 'with the same triangle']),
        ('end', ['the two rates: each of those', 'less the coordinate here,', 'whatever the pixels beside show']),
    ], main_w=310, side_w=0, size=12, total_w=600).html()


def gbuffer():
    """App A, Step 9: what the first pass stores, a pixel's three texels, and what the second pass makes of them."""
    s = Svg(760, 200, 'l96-gbuffer')
    s.box(10, 70, 150, 60, ['first pass', 'every tile, drawn'], 'blue', 12, bold_first=True)
    rows = [('uvs: R32G32_SFLOAT, 8 bytes', 'the coordinate, u and v'),
            ('rates: R16G16B16A16_SFLOAT, 8 bytes', 'dFdx and dFdy of it'),
            ('places: R32_UINT, 4 bytes', 'the texture\'s place + 1; 0 sky')]
    for k, (a, b) in enumerate(rows):
        y = 20 + 55 * k
        s.box(220, y, 300, 45, [a, b], 'amber', 11)
        s.arrow(160, 100, 218, y + 22)
        s.arrow(520, y + 22, 588, 100)
    s.box(590, 70, 160, 60, ['second pass', 'one triangle, sampled'], 'green', 12, bold_first=True)
    s.text(220, 192, 'one texel of each, at the pixel: texelFetch, nothing filtered; 20 bytes a pixel in all', 11, SOFT)
    return s.html()


def aniso():
    """App A, Step 12: a pixel's footprint in the texture, its two rates, and the samples along its long side."""
    s = Svg(760, 250, 'l96-aniso')
    s.text(20, 20, 'a far pixel of the floor: its footprint in the texture, long down the corridor, short across it', 12, INK, bold=True)
    # The footprint: a parallelogram from (80, 190), long side along (300, -54), length 304.8; short side (0, -62).
    # 304.8 / 62 = 4.9, rounded up: 5 samples, each a step of 61 by the short side of 62.
    s.path('M80,190 L380,136 L380,74 L80,128 Z', arrow=False)
    s.arrow(80, 190, 380, 136)
    s.text(250, 188, 'the long side: the rate down the screen', 11, INK)
    s.arrow(80, 190, 80, 128)
    s.text(20, 212, 'the short side: the rate across', 11, INK)
    n = 5
    for k in range(n):
        t = (k + 0.5) / n
        cx, cy = 80 + 300 * t, 190 - 54 * t - 31
        s.rect(cx - 26, cy - 26, 52, 52, 'green', rx=26)
    s.text(410, 80, 'the long side is 4.9 times', 11, INK)
    s.text(410, 96, 'the short: 5 samples, each', 11, INK)
    s.text(410, 112, 'a footprint about as wide', 11, INK)
    s.text(410, 128, 'as it is long', 11, INK)
    s.text(20, 242, 'one sample would read the level of the long side, and blur the short one with it (Lesson 28, Step 9)', 11, SOFT)
    return s.html()


def atlas():
    """App B, Steps 16 and 17: the atlas, a stone's part of it, the coordinate moved in, and the half texel kept."""
    s = Svg(760, 260, 'l96-atlas')
    s.text(20, 18, 'the atlas, 256 x 256: stone s at column s mod 4, row s / 4', 12, INK, bold=True)
    for k in range(16):
        x, y = 20 + (k % 4) * 52, 30 + (k // 4) * 52
        s.box(x, y, 50, 50, [str(k)], 'blue' if k == 6 else 'grey', 11)
    s.arrow(228, 108, 300, 108)
    s.text(232, 98, 'stone 6', 11, INK)
    s.rect(310, 40, 200, 200, 'blue', rx=2)
    s.rect(330, 60, 160, 160, 'green', rx=2, dashed=True)
    s.text(316, 34, 'its part: origin (0.5, 0.25)', 11, INK)
    s.text(340, 140, 'where the coordinate', 11, INK)
    s.text(340, 156, 'may go: half a texel', 11, INK)
    s.text(340, 172, 'of the level read in', 11, INK)
    s.text(530, 70, 'in the atlas:', 11, INK, bold=True)
    s.text(530, 88, 'origin + here x 0.25', 11, INK)
    s.text(530, 106, 'both rates x 0.25', 11, INK)
    s.text(530, 140, 'the band between:', 11, INK, bold=True)
    s.text(530, 158, 'a filter there would', 11, INK)
    s.text(530, 176, 'read the next stone', 11, INK)
    return s.html()
