"""Lesson 97: the captures of five changed apps against the reference apps' pictures (reference-a.png, reference-b.png,
the maintainer's files). Called by captures.sh with the folder that holds each run's capture."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image

here, work = Path(__file__).parent, Path(sys.argv[1])
def picture(path): return np.array(Image.open(path).convert('RGB')).astype(int)
ref = {'a': picture(here / 'reference-a.png'), 'b': picture(here / 'reference-b.png')}

def halves(p):   # the two columns' upper halves, pixel against pixel
    return int((np.abs(p[:256, :256] - p[:256, 256:]).max(axis=2) > 1).sum())
def track(p):    # pixels of the bars' track colour, 26 26 36
    return int((p == np.array([26, 26, 36])).all(axis=2).sum())

print(f'reference-a.png: pixels of the track\'s colour, 26 26 36: {track(ref["a"])};'
      f' pixels where the two upper halves are more than 1 level apart: {halves(ref["a"])}')
for name in sys.argv[2:]:
    p = picture(work / name / 'Output/RunApps/capture.png')
    apart = np.abs(p - ref[name[0]]).max(axis=2)
    print(f'{name} against reference-{name[0]}.png: pixels: {apart.size}; different in a channel: {int((apart > 0).sum())};'
          f' the largest difference: {int(apart.max())}')
    if name.startswith('a20'):
        print(f'{name}: pixels of the track\'s colour, 26 26 36: {track(p)};'
              f' pixels where the two upper halves are more than 1 level apart: {halves(p)}')
        for x, y in ((130, 50), (190, 488), (332, 488), (449, 183)):
            print(f'{name}: pixel ({x}, {y}): {" ".join(str(v) for v in p[y, x])}')
