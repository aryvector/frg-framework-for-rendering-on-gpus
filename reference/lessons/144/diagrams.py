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


def dim1():
    """Step 9: SobolDimension1's loop, and index 6 through it."""
    s = Svg(760, 330, 'l144-dim1')
    s.box(10, 20, 170, 50, ['start', 'result 0, v one half'], 'grey', 12, bold_first=True)
    s.arrow(180, 45, 208, 45)
    s.box(210, 20, 170, 50, ['is i 0 yet?', 'no set bits left'], 'amber', 12, bold_first=True)
    s.arrow(380, 45, 588, 45)
    s.text(484, 38, 'yes', 11, SOFT, 'middle')
    s.box(590, 20, 160, 50, ['done', 'return the result'], 'green', 12, bold_first=True)
    s.arrow(295, 70, 295, 106)
    s.text(303, 92, 'no', 11, SOFT)
    s.box(130, 108, 330, 50, ["i's lowest bit set?", 'then XOR v into the result'], 'blue', 12, bold_first=True)
    s.arrow(460, 133, 488, 133)
    s.box(490, 108, 260, 50, ['always, set or not', 'i shifted right, the next v made'], 'purple', 12, bold_first=True)
    s.path('M620,108 C620,84 400,84 382,62')
    s.text(10, 186, 'Index 6 is binary 110: three rounds, lowest bit first. Fractions in binary.', 12, INK, bold=True)
    rounds = [('bit 0 of 6: 0', 'result stays 0', 'v: 0.1 to 0.11'),
              ('bit 1: 1', 'result 0 XOR 0.11 = 0.11', 'v: 0.11 to 0.101'),
              ('bit 2: 1', 'result 0.11 XOR 0.101 = 0.011', 'v: 0.101 to 0.1111')]
    for k, lines in enumerate(rounds):
        x = 10 + k * 190
        s.box(x, 198, 180, 70, list(lines), 'green', 11, bold_first=True)
        s.arrow(x + 180, 233, x + 188, 233)
    s.box(580, 198, 170, 70, ['i is 0: done', '0.011 in binary,', '3/8'], 'grey', 11, bold_first=True)
    s.text(10, 296, 'v changes at every bit, set or not. The check at the top ends the loop only because i is shifted', 12, INK)
    s.text(10, 316, 'every time round: without that shift, i is never 0, and the loop never ends.', 12, INK)
    return s.html()


def stratified():
    """Step 11: how IsStratified decides."""
    s = flow('l144-stratified', [
        ('start', ['IsStratified(points)']),
        ('if', ['no points, or not a power of two?', 'n is 0, or n & (n - 1) is not 0'], ['false'], 'red', 'exit'),
        ('do', ['k: n is 2^k; the grids, for a from 0 to k:', '2^a columns by 2^(k - a) rows'], 'blue'),
        ('do', ["the next grid: each point's cell, its column", 'and its row, into a set that keeps each once'], 'blue'),
        ('if', ['fewer cells than points?', 'two points shared a cell'], ['false'], 'red', 'exit'),
        ('if', ['a grid left?', 'a not yet past k'], ['on to the next grid'], 'amber', 'exit'),
        ('end', ['every grid passed: true']),
    ], main_w=430, side_w=260,
        note='16 points: five grids, 1 x 16 up to 16 x 1. A regular 4 x 4 of points passes the 4 x 4 grid, fails the 16 x 1.')
    # The loop: from the side box of "a grid left?" back into "the next grid", from above.
    lh, gap, y = 18, 34, 14
    tops = []
    for lines in (1, 2, 2, 2, 2, 2, 1):
        tops.append((y, 16 + lh * lines)); y += 16 + lh * lines + gap
    gy, gh = tops[5]
    ny, nh = tops[3]
    x1, side_w, sh_ = 760 - 260 - 10, 260, 16 + lh * 1
    sy = gy + gh / 2 - sh_ / 2
    jx = 20 + 430 - 30
    s.path(f'M{x1 + side_w / 2},{sy} L{x1 + side_w / 2},{ny - gap / 2} L{jx},{ny - gap / 2} L{jx},{ny - 2}')
    return s.html()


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
    """Steps 4 and 10: the scramble, bit by bit: reverse, permute with even constants, reverse back."""
    s = Svg(760, 240, 'l144-scramble')
    s.box(10, 20, 150, 56, ['the fraction', 'top bit first'], 'grey', 12, bold_first=True)
    s.arrow(160, 48, 186, 48)
    s.box(188, 20, 150, 56, ['ReverseBits', 'top bit now bit 0'], 'blue', 12, bold_first=True)
    s.arrow(338, 48, 364, 48)
    s.box(366, 20, 200, 56, ['the seed added, then', 'four mixes by even numbers'], 'amber', 12, bold_first=True)
    s.arrow(566, 48, 592, 48)
    s.box(594, 20, 156, 56, ['ReverseBits', 'back again'], 'blue', 12, bold_first=True)
    s.text(10, 110, 'Adding and multiplying carry only upwards, towards higher bits, and an even constant puts nothing of a bit', 12, INK)
    s.text(10, 130, 'into that bit: whether a bit of the permuted value flips depends only on the seed and the bits below it.', 12, INK)
    s.text(10, 150, 'Reversed, below is above: whether a bit of the fraction flips depends only on the fraction\'s bits above it.', 12, INK)
    s.text(10, 180, 'Two points in the same half, quarter or eighth agree in their top bits, so they are moved alike: they land', 12, INK)
    s.text(10, 200, 'in one half, quarter or eighth again. Two points in different strata differ in a top bit, and still do after.', 12, INK)
    s.text(10, 220, 'So every stratum keeps one point: the set stays stratified, and each seed gives a new one.', 12, INK)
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
