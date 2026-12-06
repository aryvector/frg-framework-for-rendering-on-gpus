"""Lesson 123's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg  # noqa: E402

INK, SOFT = '#2D3748', '#718096'
SCALE = 3.6                      # pixels a byte, in the table figures
X0 = 40


def route():
    s = Svg(760, 92, 'l123-route')
    boxes = [(160, ['Steps 1 to 6', 'the table, measured'], 'purple'), (80, ['Step 7', 'one file'], 'grey'),
             (110, ['Step 8', 'limits, regions'], 'green'), (80, ['Step 9', 'the plan'], 'blue'),
             (80, ['Step 10', 'the check'], 'blue'), (80, ['Step 11', 'filling'], 'blue'), (90, ['Step 12', 'run it'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def _cells(s, y, cells, ticks):
    for off, size, name, col in cells:
        s.box(X0 + off * SCALE, y, size * SCALE - 4, 40, [name], col, 11)
    for t in ticks:
        s.text(X0 + t * SCALE, y + 56, str(t), 10, SOFT)


def table():
    """Steps 1 and 2: the table as planned on the course's GPU, and the record each instance's offset picks."""
    s = Svg(760, 300, 'l123-table')
    s.text(20, 18, 'the table as planned here: handle 32 bytes, strides multiples of 16, regions on 32: bytes from its start', 12, INK, bold=True)
    cells = [(0, 32, 'ray gen', 'purple'), (32, 32, 'miss', 'grey'), (64, 32, 'hit 0', 'red'), (96, 32, 'hit 1', 'green'),
             (128, 32, 'hit 2', 'blue')]
    _cells(s, 44, cells, (0, 32, 64, 96, 128, 160))
    s.text(X0, 124, 'ray generation {0, 32, 32}, its size its stride: one record; miss {32, 32, 32}; hit {64, 32, 96}', 11, INK)
    s.text(20, 160, 'a ray that hits an instance reads the hit record at', 11, INK, bold=True)
    s.text(20, 180, 'hit start + stride x (instance offset + geometry index x sbtRecordStride + sbtRecordOffset)', 11, INK)
    s.text(20, 200, 'here one geometry and sbtRecordOffset 0: the record is the instance\'s own offset', 11, SOFT)
    for k, (col, name) in enumerate((('red', 'instance 0: offset 0'), ('green', 'instance 1: offset 1'), ('blue', 'instance 2: offset 2'))):
        x = 40 + k * 240
        s.box(x, 222, 200, 40, [name], col, 11)
        s.text(x + 100, 282, f'byte {64 + 32 * k}: the {col} hit group (group {2 + k})', 10, INK, 'middle')
    return s.html()


def doubled():
    """Step 3: the hit records written 32 bytes apart and read 64 apart."""
    s = Svg(760, 250, 'l123-doubled')
    sc, x0 = 3.0, 100
    at = lambda byte: x0 + (byte - 64) * sc
    s.text(20, 18, 'written at a stride of 32, traced at 64: record 1 is read where record 2 was written, record 2 past the end', 12, INK, bold=True)
    s.text(20, 78, 'as written', 11, INK, bold=True)
    for off, name, col in ((64, 'hit 0', 'red'), (96, 'hit 1', 'green'), (128, 'hit 2', 'blue')):
        s.box(at(off), 54, 32 * sc - 4, 40, [name], col, 11)
    s.box(at(160), 54, 96 * sc - 4, 40, ['past the table'], 'grey', 11, dashed=True)
    for t in (64, 96, 128, 160, 256):
        s.text(at(t), 110, str(t), 10, SOFT)
    s.text(20, 150, 'as read', 11, INK, bold=True)
    reads = [(64, 'offset 0 reads byte 64: hit 0, red'), (128, 'offset 1 reads byte 128: hit 2, blue'),
             (192, 'offset 2 reads byte 192: past the end')]
    for k, (byte, text) in enumerate(reads):
        s.arrow(at(byte) + 4, 138 + 22 * k, at(byte) + 4, 116)
        s.text(at(byte) + 12, 144 + 22 * k, text, 11, INK)
    s.text(20, 236, 'Measured: the green arrow drawn blue, the blue one gone to the sky; the layer reported the region past its buffer.', 11, INK)
    return s.html()


def overlap():
    """Step 5: hit records 16 bytes apart, each 32-byte handle written over half of the one before."""
    s = Svg(760, 210, 'l123-overlap')
    s.text(20, 18, 'records 16 bytes apart, handles 32 long: each handle written over the back half of the one before', 12, INK, bold=True)
    for k, col in enumerate(('red', 'green', 'blue')):
        x = X0 + 80 + k * 16 * SCALE * 1.5
        s.box(x, 44 + k * 34, 32 * SCALE * 1.5 - 4, 28, [f'handle {k}, written at {16 * k}'], col, 10)
    s.text(20, 168, 'Left in the table: the front half of handles 0 and 1, all of handle 2. A record\'s handle is not whole.', 11, INK)
    s.text(20, 190, 'Measured: this GPU drew the right picture anyway, and the layer reported no error; FillSbt refuses it.', 11, INK)
    return s.html()


def check():
    """Step 10: the order ValidateSbt says things in."""
    s = Svg(760, 230, 'l123-check')
    s.text(20, 18, 'ValidateSbt: the limits first, then each region with records, then the ray generation region\'s size', 12, INK, bold=True)
    s.box(20, 40, 210, 50, ['handle size 0?', 'said alone, and nothing else'], 'amber', 11, bold_first=True)
    s.arrow(232, 65, 258, 65)
    s.box(260, 40, 250, 160, ['each region with records', 'ray generation, miss, hit,', 'callable, in that order:', '',
                              'its address on the alignment', 'its stride a multiple (not ray gen)', 'its stride at most the limit (not ray gen)',
                              'its end within the table'], 'blue', 11, bold_first=True)
    s.arrow(512, 120, 528, 120)
    s.box(530, 90, 210, 60, ['the ray generation region', 'empty: said; else its size', 'must be its stride'], 'green', 11, bold_first=True)
    s.text(20, 222, 'Each sentence names what is wrong and, where Vulkan has one, the limit and the VUID of the rule it keeps.', 11, INK)
    return s.html()
