"""Lesson 144, Step 5's case `v >>= 1`: band C's 16 scrambled points for pixels 0, 1 and 2, with dimension 1 a plain bit
reversal, computed with diagrams.py's own integer functions (the same as the shader's). Are x and y equal? How many
points does each cell of the 4 x 4 grid hold?    python3 bandc_v1.py > bandc_v1.out"""
import runpy
from pathlib import Path
ns = runpy.run_path(str(Path(__file__).resolve().parents[1] / 'diagrams.py'))
r, o, u, h = ns['_reverse'], ns['_owen'], ns['_unit'], ns['_pcg_hash']
for p in range(3):
    pts = [(u(o(r(i), h(2 * p + 1))), u(o(r(i), h(2 * p + 2)))) for i in range(16)]
    print(f'pixel {p}: x == y for {sum(x == y for x, y in pts)} of 16; 4 x 4 cells by points held {ns["_cells"](pts)}; first two {pts[:2]}')
