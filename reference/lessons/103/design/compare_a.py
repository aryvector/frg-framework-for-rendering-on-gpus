"""Compares App A's capture with the model: every cell's colour from the model's counts (the emulation's test, in
float32) against the capture, at a pixel of the cell the wire overlay does not cover. Usage: compare_a.py capture.png"""
import sys
from PIL import Image
from geo import shader_overlaps, centre_in, classify
from wires_a import wires, strip_tris, counts

BG = (0.055, 0.063, 0.090); GRID = (0.120, 0.135, 0.180)
WIRES = [(0.95, 0.22, 0.25), (0.20, 0.85, 0.35), (0.25, 0.45, 1.00)]

def colour(n):
    c = list(BG)
    for w in range(3):
        if n[w] > 0:
            k = 0.30 + 0.175 * min(n[w], 4)
            c = [c[i] + WIRES[w][i] * k for i in range(3)]
    return tuple(round(min(v, 1.0) * 255) for v in c)

def covered_by_overlay(px, py, strips):
    x, y = (px + 0.5) / 8, (py + 0.5) / 8
    for s in strips:
        for t in strip_tris(s):
            if centre_in(t, x - 0.5, y - 0.5): return True
    return False

if __name__ == '__main__':
    img = Image.open(sys.argv[1]).convert('RGB')
    W = wires(); T = [strip_tris(p) for p in W]
    emu = counts(T, lambda t, x, y: shader_overlaps(*t, (x, y), (x + 1, y + 1)))
    bad = 0
    for cy in range(64):
        for cx in range(64):
            n = emu.get((cx, cy), [0, 0, 0])
            want = colour(n)
            for (dx, dy) in ((4, 4), (2, 2), (6, 6), (2, 6), (6, 2)):
                px, py = 8 * cx + dx, 8 * cy + dy
                if not covered_by_overlay(px, py, W): break
            got = img.getpixel((px, py))
            if max(abs(a - b) for a, b in zip(got, want)) > 1:
                bad += 1
                if bad < 10: print('cell', cx, cy, 'model', n, want, 'capture', got, 'at', px, py)
    print('cells differing:', bad)
