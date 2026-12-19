"""piccmp.py A.png B.png [C.png D.png ...] | piccmp.py DIR_A DIR_B | piccmp.py --selftest
Compares pictures pixel by pixel, every channel (alpha too), at the file's own depth. For each pair it prints
"identical", or how many pixels differ, the largest difference per channel and the box holding every differing pixel
(left, top, right, bottom; right and bottom exclusive, as Pillow's getbbox). Two folders: every picture (.png .bmp
.tga .jpg) under either, matched by relative path; one missing on a side is reported. Exit code 0 when every pair is
identical, 1 otherwise, 2 on a usage error.
Depth: 8-bit pictures, 16-bit grey (I;16 in any byte order: I;16B against I;16 compares values), 32-bit (I) and float
(F, compared as float64; NaN against NaN is equal, NaN against a number differs) at their own depth. A palette
picture (P, PA) is compared by its colours, as RGBA. Two 8-bit pictures of different modes are compared as RGBA; a
16-bit, 32-bit or float picture against another mode is a difference. A 16-bit colour PNG is NOT COMPARED, which makes
the exit code 1: Pillow 13 reads it as 8 bits a channel.
Why not ImageChops.difference(a, b).getbbox(): for RGBA, getbbox looks at alpha only (Pillow 13's default
alpha_only=True), so two pictures that differ only in colour give None, "no difference". --selftest shows it."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image

EXTS = {'.png', '.bmp', '.tga', '.jpg', '.jpeg'}


WIDE = {'I', 'I;16', 'I;16B', 'I;16L', 'I;16N', 'F'}   # more than 8 bits a channel: convert('RGBA') would clip them


class NotCompared(ValueError):
    """A picture this tool cannot read at its own depth."""


def open_pic(p):
    """p as a PIL image. A 16-bit colour PNG is refused: Pillow 13 reads it as 8 bits a channel (16-bit grey it keeps)."""
    if isinstance(p, Image.Image): return p
    with open(p, 'rb') as f: head = f.read(26)
    if head[:8] == b'\x89PNG\r\n\x1a\n' and head[12:16] == b'IHDR' and head[24] == 16 and head[25] != 0:
        raise NotCompared(f'{p}: a 16-bit colour PNG (colour type {head[25]}), which Pillow reads as 8 bits a channel')
    return Image.open(p)


def compare(a, b):
    """One line saying how picture a differs from picture b (paths or PIL images); (line, identical).
    Raises NotCompared for a picture it cannot read at its own depth."""
    ia, ib = open_pic(a), open_pic(b)
    if ia.size != ib.size:
        return f'sizes differ: {ia.size[0]}x{ia.size[1]} and {ib.size[0]}x{ib.size[1]}', False
    grey16 = lambda m: 'I;16' if m.startswith('I;16') else m   # I;16, I;16B, I;16L, I;16N: one kind, byte order aside
    if grey16(ia.mode) != grey16(ib.mode) and WIDE & {ia.mode, ib.mode}:
        return f'modes differ: {ia.mode} and {ib.mode} (a 16-bit, 32-bit or float picture is not converted)', False
    both16 = ia.mode != ib.mode and grey16(ia.mode) == grey16(ib.mode) == 'I;16'
    note = f' (modes {ia.mode} and {ib.mode}, both 16-bit grey)' if both16 else ''
    if not note and (ia.mode != ib.mode or ia.mode in ('P', 'PA')):   # a palette picture by its colours, not its indices
        note = f' (modes {ia.mode} and {ib.mode}, both compared as RGBA)'
        ia, ib = ia.convert('RGBA'), ib.convert('RGBA')
    x, y = np.asarray(ia), np.asarray(ib)
    t = np.float64 if x.dtype.kind == 'f' else np.int64    # a float picture's 0.5 and 0.75 are not both 0
    x, y = x.astype(t), y.astype(t)
    if x.ndim == 2: x, y = x[..., None], y[..., None]
    d = np.abs(x - y)                       # height x width x channels
    if t is np.float64: d[np.isnan(x) & np.isnan(y)] = 0    # NaN on both sides is the same value; NaN against a number is not
    mask = d.any(axis=2)
    n = int(mask.sum())
    if n == 0:
        return 'identical' + note, True
    rows, cols = np.nonzero(mask.any(axis=1))[0], np.nonzero(mask.any(axis=0))[0]
    box = (int(cols[0]), int(rows[0]), int(cols[-1]) + 1, int(rows[-1]) + 1)
    bands = ia.getbands()
    num = (lambda m: repr(float(m))) if t is np.float64 else (lambda m: str(int(m)))
    mx = ' '.join(f'{c}={num(m)}' for c, m in zip(bands, d.reshape(-1, d.shape[2]).max(axis=0)))
    return f'{n} of {mask.size} pixels differ; max difference {mx}; box {box}' + note, False


def pairs_of(args):
    """The pairs to compare: two folders matched by relative path, or the arguments two by two."""
    if len(args) == 2 and all(Path(p).is_dir() for p in args):
        da, db = map(Path, args)
        rel = lambda d: {p.relative_to(d).as_posix() for p in d.rglob('*') if p.suffix.lower() in EXTS}
        ra, rb = rel(da), rel(db)
        for r in sorted(ra | rb):
            yield r, (da / r if r in ra else None), (db / r if r in rb else None)
        return
    if len(args) < 2 or len(args) % 2:
        raise SystemExit(__doc__)
    for i in range(0, len(args), 2):
        yield f'{args[i]} {args[i + 1]}', Path(args[i]), Path(args[i + 1])


def main(args):
    same = differ = refused = 0
    for name, a, b in pairs_of(args):
        if a is None or b is None:
            line, ok = f'only in {"the second" if a is None else "the first"}', False
        else:
            try: line, ok = compare(a, b)
            except NotCompared as e:
                print(f'{name}: NOT COMPARED: {e}'); refused += 1; continue
        print(f'{name}: {line}')
        same += ok; differ += not ok
    print(f'== {same} identical, {differ} differ' + (f', {refused} NOT COMPARED' if refused else ''))
    return 0 if differ == refused == 0 else 1


def selftest():
    from PIL import ImageChops
    import contextlib, io, struct, tempfile, zlib
    a = Image.new('RGBA', (8, 6), (10, 20, 30, 255))
    b = a.copy(); b.putpixel((3, 2), (11, 20, 30, 255))          # colour only, alpha the same
    # the trap this tool exists for: Pillow's own bbox of the difference sees nothing
    assert ImageChops.difference(a, b).getbbox() is None, 'Pillow no longer misses a colour-only change'
    line, ok = compare(a, b)
    assert not ok and line.startswith('1 of 48 pixels differ') and 'R=1 G=0 B=0 A=0' in line and '(3, 2, 4, 3)' in line, line
    c = a.copy(); c.putpixel((0, 0), (10, 20, 30, 254)); c.putpixel((7, 5), (10, 20, 30, 250))   # alpha only
    line, ok = compare(a, c)
    assert not ok and line.startswith('2 of 48') and 'A=5' in line and '(0, 0, 8, 6)' in line, line
    assert compare(a, a.copy()) == ('identical', True)
    assert compare(a, Image.new('RGBA', (8, 5)))[0].startswith('sizes differ')
    line, ok = compare(a.convert('RGB'), a)                       # same colours, RGB against RGBA
    assert ok and 'modes RGB and RGBA' in line, line
    g16a = Image.new('I;16', (4, 4), 1000); g16b = Image.new('I;16', (4, 4), 1000); g16b.putpixel((1, 1), 1001)
    line, ok = compare(g16a, g16b)                                # 16-bit: a difference of 1 in 65535 still counts
    assert not ok and line.startswith('1 of 16'), line
    # a palette picture by its colours: same indices with other palettes differ, same colours at other indices do not
    pa = Image.new('P', (4, 4), 0); pa.putpalette([0, 0, 0] * 256)
    pb = Image.new('P', (4, 4), 0); pb.putpalette([255, 0, 0] + [0, 0, 0] * 255)
    pc = Image.new('P', (4, 4), 1); pc.putpalette([9, 9, 9, 255, 0, 0] + [0, 0, 0] * 254)
    line, ok = compare(pa, pb)
    assert not ok and line.startswith('16 of 16') and 'R=255 G=0 B=0 A=0' in line, line
    line, ok = compare(pb, pc)
    assert ok and line.startswith('identical'), line
    # a 16-bit, 32-bit or float picture against another mode: a difference, never clipped to 8 bits and found equal
    for w, o in ((g16a, Image.new('L', (4, 4), 255)), (g16a, Image.new('I', (4, 4), 1000)),
                 (Image.new('F', (4, 4), 300.0), Image.new('L', (4, 4), 255))):
        line, ok = compare(w, o)
        assert not ok and line.startswith(f'modes differ: {w.mode} and {o.mode}'), line
    line, ok = compare(Image.new('F', (2, 2), 0.5), Image.new('F', (2, 2), 0.75))   # floats as floats
    assert not ok and line.startswith('4 of 4') and 'F=0.25' in line, line
    fn = Image.fromarray(np.array([[np.nan, 1.0]], np.float32))                    # NaN at the same pixel: equal
    assert compare(fn, fn.copy()) == ('identical', True), compare(fn, fn.copy())
    line, ok = compare(fn, Image.fromarray(np.array([[1.0, 1.0]], np.float32)))    # NaN against a number: differs
    assert not ok and line.startswith('1 of 2'), line
    be = lambda v: Image.frombytes('I;16B', (4, 4), np.full((4, 4), v, '>u2').tobytes())   # 16-bit grey, big-endian
    line, ok = compare(g16a, be(1000))
    assert ok and line == 'identical (modes I;16 and I;16B, both 16-bit grey)', line
    line, ok = compare(g16a, be(1001))
    assert not ok and line.startswith('16 of 16') and 'I=1' in line, line

    def png16(path, arr):                                         # Pillow cannot write a 16-bit colour PNG
        h, w, _ = arr.shape
        raw = b''.join(b'\0' + arr[r].astype('>u2').tobytes() for r in range(h))
        chunk = lambda k, d: struct.pack('>I', len(d)) + k + d + struct.pack('>I', zlib.crc32(k + d))
        path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 16, 2, 0, 0, 0))
                         + chunk(b'IDAT', zlib.compress(raw)) + chunk(b'IEND', b''))
    with tempfile.TemporaryDirectory() as t:                      # 16 bits from files
        t = Path(t)
        c16 = np.full((3, 3, 3), 0x1200, np.uint16); png16(t / 'c16a.png', c16)
        c16[1, 1, 0] = 0x1201; png16(t / 'c16b.png', c16)       # the low byte only: 8 bits would see nothing
        assert Image.open(t / 'c16a.png').mode == 'RGB', 'Pillow now keeps 16-bit colour: compare it instead'
        try: compare(t / 'c16a.png', t / 'c16b.png'); raise AssertionError('a 16-bit colour PNG was compared')
        except NotCompared as e: assert '16-bit colour PNG' in str(e), e
        out = io.StringIO()
        with contextlib.redirect_stdout(out): code = main([str(t / 'c16a.png'), str(t / 'c16b.png')])
        assert code == 1 and 'NOT COMPARED' in out.getvalue(), (code, out.getvalue())
        g16a.save(t / 'g16a.png'); g16b.save(t / 'g16b.png')     # 16-bit grey: Pillow keeps it (I;16)
        line, ok = compare(t / 'g16a.png', t / 'g16b.png')
        assert not ok and line.startswith('1 of 16') and 'I=1' in line, line
    with tempfile.TemporaryDirectory() as t:                      # folders, through the files
        t = Path(t); (t / 'x' / 's').mkdir(parents=True); (t / 'y' / 's').mkdir(parents=True)
        a.save(t / 'x' / 's' / 'p.png'); b.save(t / 'y' / 's' / 'p.png'); a.save(t / 'x' / 'q.png'); a.save(t / 'y' / 'q.png')
        a.save(t / 'x' / 'only.png')
        res = {n: (a_ and b_ and compare(a_, b_)[1]) for n, a_, b_ in pairs_of([str(t / 'x'), str(t / 'y')])}
        assert res == {'only.png': None, 'q.png': True, 's/p.png': False}, res
    print('selftest ok')


if __name__ == '__main__':
    if sys.argv[1:] == ['--selftest']:
        selftest()
    else:
        sys.exit(main(sys.argv[1:]))
