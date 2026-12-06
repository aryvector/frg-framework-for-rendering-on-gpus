#!/usr/bin/env python3
"""Lesson 83: two captures compared pixel by pixel, and the census's three bars measured.
  compare.py diff REFERENCE.png OTHER.png   how many pixels differ, the largest difference of one channel, the first one
  compare.py bars CAPTURE.png               each bar's height in pixels (rows of the bar's colour up from row 399 at
                                            x = 432, 464, 496) and that height / 3, the count it shows
Used by compare.sh; needs Pillow."""
import sys
from PIL import Image

def diff(ref, other):
    a = Image.open(ref).convert("RGB"); b = Image.open(other).convert("RGB")
    assert a.size == b.size, (a.size, b.size)
    pa = a.load(); pb = b.load(); w, h = a.size
    n = 0; largest = 0; first = None
    for y in range(h):
        for x in range(w):
            if pa[x, y] != pb[x, y]:
                n += 1
                largest = max(largest, max(abs(p - q) for p, q in zip(pa[x, y], pb[x, y])))
                if first is None: first = (x, y, pa[x, y], pb[x, y])
    print(f"{n} of {w * h} pixels differ" + ("" if n == 0 else
          f"; largest difference of one channel {largest} of 255; first at ({first[0]}, {first[1]}): rgb{first[2]} in the reference, rgb{first[3]} here"))

def bars(png):
    p = Image.open(png).convert("RGB").load()
    for name, x, colour in (("cottages", 432, (217, 100, 74)), ("barns", 464, (181, 131, 90)), ("towers", 496, (143, 168, 200))):
        rows = 0
        while 399 - rows >= 0 and p[x, 399 - rows] == colour: rows += 1
        assert rows % 3 == 0, rows
        print(f"bar of {name}: {rows} rows of rgb{colour} at x = {x}, a count of {rows // 3}")

if sys.argv[1] == "diff": diff(sys.argv[2], sys.argv[3])
else: bars(sys.argv[2])
