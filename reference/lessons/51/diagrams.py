"""Lesson 51's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l51-route')
    boxes = [(150, ['Steps 1 to 6', 'blocks, measured'], 'purple'), (76, ['Step 7', 'the file'], 'grey'),
             (96, ['Step 8', 'sizes'], 'blue'), (96, ['Step 9', 'copies'], 'blue'), (96, ['Step 10', 'families'], 'blue'),
             (96, ['Step 11', 'BC1'], 'green'), (70, ['Step 12', 'run'], 'green')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def blocks():
    """Step 1: an image of 10 x 10 in BC1, as blocks."""
    s = Svg(760, 270, 'l51-blocks')
    s.text(20, 22, 'a BC1 image of 10 x 10: 3 x 3 blocks of 4 x 4 texels, 8 bytes each', 13, INK, bold=True)
    x0, y0, t = 40, 40, 16
    for by in range(3):
        for bx in range(3):
            s.rect(x0 + bx * 4 * t, y0 + by * 4 * t, 4 * t - 2, 4 * t - 2, 'blue')
    s.rect(x0, y0, 10 * t - 2, 10 * t - 2, 'green', dashed=True)
    for k in (1, 2):   # the block edges, drawn again over the texels
        s.line(x0 + k * 4 * t - 1, y0, x0 + k * 4 * t - 1, y0 + 10 * t - 2, col=COL['blue'][1])
        s.line(x0, y0 + k * 4 * t - 1, x0 + 10 * t - 2, y0 + k * 4 * t - 1, col=COL['blue'][1])
    s.text(x0, y0 + 12 * t + 18, 'blue: the 3 x 3 blocks; dashed green: the 10 x 10 texels; the last blocks hang over the edge', 11, INK)
    s.text(300, 70, 'each block is one 4 x 4 square of texels, stored in 8 bytes,', 12, INK)
    s.text(300, 90, 'whatever the texels are: 3 x 3 blocks x 8 = 72 bytes.', 12, INK)
    s.text(300, 120, 'The texels past the edge are in the blocks too:', 12, INK)
    s.text(300, 140, '"the data corresponding to texels outside the image', 12, INK)
    s.text(300, 160, 'are irrelevant and undefined" (S3TC).', 12, INK)
    s.text(300, 190, 'Sizes, offsets and copies are counted in blocks.', 12, INK, bold=True)
    return s.html()


def families():
    """Step 3: three families, at least one whole on every device."""
    s = Svg(760, 150, 'l51-families')
    s.text(20, 22, 'every device has at least one family whole', 13, INK, bold=True)
    for x, lines, col in ((20, ['BC', 'BC1 to BC7, 16 formats', '4 x 4 blocks'], 'blue'),
                          (270, ['ETC2 and EAC', '10 formats', '4 x 4 blocks'], 'blue'),
                          (520, ['ASTC, LDR', '28 formats (UNORM, SRGB)', '4 x 4 to 12 x 12 blocks'], 'blue')):
        s.box(x, 40, 220, 90, lines, col, 11, bold_first=True)
    return s.html()


def bc1_layout():
    """Step 4: the 8 bytes of a BC1 block."""
    s = Svg(760, 250, 'l51-bc1')
    s.text(20, 22, 'a BC1 block: two colours, then a 2-bit code for each of the 16 texels', 13, INK, bold=True)
    for i, (label, col) in enumerate((('color0 lo', 'red'), ('color0 hi', 'red'), ('color1 lo', 'blue'), ('color1 hi', 'blue'),
                                      ('codes 0-3', 'amber'), ('codes 4-7', 'amber'), ('codes 8-11', 'amber'), ('codes 12-15', 'amber'))):
        s.box(20 + i * 92, 40, 88, 30, [f'{i}: {label}'], col, 10)
    s.text(20, 92, 'each colour a 16-bit R5G6B5 number, low byte first', 11, INK)
    x0, y0, t = 40, 110, 28
    for y in range(4):
        for x in range(4):
            s.box(x0 + x * t, y0 + y * t, t - 2, t - 2, [str(4 * y + x)], 'amber', 10)
    s.text(x0, y0 + 4 * t + 16, 'texel (x, y) is code 4y + x', 11, INK)
    return s.html()
