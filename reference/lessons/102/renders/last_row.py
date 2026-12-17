"""Lesson 102: does previous_frame.png tell the lesson's rule from one whose loops stop at 7 (the tile's last row and
column of pairs left out)? The tile's largest step, in luminance, both ways, over all 256 tiles.
    python last_row.py > last_row.out   (it reads previous_frame.png from beside it: not in your copy)"""
from pathlib import Path
from PIL import Image
im = Image.open(Path(__file__).resolve().parent / 'previous_frame.png').convert('RGB')
px = im.load()
def luma(x, y):
    r, g, b = px[x, y]
    return (0.2126 * r + 0.7152 * g + 0.0722 * b) / 255.0
def step(tx, ty, n):   # the loops run to n; each comparison stays inside the 8 x 8 tile
    s = 0.0
    for y in range(n):
        for x in range(n):
            p = (tx * 8 + x, ty * 8 + y)
            here = luma(*p)
            if x + 1 < 8: s = max(s, abs(luma(p[0] + 1, p[1]) - here))
            if y + 1 < 8: s = max(s, abs(luma(p[0], p[1] + 1) - here))
    return s
differ = sum(abs(step(tx, ty, 8) - step(tx, ty, 7)) > 1e-9 for tx in range(16) for ty in range(16))
print(f'tiles whose largest step differs, loops to 8 against loops to 7: {differ} of 256')
