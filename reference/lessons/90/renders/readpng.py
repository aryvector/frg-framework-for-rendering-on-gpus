"""readpng.py: an 8-bit RGB or RGBA PNG's pixels, with nothing but Python's own library.
load(path) returns (width, height, rows), rows[y][x] = (r, g, b)."""
import struct, zlib


def load(path):
    d = open(path, 'rb').read()
    assert d[:8] == b'\x89PNG\r\n\x1a\n', 'not a PNG'
    p, idat = 8, b''
    while p < len(d):
        n, kind = struct.unpack('>I4s', d[p:p + 8]); body = d[p + 8:p + 8 + n]; p += 12 + n
        if kind == b'IHDR':
            w, h, bits, colour = struct.unpack('>IIBB', body[:10])
            assert bits == 8 and colour in (2, 6), '8-bit RGB or RGBA only'
        if kind == b'IDAT': idat += body
    bpp = 3 if colour == 2 else 4
    raw, stride, rows, prev, q = zlib.decompress(idat), w * bpp, [], bytearray(w * bpp), 0
    for _ in range(h):
        f = raw[q]; line = bytearray(raw[q + 1:q + 1 + stride]); q += 1 + stride
        for i in range(stride):
            a = line[i - bpp] if i >= bpp else 0; b = prev[i]; c = prev[i - bpp] if i >= bpp else 0
            if f == 1: line[i] = (line[i] + a) & 255
            elif f == 2: line[i] = (line[i] + b) & 255
            elif f == 3: line[i] = (line[i] + (a + b) // 2) & 255
            elif f == 4:
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                line[i] = (line[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append([tuple(line[x * bpp:x * bpp + 3]) for x in range(w)]); prev = line
    return w, h, rows
