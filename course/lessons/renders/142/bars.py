# Reads reference-b.png, the maintainer's, which holds lines of the lesson's answer and is not in your copy: this script does not run as it is. What it printed is bars.out, beside it.
"""Lesson 142, App B's capture read pixel by pixel. For each band: how many of its 16384 standard-error pixels (rows 128
to 255) are stored as white, the byte 255 in every channel; and its bar on row 288: how many pixels are lit, from
which x of the band to which, and their colour
    python bars.py <your course folder>/lessons/images/142b-step-19.png <your course folder>/lessons/images/142-reference-b.png > bars.out
The two pictures are RunApps' captures of the finished App B, from two runs: Step 19's, and the one in Step 5. Their
bars are those two runs' times on this machine: Windows 11 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`."""
import os
import sys
from PIL import Image

DARK = (20, 20, 20)   # (0.08, 0.08, 0.08) as stored
for path in sys.argv[1:]:
    im = Image.open(path).convert('RGB')
    print(f'{os.path.basename(path)}: {im.size[0]} x {im.size[1]}')
    for band in range(4):
        xs = range(band * 128, band * 128 + 128)
        white = sum(im.getpixel((x, y)) == (255, 255, 255) for y in range(128, 256) for x in xs)
        lit = [x - band * 128 for x in xs if im.getpixel((x, 288)) != DARK]
        assert lit == list(range(lit[0], lit[-1] + 1)), 'the bar is not one run of pixels'
        colours = {im.getpixel((band * 128 + x, 288)) for x in lit}
        assert len(colours) == 1, 'the bar is not one colour'
        print(f'    band {"ABCD"[band]}: {white} of 16384 standard errors white; bar {len(lit)} pixels, '
              f'x = {lit[0]} to {lit[-1]}, rgb{colours.pop()}')
