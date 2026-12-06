"""s38.py's helpers: render a shader with the course's shadertool.bat (--strict, through ../stwin.py) and read it back;
replace lines in a shader; a box mean (scipy's uniform_filter, mode 'reflect', written in numpy: no scipy here).
    python3 h.py   (runs the box mean's self-check)"""
import hashlib, sys
from pathlib import Path
import numpy as np
from PIL import Image
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from stwin import st, report  # noqa: F401  (report is s38.py's)
W = Path(__file__).resolve().parent
C = Path(sys.argv[1]) if len(sys.argv) > 1 else None


def render(src, geometry='plane', light=None, time=0.0, size=(256, 256), extra=()):
    key = hashlib.md5((src + repr((geometry, light, time, size, extra))).encode()).hexdigest()[:16]
    png = W / f'r_{key}.png'
    f = W / f's_{hashlib.md5(src.encode()).hexdigest()[:12]}.frag'; f.write_text(src)
    args = ['--file', f, '--headless', '--strict', '--out', png, '--geometry', geometry, '--time', time,
            '--size', size[0], size[1], *extra]
    if light: args += ['--light', *light]
    png.unlink(missing_ok=True)
    r = st(C, *args, cwd=W, kind='renders with --strict')
    if r.returncode != 0 or not png.exists(): print(r.stdout, r.stderr); raise SystemExit(1)
    return np.asarray(Image.open(png).convert('RGB')).astype(int)


def sub(src, pairs):
    for a, b in pairs:
        assert src.count(a) == 1, a
        src = src.replace(a, b)
    return src


def uniform_filter(d, k):
    """The mean of each k x k box, the box at i covering i - k // 2 to i - k // 2 + k - 1 on each axis, the image
    mirrored past its edges (d c b a | a b c d): what scipy.ndimage.uniform_filter(d, k) returns."""
    for axis in (0, 1):
        p = np.pad(d, [(k, k) if a == axis else (0, 0) for a in (0, 1)], mode='symmetric')
        c = np.cumsum(np.insert(p, 0, 0, axis=axis), axis=axis)
        lo = np.arange(d.shape[axis]) + k - k // 2
        d = (np.take(c, lo + k, axis=axis) - np.take(c, lo, axis=axis)) / k
    return d


if __name__ == '__main__':   # self-check against a direct mean, at two corners and in the middle
    rng = np.random.default_rng(1); a = rng.random((9, 11))
    for k in (4, 5):
        m = uniform_filter(a, k)
        ref = np.pad(a, k, mode='symmetric')
        for y, x in ((0, 0), (4, 5), (8, 10)):
            want = ref[y + k - k // 2:y + 2 * k - k // 2, x + k - k // 2:x + 2 * k - k // 2].mean()
            assert abs(m[y, x] - want) < 1e-12, (k, y, x, m[y, x], want)
    print('uniform_filter ok')
