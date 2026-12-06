"""Helpers for p39b.py: shadertool renders, cached by source and options in a temporary folder, and the three image
filters it needs (numpy versions of scipy.ndimage's minimum_filter, maximum_filter and uniform_filter, with their
defaults: mode 'reflect', the window of size k covering i - k // 2 to i + (k - 1) // 2).
Every render is drawn with --strict. The sample is moved by part of a pixel to first order: each of v_normal and
v_world is replaced by itself plus dFdxFine of it times dx plus dFdyFine of it times dy.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, through the course's shadertool.bat (COURSE is the
first argument of p39b.py). Not in your copy: it imports the maintainer's tools."""
import hashlib, re, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
from PIL import Image
from numpy.lib.stride_tricks import sliding_window_view
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})   # no learner progress is written
C = Path(sys.argv[1]).resolve(); W = Path(tempfile.mkdtemp(prefix='p39b-'))
RUNS = {'strict': 0, 'moved': 0, 'nolayer': 0}
def render(src, geometry='plane', light=None, time=0.0, size=(256,256), extra=()):
    key = hashlib.md5((src+repr((geometry,light,time,size,extra))).encode()).hexdigest()[:16]
    png = W / f'r_{key}.png'
    if not png.exists():
        f = W / f's_{hashlib.md5(src.encode()).hexdigest()[:12]}.frag'; f.write_text(src)
        cmd = ['cmd', '/c', str(C/'shadertool.bat'), '--file', str(f), '--headless', '--out', str(png), '--geometry', geometry,
               '--time', str(time), '--size', str(size[0]), str(size[1]), '--strict'] + list(extra)
        if light: cmd += ['--light'] + [str(x) for x in light]
        r = subprocess.run(cmd, cwd=W, capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
        out = r.stdout + r.stderr
        RUNS['strict'] += 1
        RUNS['moved'] += 'dFdxFine(' in src
        RUNS['nolayer'] += 'validation layers not installed' in out
        if not png.exists() or r.returncode: print(out); raise SystemExit(1)
    return np.asarray(Image.open(png).convert('RGB')).astype(int)
def sub(src, pairs):
    for a,b in pairs:
        assert src.count(a)==1, a
        src = src.replace(a,b)
    return src
def _windows(a, k):
    lo, hi = k // 2, (k - 1) // 2
    return sliding_window_view(np.pad(a, ((lo, hi), (lo, hi)), mode='symmetric'), (k, k))
def minimum_filter(a, k): return _windows(a, k).min(axis=(-2, -1))
def maximum_filter(a, k): return _windows(a, k).max(axis=(-2, -1))
def uniform_filter(a, k): return _windows(np.asarray(a, float), k).mean(axis=(-2, -1))
def offset_src(src, dx, dy, names=('v_normal','v_world')):
    head, b = src.split('void main()',1)
    for n in names:
        b = re.sub(r'\b'+n+r'\b', f'({n} + dFdxFine({n}) * {dx} + dFdyFine({n}) * {dy})', b)
    return head+'void main()'+b
def perturbed(src, geometry, light, extra=()):
    """the answer as other GPUs might draw it: sample shifted by up to 1/4 px"""
    outs = [render(src, geometry=geometry, light=light, extra=extra)]
    for dx, dy in ((0.25,0.25),(-0.25,0.25),(0.25,-0.25),(-0.25,-0.25),(0.0625,0.0625),(-0.0625,-0.0625)):
        outs.append(render(offset_src(src,dx,dy), geometry=geometry, light=light, extra=extra))
    return outs
