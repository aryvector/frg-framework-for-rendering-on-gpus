"""Lesson 144's figures."""
from pathlib import Path
import math
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'lessonkit'))
from svgkit import Svg, flow  # noqa: E402

INK, SOFT, RED, BLUE, GREEN, AMBER = '#2D3748', '#718096', '#C53030', '#2B6CB0', '#2F855A', '#B7791F'

# The 16 points of each set, worked out here with the engine's own integer arithmetic, as Lesson 139's Random.cpp and
# this lesson's LowDiscrepancy.cpp do it: PCG, the bits reversed, dimension 1, Owen scrambling, ToUnitFloat (exact in
# double). Pixel (0, 0)'s PixelRng; the first 16 Sobol points; ScrambledSobol with PcgHash(2 x 0 + 1), PcgHash(2 x 0 + 2).
M32 = 0xFFFFFFFF


def _pcg_hash(v):
    s = (v * 747796405 + 2891336453) & M32
    w = (((s >> ((s >> 28) + 4)) ^ s) * 277803737) & M32
    return (w >> 22) ^ w


def _next_uint(state):
    s = (state[0] * 747796405 + 2891336453) & M32
    state[0] = s
    w = (((s >> ((s >> 28) + 4)) ^ s) * 277803737) & M32
    return (w >> 22) ^ w


def _unit(bits):
    return (bits >> 8) / 16777216.0


def _reverse(x):
    return int(f'{x:032b}'[::-1], 2)


def _dim1(i):
    r, v = 0, 1 << 31
    while i:
        if i & 1:
            r ^= v
        i >>= 1
        v ^= v >> 1
    return r


def _owen(x, seed):
    x = (_reverse(x) + seed) & M32
    for c in (0x6c50b47c, 0xb82f1e52, 0xc7afe638, 0x8d22f6e6):
        x ^= (x * c) & M32
    return _reverse(x)


_state = [_pcg_hash(0 ^ _pcg_hash(0))]                 # PixelRng(0, 0, width, 0): (0 x width + 0) ^ PcgHash(0)
RANDOM = [(_unit(_next_uint(_state)), _unit(_next_uint(_state))) for _ in range(16)]
SOBOL = [(_unit(_reverse(i)), _unit(_dim1(i))) for i in range(16)]
SCRAMBLED = [(_unit(_owen(_reverse(i), _pcg_hash(1))), _unit(_owen(_dim1(i), _pcg_hash(2)))) for i in range(16)]


def _cells(pts):
    """How many of the 4 x 4 cells hold 0, 1, 2, 3 ... points."""
    count = [0] * 16
    for x, y in pts:
        count[int(x * 4) + 4 * int(y * 4)] += 1
    return {n: count.count(n) for n in set(count)}


def route():
    s = Svg(760, 92, 'l144-route')
    boxes = [(150, ['Steps 1 to 6', 'even points, measured'], 'purple'), (70, ['Step 7', 'one file'], 'grey'),
             (100, ['Step 8', 'bits reversed'], 'blue'), (100, ['Step 9', 'dimension 1'], 'blue'),
             (100, ['Step 10', 'the scramble'], 'blue'), (100, ['Step 11', 'stratified?'], 'blue'), (60, ['Step 12', 'run'], 'grey')]
    x = 10
    for k, (w, text, col) in enumerate(boxes):
        if k:
            s.arrow(x - 9, 47, x - 1, 47)
        s.box(x, 22, w, 50, text, col, 11, bold_first=True)
        x += w + 10
    return s.html()


def _square(s, x0, y0, size, pts, title, sub, col, grid):
    s.rect(x0, y0, size, size, 'grey', 0)
    for k in range(1, grid):
        s.line(x0 + k * size / grid, y0, x0 + k * size / grid, y0 + size, col=SOFT, dashed=True)
        s.line(x0, y0 + k * size / grid, x0 + size, y0 + k * size / grid, col=SOFT, dashed=True)
    # The quarter disc, centred on the bottom-left corner.
    pts_arc = [(x0 + size * math.cos(math.radians(a)), y0 + size - size * math.sin(math.radians(a))) for a in range(0, 91, 3)]
    d = 'M' + ' L'.join(f'{x:.1f},{y:.1f}' for x, y in pts_arc)
    s.parts.append(f'<path d="{d}" fill="none" stroke="{AMBER}" stroke-width="2"/>')   # solid, unlike the dashed grid
    for (px, py) in pts:
        s.rect(x0 + px * size - 3, y0 + size - py * size - 3, 6, 6, col, 3)
    s.text(x0, y0 - 24, title, 12, INK, bold=True)
    s.text(x0, y0 - 8, sub, 11, SOFT)


def points():
    """Steps 1, 2 and 4: 16 random points, the first 16 Sobol points, and 16 scrambled ones, over a 4 x 4 grid."""
    s = Svg(760, 330, 'l144-points')
    _square(s, 20, 50, 200, RANDOM, '16 random', 'clumps, and empty cells', 'red', 4)
    _square(s, 270, 50, 200, SOBOL, 'the first 16 Sobol points', 'one in every cell', 'blue', 4)
    _square(s, 520, 50, 200, SCRAMBLED, '16 scrambled Sobol points', 'still one in every cell', 'green', 4)
    c = _cells(RANDOM)
    assert _cells(SOBOL) == {1: 16} and _cells(SCRAMBLED) == {1: 16}
    s.text(20, 290, f'The amber curve is the quarter disc. Of the 4 x 4 cells the random points leave {c.get(0, 0)} empty, {c.get(3, 0)} with 3 points', 12, INK)
    s.text(20, 310, f'and {c.get(2, 0)} with 2; both Sobol sets put one point in each cell, and in each cell of the 16 x 1 to 1 x 16 grids too.', 12, INK)
    return s.html()


def scramble():
    """Step 4: the scramble's four parts: reverse, add the seed and mix, reverse back (Step 10 says why each)."""
    s = Svg(760, 92, 'l144-scramble')
    s.box(10, 20, 150, 56, ['the fraction', 'top bit first'], 'grey', 12, bold_first=True)
    s.arrow(160, 48, 186, 48)
    s.box(188, 20, 150, 56, ['ReverseBits', 'top bit now bit 0'], 'blue', 12, bold_first=True)
    s.arrow(338, 48, 364, 48)
    s.box(366, 20, 200, 56, ['the seed added,', 'then four mixes'], 'amber', 12, bold_first=True)
    s.arrow(566, 48, 592, 48)
    s.box(594, 20, 156, 56, ['ReverseBits', 'back again'], 'blue', 12, bold_first=True)
    return s.html()


def error():
    """Steps 3 and 6: the root mean square error by the number of points, both axes logarithmic."""
    s = Svg(760, 300, 'l144-error')
    ns, data = [], {'random': [], 'scrambled Sobol': []}
    for line in (Path(__file__).resolve().parent / 'renders' / 'make.out').read_text().splitlines()[1:6]:   # make.out 2-6
        words = line.replace(',', '').split()                     # '16 points: random 0.1049 scrambled Sobol 0.0575; ...'
        ns.append(int(words[0]))
        data['random'].append(float(words[3]))
        data['scrambled Sobol'].append(float(words[6].rstrip(';')))
    assert ns == [16, 64, 256, 1024, 4096], ns
    x0, w, y0, h = 90, 560, 250, 210
    def X(n): return x0 + (math.log(n) - math.log(16)) / (math.log(4096) - math.log(16)) * w
    def Y(e): return y0 - (math.log(e) - math.log(0.0005)) / (math.log(0.2) - math.log(0.0005)) * h
    s.line(x0, y0, x0 + w, y0, col=SOFT)
    s.line(x0, y0, x0, y0 - h, col=SOFT)
    for n in ns:
        s.line(X(n), y0, X(n), y0 + 4, col=SOFT)
        s.text(X(n), y0 + 16, f'{n}', 10, SOFT, 'middle')
    for e in (0.001, 0.01, 0.1):
        s.line(x0 - 4, Y(e), x0, Y(e), col=SOFT)
        s.text(x0 - 8, Y(e) + 4, f'{e:g}', 10, SOFT, 'end')
    for name, col, col2 in (('random', RED, 'red'), ('scrambled Sobol', GREEN, 'green')):
        pts = [(X(n), Y(e)) for n, e in zip(ns, data[name])]
        d = 'M' + ' L'.join(f'{x:.1f},{y:.1f}' for x, y in pts)
        s.parts.append(f'<path d="{d}" fill="none" stroke="{col}" stroke-width="1.5"/>')   # each line in its label's colour
        for (x, y) in pts:
            s.rect(x - 4, y - 4, 8, 8, col2, 4)
    s.text(X(1024) - 10, Y(0.0131) - 14, 'random: half as far for four times the points', 11, RED)
    s.text(x0 + 10, 216, 'scrambled Sobol: about 2.8 times less', 11, GREEN)              # below the line, clear of it
    s.text(x0 + 10, 230, 'for four times the points', 11, GREEN)
    s.text(20, 18, 'the quarter disc\'s area, root mean square off pi / 4 over 4,096 pixels, by the points a pixel', 12, INK, bold=True)
    s.text(20, 290, 'Both axes are logarithmic: equal steps are equal ratios. At 4,096 points scrambled Sobol is 7 times closer.', 12, INK)
    return s.html()
