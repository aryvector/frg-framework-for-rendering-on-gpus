"""Lesson 16's figures."""
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402


def route():
    s = Svg(760, 92, 'l16-route')
    s.box(10, 22, 190, 50, ['Steps 1 to 8', 'caches, atoms, two files'], 'purple', 11, bold_first=True)
    s.arrow(201, 47, 215, 47)
    s.box(216, 22, 190, 50, ['Steps 9 to 11', 'the arithmetic, Allocate'], 'blue', 11, bold_first=True)
    s.arrow(407, 47, 421, 47)
    s.box(422, 22, 190, 50, ['Steps 12 and 13', 'Flush and Invalidate'], 'blue', 11, bold_first=True)
    s.arrow(613, 47, 627, 47)
    s.box(628, 22, 122, 50, ['Step 14', '10 of 10'], 'green', 11, bold_first=True)
    return s.html()


def caches():
    """Coherent: the hardware keeps the CPU's cache and the memory in step. Not coherent: Flush and Invalidate do."""
    s = Svg(760, 290, 'l16-caches')
    s.text(20, 20, 'one mapped buffer, and the two places its bytes can be', 13, '#2D3748', bold=True)
    s.box(20, 40, 170, 50, ['the CPU', 'writes and reads'], 'grey', 11, bold_first=True)
    s.box(20, 120, 170, 50, ['the CPU\'s cache', 'a copy of some bytes'], 'amber', 11, bold_first=True)
    s.box(20, 220, 170, 50, ['the memory', 'what the GPU reads'], 'blue', 11, bold_first=True)
    s.box(560, 220, 180, 50, ['the GPU', 'reads and writes memory'], 'purple', 11, bold_first=True)
    s.arrow(105, 91, 105, 118)
    s.arrow(191, 245, 558, 245)
    s.arrow(558, 255, 191, 255)
    # flush: cache down to memory; invalidate: the cache's copy dropped
    s.arrow(70, 171, 70, 218)
    s.text(78, 200, 'Flush', 12, '#1C4532', bold=True)
    s.path('M 140 218 L 140 171', dashed=True)
    s.text(148, 200, 'Invalidate', 12, '#742A2A', bold=True)
    s.text(240, 130, 'coherent memory: the hardware keeps cache and memory in step', 12, '#1C4532')
    s.text(240, 152, 'memory that is not coherent: the program does, with Flush and Invalidate', 12, '#742A2A')
    return s.html()


def _atoms(s, x, y, w, total, atom, mark=None, label=''):
    """A strip of `total` bytes in atoms of `atom`; mark: (start, end, colour) ranges drawn over it."""
    scale = w / total
    for i in range(total // atom):
        s.rect(x + i * atom * scale, y, atom * scale, 26, 'grey', rx=1)
        s.text(x + i * atom * scale, y + 42, str(i * atom), 11, '#4A5568', 'middle')
    s.text(x + w, y + 42, str(total), 11, '#4A5568', 'middle')
    for start, end, col in (mark or []):
        s.rect(x + start * scale, y + 4, (end - start) * scale, 18, col, rx=2)
    if label:
        s.text(x - 10, y + 18, label, 12, '#2D3748', 'end', bold=True)


def atoms():
    """100 to 150 in atoms of 64 becomes 64 to 192."""
    s = Svg(760, 194, 'l16-atoms')
    s.text(20, 20, 'Flush(offset 100, size 50), bytes 100 to 149, in atoms of 64 bytes (the course\'s GPU reports 64)', 13, '#2D3748', bold=True)
    _atoms(s, 150, 40, 580, 256, 64, [(100, 150, 'amber')], 'asked for')
    _atoms(s, 150, 110, 580, 256, 64, [(64, 192, 'green')], 'handed over')
    s.text(20, 186, 'Offset 100 is rounded down to 64; the end, 150, up to 192: offset 64, size 128, bytes 64 to 191.', 12, '#2D3748')
    return s.html()


def shared():
    """Two allocations in one atom: invalidating one throws away the other's unflushed writes."""
    s = Svg(760, 210, 'l16-shared')
    s.text(20, 20, 'two allocations of 100 bytes, alignment 16, packed as Lesson 11 packs them', 13, '#2D3748', bold=True)
    _atoms(s, 150, 58, 580, 256, 64, [(0, 100, 'blue'), (112, 212, 'purple')], 'memory')
    s.text(150 + 50 * 580 / 256, 50, 'A: bytes 0 to 99', 11, '#2A4365', 'middle')
    s.text(150 + 162 * 580 / 256, 50, 'B: bytes 112 to 211', 11, '#44337A', 'middle')
    x0, x1 = 150 + 64 * 580 / 256, 150 + 128 * 580 / 256
    s.path(f'M {x0:.1f} 54 L {x1:.1f} 54 L {x1:.1f} 86 L {x0:.1f} 86 Z', dashed=True, arrow=False)
    s.text(150 + 96 * 580 / 256, 118, 'one atom, bytes 64 to 127, holds bytes of both', 11, '#742A2A', 'middle')
    s.text(20, 150, '1. The CPU writes B\'s first bytes, into its cache. Not flushed yet: B\'s owner flushes before its submit.', 12, '#2D3748')
    s.text(20, 172, '2. A\'s owner invalidates A, to read what the GPU wrote: offset 0, size 100, widened to bytes 0 to 127.', 12, '#2D3748')
    s.text(20, 194, '3. Bytes 112 to 127 are B\'s. The cache\'s copy of them is thrown away: B\'s write may be lost.', 12, '#742A2A', bold=True)
    return s.html()


def order():
    """The order of one round trip through memory that is not coherent."""
    s = Svg(760, 120, 'l16-order')
    s.text(20, 20, 'one round trip, CPU to GPU and back, in time order', 13, '#2D3748', bold=True)
    steps = [('write', 'through the', 'mapped pointer', 'grey'),
             ('Flush', 'the bytes', 'written', 'green'),
             ('submit', 'the copy;', 'the GPU runs it', 'purple'),
             ('barrier', 'the copy\'s writes', 'to the host', 'amber'),
             ('fence', 'Wait: the', 'copy has run', 'blue'),
             ('Invalidate', 'then read', 'the result', 'green')]
    for i, (a, b, c, col) in enumerate(steps):
        x = 20 + i * 123
        s.box(x, 40, 113, 62, [a, b, c], col, 11, bold_first=True)
        if i < len(steps) - 1:
            s.arrow(x + 114, 71, x + 122, 71)
    return s.html()
