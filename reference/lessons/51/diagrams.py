"""Lesson 51's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import COL, Svg, flow  # noqa: E402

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
    s.text(20, 22, 'every device has at least one family whole; the course\'s GPU has BC', 13, INK, bold=True)
    for x, lines, col in ((20, ['BC', 'BC1 to BC7, 16 formats', '4 x 4 blocks', 'here: all 16'], 'green'),
                          (270, ['ETC2 and EAC', '10 formats', '4 x 4 blocks', 'here: none'], 'grey'),
                          (520, ['ASTC, LDR', '28 formats (UNORM, SRGB)', '4 x 4 to 12 x 12 blocks', 'here: none'], 'grey')):
        s.box(x, 40, 220, 90, lines, col, 11, bold_first=True)
    return s.html()


def bc1_layout():
    """Step 4: the 8 bytes of a BC1 block."""
    s = Svg(760, 250, 'l51-bc1')
    s.text(20, 22, 'a BC1 block: two colours, then a 2-bit code for each of the 16 texels', 13, INK, bold=True)
    for i, (label, col) in enumerate((('color0 lo', 'red'), ('color0 hi', 'red'), ('color1 lo', 'blue'), ('color1 hi', 'blue'),
                                      ('codes 0-3', 'amber'), ('codes 4-7', 'amber'), ('codes 8-11', 'amber'), ('codes 12-15', 'amber'))):
        s.box(20 + i * 92, 40, 88, 30, [f'{i}: {label}'], col, 10)
    s.text(20, 92, 'each colour R5G6B5, little-endian: red c >> 11 (5 bits), green (c >> 5) & 63, blue c & 31', 11, INK)
    x0, y0, t = 40, 110, 28
    for y in range(4):
        for x in range(4):
            s.box(x0 + x * t, y0 + y * t, t - 2, t - 2, [str(4 * y + x)], 'amber', 10)
    s.text(x0, y0 + 4 * t + 16, 'texel (x, y) is code 4y + x', 11, INK)
    s.text(200, 126, 'color0 > color1: four colours', 12, INK, bold=True)
    s.text(200, 144, '0: c0  ·  1: c1  ·  2: (2 c0 + c1) / 3  ·  3: (c0 + 2 c1) / 3', 11, INK)
    s.text(200, 172, 'color0 <= color1: three colours and black', 12, INK, bold=True)
    s.text(200, 190, '0: c0  ·  1: c1  ·  2: (c0 + c1) / 2  ·  3: black, transparent in BC1_RGBA', 11, INK)
    s.text(200, 218, 'per component, in exact arithmetic; a GPU decodes to its own precision', 11, SOFT)
    return s.html()


def copy_flow():
    """Step 9: CopyRegionProblems, one check after another, every broken rule kept."""
    return flow('l51-copy', [
        ('start', ['CopyRegionProblems(image, region)']),
        ('if', ['the format is not in the format table?', 'then there is no block to measure against'],
         ['no problems: an empty list'], 'grey', 'exit'),
        ('do', ['look up the block\'s size, and the size of the mip level the region names']),
        ('do', ['each offset, x, y and z: a whole number of blocks in? (07274 to 07276)']),
        ('do', ['each size, width, height and depth: a whole number of blocks,',
                'or running to the level\'s edge? (00207 to 00209)']),
        ('do', ['the buffer\'s row length and image height: whole blocks? (09106, 09107)']),
        ('if', ['a colour format?', 'no depth, no stencil (multi-planar ones', 'are not in the table: they ended above)'], ['the buffer offset: a', 'multiple of one block\'s', 'bytes? (07975)'], 'amber', 'join'),
        ('end', ['every broken rule\'s message, in that order']),
    ], main_w=490, side_w=200, size=12, note='No check stops the others: a region that breaks four rules gets four messages.').html()


def has_family():
    """Step 10: HasFamily, a loop over the family's formats that stops at the first one short of a feature."""
    s = Svg(760, 408, 'l51-has')
    x, w, size = 70, 420, 12
    def at(y, h, lines, col, bold=False):
        s.box(x, y, w, h, lines, col, size, bold_first=bold)
        return y, h
    y0, h0 = at(14, 32, ['HasFamily(physical, family)'], 'grey', True)
    y1, h1 = at(80, 48, ['the three features the rule names: sampled, blit', 'source, and filtered linearly when sampled'], 'blue')
    y2, h2 = at(162, 48, ['the next format of the family\'s list', '(16, 10 or 28 of them)'], 'blue')
    y3, h3 = at(244, 48, ['does this format lack one of the three?', 'its features with optimal tiling'], 'amber', True)
    y4, h4 = at(326, 32, ['another format left?'], 'amber', True)
    for (ya, ha), yb in (((y0, h0), y1), ((y1, h1), y2), ((y2, h2), y3), ((y3, h3), y4)):
        s.arrow(x + w / 2, ya + ha, x + w / 2, yb - 2)
    s.text(x + w / 2 + 8, y3 + h3 + 21, 'no', 12, INK)
    # yes, this format lacks a feature: return false at once
    sx, sw = 560, 190
    s.box(sx, y3 + 2, sw, 44, ['return false:', 'the family is not whole'], 'red', size)
    s.arrow(x + w, y3 + h3 / 2, sx - 2, y3 + h3 / 2)
    s.text(x + w + (sx - x - w) / 2 - 4, y3 + h3 / 2 - 6, 'yes', 12, INK, 'middle')
    # yes, another format: back up to the next one
    s.path(f'M{x},{y4 + h4 / 2} L{x - 40},{y4 + h4 / 2} L{x - 40},{y2 + h2 / 2} L{x - 2},{y2 + h2 / 2}')
    s.text(x - 36, y4 + h4 / 2 - 6, 'yes', 12, INK)
    # no format left: every one had all three
    s.box(sx, y4 - 6, sw, 44, ['return true:', 'every format has all three'], 'green', size)
    s.arrow(x + w, y4 + h4 / 2, sx - 2, y4 + h4 / 2)
    s.text(x + w + (sx - x - w) / 2 - 4, y4 + h4 / 2 - 6, 'no', 12, INK, 'middle')
    s.text(x, y4 + h4 + 40, 'the first format short of a feature ends the loop: all of the family, or not the family', 12, SOFT)
    return s.html()


def decode_flow():
    """Step 11: DecodeBc1Block, the mode decided once, then each texel."""
    return flow('l51-decode', [
        ('start', ['DecodeBc1Block(block, alpha)']),
        ('do', ['read the two colours and the word of codes, each little-endian']),
        ('do', ['turn each colour into red, green and blue, each from 0 to 1']),
        ('do', ['decide the mode, once for the block: four colours when colour 0 is the larger 16-bit',
                'number; otherwise three colours and black']),
        ('do', ['for each of the 16 texels: its 2-bit code picks one of the mode\'s four colours,',
                'worked out component by component']),
        ('do', ['its alpha: 0 only for BC1_RGBA\'s black in a three-colour block; 1 for every other texel']),
        ('end', ['the 16 texels, in the order 4y + x']),
    ], main_w=720, side_w=250, size=12).html()
