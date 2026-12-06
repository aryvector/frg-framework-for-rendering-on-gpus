#!/usr/bin/env python3
"""png_pixels.py FILE x,y [x,y ...]: prints each pixel's RGBA of an 8-bit RGBA PNG (any filter, any zlib level)."""
import struct, sys, zlib
def read(path):
    d = open(path, 'rb').read(); assert d[:8] == b'\x89PNG\r\n\x1a\n'; i = 8; idat = b''
    while i < len(d):
        n, kind = struct.unpack('>I4s', d[i:i + 8]); body = d[i + 8:i + 8 + n]; i += 12 + n
        if kind == b'IHDR': w, h, depth, ctype = struct.unpack('>IIBB', body[:10]); assert depth == 8 and ctype == 6
        elif kind == b'IDAT': idat += body
    raw = zlib.decompress(idat); stride = w * 4; rows = []; prev = bytearray(stride); p = 0
    for _ in range(h):
        f = raw[p]; line = bytearray(raw[p + 1:p + 1 + stride]); p += 1 + stride
        for x in range(stride):
            a = line[x - 4] if x >= 4 else 0; b = prev[x]; c = prev[x - 4] if x >= 4 else 0
            if f == 1: line[x] = (line[x] + a) & 255
            elif f == 2: line[x] = (line[x] + b) & 255
            elif f == 3: line[x] = (line[x] + (a + b) // 2) & 255
            elif f == 4:
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append(line); prev = line
    return w, h, rows
if __name__ == '__main__':
    w, h, rows = read(sys.argv[1]); print(f'{w} x {h}')
    for xy in sys.argv[2:]:
        x, y = map(int, xy.split(',')); print(f'({x},{y}) = {tuple(rows[y][4 * x:4 * x + 4])}')
