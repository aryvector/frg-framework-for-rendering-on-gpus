# In captures of App A: the cells not dark (fill not the background; where a wire's line covers most of a dark cell, the
# fill is the line's colour there, rgb(146, 143, 133), counted apart), and, by the colour of the cell under them, the inner
# pixels a wire's line changed (pixels that are not their cell's fill, the commonest colour of its inner 7 x 7).
# In captures of App B: the cells of each map that are lit.
# python3 wirepixels.py a reference-a.png captures/a18-cells-culled.png captures/a19-wires-culled.png \
#     b reference-b.png captures/b12-origin-left-out.png captures/b13-right-map-at-0.png > wirepixels.out
import sys
from collections import Counter
from PIL import Image
BG = (14, 16, 23)
app = None
for arg in sys.argv[1:]:
    if arg in ('a', 'b'): app = arg; continue
    px = Image.open(arg).convert('RGB').load()
    def cell(x0, y0):
        c = Counter(px[x0 + i, y0 + j] for i in range(1, 8) for j in range(1, 8))
        fill = c.most_common(1)[0][0]
        return fill, 49 - c[fill]
    name = arg.split('/')[-1]
    if app == 'a':
        lit = 0; wire = 0; over = Counter()
        for cy in range(64):
            for cx in range(64):
                fill, other = cell(8 * cx, 8 * cy)
                if fill != BG: lit += 1
                if fill == (146, 143, 133): wire += 1
                r, g, b = fill
                kind = 'dark' if fill == BG else 'red' if r > g + 30 and r > b + 30 else 'green' if g > r + 30 and g > b + 30 \
                    else 'blue' if b > r + 30 and b > g + 30 else 'mixed'
                over[kind] += other
        print(f'{name}: {lit} cells not dark, {wire} of them the colour of the line over a dark cell; line pixels over cells red {over["red"]}, green {over["green"]}, blue {over["blue"]}, '
              f'mixed {over["mixed"]}, dark {over["dark"]}')
    else:
        empty = cell(0, 128)[0]   # the left map's cell (0, 0), outside the fan: a map's colour for no count
        EDGE = (5, 8, 13)         # the edges' colour: the fill where the lines cover most of a cell, at the hub
        fills = [[cell(256 * m + 8 * cx, 128 + 8 * cy)[0] for cy in range(32) for cx in range(32)] for m in (0, 1)]
        print(f'{name}: ' + ', '.join(f'{side} map {sum(f not in (empty, EDGE) for f in fs)} cells with a count, '
                                       f'{fs.count(EDGE)} the edges\' colour' for side, fs in zip(('left', 'right'), fills)))
