"""map_a.py CAPTURE [--cells]: App A's map, read from a capture: how many cells are lit in each row (a row is one task
workgroup's 32 meshlets), and with --cells each row's cells, # lit and . not, then the colours its lit cells have (each cell's middle pixel)."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
import readpng

w, h, rows = readpng.load(sys.argv[1])
BACKGROUND = (14, 17, 24)
counts, lines, colours = [], [], []
for r in range(7):
    line = ''.join('.' if rows[12 + 6 * r + 2][12 + 6 * c + 2] == BACKGROUND else '#' for c in range(32))
    counts.append(line.count('#')); lines.append(line)
    colours.append(sorted({tuple(rows[12 + 6 * r + 2][12 + 6 * c + 2][:3]) for c in range(32) if line[c] == '#'}))
print('cells lit, by task workgroup: ' + ' '.join(str(c) for c in counts) + f': {sum(counts)} in all')
if '--cells' in sys.argv:
    for r, line in enumerate(lines):
        print(f'  workgroup {r}: {line}' + ''.join(f' rgb({c[0]}, {c[1]}, {c[2]})' for c in colours[r]))
