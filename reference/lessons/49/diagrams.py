"""Lesson 49's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT = '#2D3748', '#718096'


def route():
    s = Svg(760, 92, 'l49-route')
    s.box(10, 22, 170, 50, ['Steps 1 to 7', 'bytes, measured'], 'purple', 11, bold_first=True)
    s.arrow(181, 47, 189, 47)
    s.box(190, 22, 80, 50, ['Step 8', 'the file'], 'grey', 11, bold_first=True)
    s.arrow(271, 47, 279, 47)
    s.box(280, 22, 92, 50, ['Step 9', 'normalized'], 'blue', 11, bold_first=True)
    s.arrow(373, 47, 381, 47)
    s.box(382, 22, 92, 50, ['Step 10', 'small floats'], 'blue', 11, bold_first=True)
    s.arrow(475, 47, 483, 47)
    s.box(484, 22, 92, 50, ['Step 11', 'components'], 'blue', 11, bold_first=True)
    s.arrow(577, 47, 585, 47)
    s.box(586, 22, 76, 50, ['Step 12', 'decode'], 'blue', 11, bold_first=True)
    s.arrow(663, 47, 671, 47)
    s.box(672, 22, 80, 50, ['13, 14', 'encode'], 'green', 11, bold_first=True)
    return s.html()


def layout():
    """Step 2: where the components sit, by bytes and by bits."""
    s = Svg(760, 430, 'l49-layout')
    s.text(20, 22, 'not packed: the first component in the lowest address; packed: the first in the highest bits', 13, INK, bold=True)
    s.text(20, 50, 'R8G8B8A8_UNORM, bytes 0 to 3', 12, INK, bold=True)
    for i, (n, c) in enumerate((('R', 'red'), ('G', 'green'), ('B', 'blue'), ('A', 'grey'))):
        s.box(20 + i * 90, 58, 84, 30, [f'byte {i}: {n}'], c, 11)
    s.text(400, 50, 'B8G8R8A8_UNORM, bytes 0 to 3', 12, INK, bold=True)
    for i, (n, c) in enumerate((('B', 'blue'), ('G', 'green'), ('R', 'red'), ('A', 'grey'))):
        s.box(400 + i * 90, 58, 84, 30, [f'byte {i}: {n}'], c, 11)
    s.text(20, 124, 'A2B10G10R10_UNORM_PACK32: one 32-bit word, bit 31 on the left', 12, INK, bold=True)
    x0, w32 = 20, 720 / 32
    for bits, label, col, start in ((2, 'A', 'grey', 0), (10, 'B 29-20', 'blue', 2), (10, 'G 19-10', 'green', 12), (10, 'R 9-0', 'red', 22)):
        s.box(x0 + start * w32, 132, bits * w32 - 2, 30, [label], col, 11)
    s.text(20, 196, 'R5G6B5_UNORM_PACK16: one 16-bit word', 12, INK, bold=True)
    w16 = 720 / 16
    for bits, label, col, start in ((5, 'R 15-11', 'red', 0), (6, 'G 10-5', 'green', 5), (5, 'B 4-0', 'blue', 11)):
        s.box(x0 + start * w16, 204, bits * w16 - 2, 30, [label], col, 11)
    s.text(20, 268, 'X8_D24_UNORM_PACK32: X first, so the unused bits are on top', 12, INK, bold=True)
    for bits, label, col, start in ((8, 'X 31-24, unused', 'grey', 0), (24, 'D 23-0', 'amber', 8)):
        s.box(x0 + start * w32, 276, bits * w32 - 2, 30, [label], col, 11)
    s.text(20, 340, 'R10X6_UNORM_PACK16: X last, so the unused bits are at the bottom', 12, INK, bold=True)
    for bits, label, col, start in ((10, 'R 15-6', 'red', 0), (6, 'X 5-0, unused', 'grey', 10)):
        s.box(x0 + start * w16, 348, bits * w16 - 2, 30, [label], col, 11)
    s.text(20, 400, 'Each word, and each component of more than a byte, is in the machine\'s own byte order: little-endian on', 12, INK)
    s.text(20, 418, 'every machine this course runs on, so the word\'s lowest byte comes first in memory.', 12, INK)
    return s.html()


def normalized():
    """Step 3: UNORM and SNORM numbers on the line from 0 or -1 to 1."""
    s = Svg(760, 210, 'l49-norm')
    s.text(20, 22, 'a normalized number is a fraction of its largest: 8 bits', 13, INK, bold=True)
    x0, w = 90, 620
    s.line(x0, 70, x0 + w, 70, col=INK)
    for c, lab in ((0, '0'), (128, '128'), (255, '255')):
        x = x0 + w * c / 255
        s.line(x, 64, x, 76, col=INK)
        s.text(x, 58, lab, 11, INK, 'middle')
    s.text(x0, 92, '0.0', 11, SOFT, 'middle')
    s.text(x0 + w * 128 / 255, 92, '0.502', 11, SOFT, 'middle')
    s.text(x0 + w, 92, '1.0', 11, SOFT, 'middle')
    s.text(20, 70, 'UNORM', 12, INK, bold=True)
    s.line(x0, 140, x0 + w, 140, col=INK)
    for c, lab in ((-128, '-128'), (-127, '-127'), (0, '0'), (127, '127')):
        x = x0 + w * (c + 128) / 255
        s.line(x, 134, x, 146, col=INK)
        s.text(x + (-12 if c == -128 else 12 if c == -127 else 0), 128, lab, 11, INK, 'middle')
    s.text(x0 + 6, 162, '-1.0, both', 11, SOFT, 'start')
    s.text(x0 + w / 2 + 2, 162, '0.0', 11, SOFT, 'middle')
    s.text(x0 + w, 162, '1.0', 11, SOFT, 'middle')
    s.text(20, 140, 'SNORM', 12, INK, bold=True)
    s.text(20, 196, 'UNORM: c / 255. SNORM: max(c / 127, -1), so -128 and -127 both read as -1.0, and -1.0 is written as -127.', 12, INK)
    return s.html()


def floats():
    """Step 4: the bits of the small floats."""
    s = Svg(760, 300, 'l49-floats')
    s.text(20, 22, 'the small floats: a sign (when they have one), an exponent biased by 15, a mantissa', 13, INK, bold=True)
    x0, u = 20, 40
    rows = ((60, 'half float (R16_SFLOAT)', ((1, 'sign', 'grey'), (5, 'exponent', 'amber'), (10, 'mantissa', 'blue'))),
            (120, '11-bit float (in B10G11R11)', ((5, 'exponent', 'amber'), (6, 'mantissa', 'blue'))),
            (180, '10-bit float (in B10G11R11)', ((5, 'exponent', 'amber'), (5, 'mantissa', 'blue'))))
    for y, title, fields in rows:
        s.text(x0, y - 8, title, 12, INK, bold=True)
        at = 0
        for bits, label, col in fields:
            s.box(x0 + at * u, y, bits * u - 2, 28, [f'{label}, {bits}'] if bits > 1 else ['sign'], col, 11)
            at += bits
    s.text(480, 116, 'm mantissa bits, each its own exponent:', 11, INK, bold=True)
    s.text(480, 134, 'exponent 1 to 30: (1 + mantissa / 2^m)', 11, INK)
    s.text(480, 150, 'times 2^(exponent - 15)', 11, INK)
    s.text(480, 170, 'exponent 0: mantissa / 2^m times 2^-14,', 11, INK)
    s.text(480, 186, 'the denormals, down to 0', 11, INK)
    s.text(480, 206, 'exponent 31: infinity when the mantissa', 11, INK)
    s.text(480, 222, 'is 0, NaN otherwise', 11, INK)
    s.text(x0, 250, 'B10G11R11_UFLOAT_PACK32: one 32-bit word, B first, so on top', 12, INK, bold=True)
    w32 = 720 / 32
    for bits, label, col, start in ((10, 'B 31-22', 'blue', 0), (11, 'G 21-11', 'green', 10), (11, 'R 10-0', 'red', 21)):
        s.box(x0 + start * w32, 258, bits * w32 - 2, 30, [label], col, 11)
    return s.html()


def small_flow():
    """Step 10: FloatToSmallFloat."""
    return flow('l49-small', [
        ('start', ['FloatToSmallFloat(value, e, m, hasSign)']),
        ('if', ['not a number?', 'NaN'], ['exponent all ones,', 'the mantissa\'s top bit'], 'red', 'exit'),
        ('if', ['negative, and no sign bit?', 'an 11- or 10-bit float'], ['0'], 'red', 'exit'),
        ('if', ['infinity, or zero?', 'the two ends'], ['exponent all ones, mantissa 0;', 'or just the sign'], 'amber', 'exit'),
        ('do', ['split |value| into a fraction and a power of two;', 'the exponent field is that power, biased']),
        ('do', ['large enough to be normal: the exponent, then the', 'mantissa rounded, a tie to even (a carry is the next power)',
                'too small: a denormal, counted in the smallest steps, rounded']),
        ('if', ['did the exponent reach all ones?', 'past the largest (65520 for a half float)'], ['infinity'], 'amber', 'exit'),
        ('end', ['the sign, the exponent and the mantissa']),
    ], main_w=470, side_w=220, size=12).html()


def extract_walk():
    """Step 11: the packed word read from its last component up."""
    s = Svg(760, 150, 'l49-extract')
    s.text(20, 22, 'A2B10G10R10: from the last component to the first, each shifted by the bits of those after it', 13, INK, bold=True)
    x0, w32 = 20, 720 / 32
    for bits, label, col, start in ((2, 'A', 'grey', 0), (10, 'B', 'blue', 2), (10, 'G', 'green', 12), (10, 'R', 'red', 22)):
        s.box(x0 + start * w32, 40, bits * w32 - 2, 30, [label], col, 11)
    for k, (t, x) in enumerate((('4th: A, shift 30', 20), ('3rd: B, shift 20', 150), ('2nd: G, shift 10', 360), ('1st: R, shift 0', 580))):
        s.text(x, 96, t, 12, INK, bold=True)
    s.text(20, 126, 'Each component is the bits at its shift, as many as it has; the next one starts past them. R comes first.', 12, INK)
    return s.html()


def pack_walk():
    """Step 13: the packed word built the same way."""
    s = Svg(760, 150, 'l49-pack')
    s.text(20, 22, 'The same walk, building the word: each component masked, then shifted into place', 13, INK, bold=True)
    x0, w32 = 20, 720 / 32
    for bits, label, col, start in ((2, 'A', 'grey', 0), (10, 'B << 20', 'blue', 2), (10, 'G << 10', 'green', 12), (10, 'R << 0', 'red', 22)):
        s.box(x0 + start * w32, 40, bits * w32 - 2, 30, [label], col, 11)
    s.text(20, 96, 'Each component, cut to its own bits, goes in at its shift; the next starts past it: R, G, B, then A at bit 30.', 12, INK)
    s.text(20, 120, 'Without the mask, a negative SNORM or SINT number, all ones above its bits, would spill into the next.', 12, INK)
    return s.html()


def decode_flow():
    """Step 12: DecodeTexel."""
    return flow('l49-decode', [
        ('start', ['DecodeTexel(format, texel)']),
        ('if', ['a format this does not cover?', 'not in the table, compressed, shared exponent, padded,', '64-bit integers, depth and stencil together'],
         ['that NotSupported error'], 'red', 'exit'),
        ('if', ['not one texel\'s bytes?', 'too few or too many'], ['InvalidArgument'], 'red', 'exit'),
        ('do', ['take the components out of the bytes (Step 11)']),
        ('do', ['each component by its kind: UNORM, SRGB (not A),', 'SNORM, the integers, the floats',
                'into the slot of its name: R G B A, D and S into 0']),
        ('end', ['the TexelValue: missing components 0, alpha 1']),
    ], main_w=470, side_w=220, size=12).html()
