"""Lesson 38, Step 11's answer: "F0 plus the whole fifth power" against the answer in 18 scenes (the plane and the
sphere, lit from many places): the most one channel is off, and the largest mean shift of a 6, 10 or 16 pixel box.
Not in your copy: it reads the answer, and imports the maintainer's tools.
    python3 s38.py COURSE > s38.out"""
import hashlib
import numpy as np
import h
from h import render, sub, uniform_filter, report, W
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
ref = open(f'{REF_DIR}/lessons/38/shaders/step-11.frag').read()
FL = '    float F = kF0 + (1.0 - kF0) * pow(1.0 - max(dot(H, V), 0.0), 5.0);'
mis = sub(ref, [(FL, '    float F = kF0 + pow(1.0 - max(dot(H, V), 0.0), 5.0);')])
scenes = []
for z in (-3, -6, -12, -30):
    for y in (0.3, 1, 2):
        scenes.append(('plane', (0, y, z)))
for L in ((0, 1, -4), (0, 0.5, -6), (0, 3, -4), (2, 1, -4), (0, 0, -5), (0, -0.5, -5)):
    scenes.append(('sphere', L))
for g, L in scenes:
    a = render(ref, geometry=g, light=L); b = render(mis, geometry=g, light=L)
    d = (b - a).astype(float)
    mx = np.abs(d).max()
    best = 0
    for k in (6, 10, 16):
        m = uniform_filter(d.mean(-1), k)  # mean over channels, box mean
        best = max(best, np.abs(m).max())
    print(f'{g:7s} light {L}: most off one channel {mx:.0f}; best box mean shift {best:.2f} levels', flush=True)
report(h.C, W / f's_{hashlib.md5(ref.encode()).hexdigest()[:12]}.frag', W)
