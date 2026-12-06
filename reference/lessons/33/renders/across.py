"""Lesson 33, Step 10: does one pixel across the screen change v as well as u on the plane? At time 0, as the checks
draw it, and at time 1, with the camera turned by 0.4. across.frag draws, at each pixel, what one pixel across changes.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`; shadertool
runs through the course's shadertool.bat, as a learner runs it, from a temporary folder.
Not in your copy: it imports the maintainer's tools.
    python3 across.py COURSE > across.out"""
import shutil, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env

C = Path(sys.argv[1]).resolve()
H = Path(__file__).resolve().parent
W = Path(tempfile.mkdtemp(prefix='a33-'))
ENV = bat_env({'FRG_NO_RECORD': '1'})   # no learner progress is written
RUNS = []   # True for a run that said it ran without the validation layer
for t in (0, 1):
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(H / 'across.frag'), '--geometry', 'plane',
                        '--headless', '--strict', '--size', '256', '256', '--time', str(t), '--out', str(W / f't{t}.png')],
                       cwd=W, capture_output=True, text=True, encoding='utf-8', errors='replace', env=ENV)
    assert r.returncode == 0, r.stdout + r.stderr
    RUNS.append('validation layers not installed' in r.stdout + r.stderr)
print('== the plane, 256 x 256: what one pixel across changes (across.frag: v times 100, z times 25, u times 50; one '
      'level is 1 / 255 of that)')
for t in (0, 1):
    im = Image.open(W / f't{t}.png').convert('RGB')
    px = [p for p in (im.getpixel((x, y)) for y in range(256) for x in range(256)) if p[2] > 0]
    print(f'  time {t}: {len(px)} pixels; u by {min(p[2] for p in px) / 255 / 50:.4f} to {max(p[2] for p in px) / 255 / 50:.4f}; '
          f'v by at most {max(p[0] for p in px) / 255 / 100:.4f}; the point\'s z by at most {max(p[1] for p in px) / 255 / 25:.4f}')
print(f'== shadertool runs: {len(RUNS)}, all --strict and exit 0, of which it ran without the validation layer: {sum(RUNS)}')
shutil.rmtree(W)
