"""Lesson 44: the measured values Step 4, Step 7 and Step 10's worked answers quote that variants.out does not print,
read from the pictures variants.py rendered (turn/variants/*.png), and two worked numbers.
python3 pixels.py > pixels.out   (after variants.py; no GPU is used here)"""
import math
from pathlib import Path
import numpy as np
from PIL import Image
V = Path(__file__).resolve().parent / 'variants'
def img(name): return np.asarray(Image.open(V / f'{name}.png').convert('RGB')).astype(int)
def rgb(a, x, y): return 'rgb(' + ', '.join(str(int(v)) for v in a[y, x]) + ')'
def patch(a, x, y): return 'yes' if (a[y - 3:y + 4, x - 3:x + 4].reshape(-1, 3) == a[y, x]).all() else 'no'
ans = img('answer')
again = img('the_layer_premultiplied_again_when_put_over')
blend = img('alphablend_s_arithmetic_throughout_colours_not_premultiplied')
print('Q2 the answer, pixel (108, 121):', rgb(ans, 108, 121), ' 7 x 7 patch one colour:', patch(ans, 108, 121))
print('Q4 pixel (384, 51): the answer', rgb(ans, 384, 51), ' the layer premultiplied again', rgb(again, 384, 51),
      " AlphaBlend's arithmetic throughout", rgb(blend, 384, 51))
print("   the layer premultiplied again and AlphaBlend's arithmetic throughout, pixels that differ:", int((again != blend).any(axis=2).sum()))
print('Q5 the answer, left panel: pixels with blue 128 in row 89:', int((ans[89, :256, 2] == 128).sum()),
      ' in column 128:', int((ans[:, 128, 2] == 128).sum()))
print('the answer, left panel against right panel, pixels that differ:', int((ans[:, :256] != ans[:, 256:]).any(axis=2).sum()))
print("AlphaBlend's arithmetic throughout against the answer, pixels that differ: left panel",
      int((blend[:, :256] != ans[:, :256]).any(axis=2).sum()), ' right panel', int((blend[:, 256:] != ans[:, 256:]).any(axis=2).sum()))
# Step 4: the layer of green and blue as true straight over (with the division) would store it, out of 255
a = 0.5 + 0.5 * (1 - 0.5)
g = (0 * 0.5 + 1 * 0.5 * (1 - 0.5)) / a; b = (1 * 0.5 + 0 * 0.5 * (1 - 0.5)) / a
print(f'Step 4 the layer in true straight colour: (0.0, {g * 255:.1f}, {b * 255:.1f}) alpha {a:.2f}')
print(f'the squared distance against the radius 0.45: the disc reaches {math.sqrt(0.45):.4f};',
      f'(422, 115) is {math.hypot((422.5 / 256 % 1) * 2 - 1 + 0.3, 115.5 / 256 * 2 - 1 - 0.2):.4f} from the far centre')
