"""The length of the map's normal as texture() returns it (decoded, before any normalize), on the plane and on the
low-poly sphere: length.frag draws it as a grey, 0.8 black to 1.0 white (one level is 0.0008), read back.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, through the
course's shadertool.bat.  python3 length.py COURSE > length.out"""
import subprocess, sys
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env

C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent
ENV = bat_env({'FRG_NO_RECORD': '1'})
RUNS = []   # True for a run that said it ran without the validation layer
for g in ('plane', 'sphere-low'):
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(H / 'length.frag'), '--geometry', g,
                        '--texture', 'shader-specs/normalmap.png', '--headless', '--strict', '--size', '256', '256',
                        '--out', str(H / f'length-{g}.png')], cwd=C, capture_output=True, text=True, encoding='utf-8',
                       errors='replace', env=ENV)
    assert r.returncode == 0, r.stdout + r.stderr
    RUNS.append('validation layers not installed' in r.stdout + r.stderr)
for g in ('plane', 'sphere-low'):
    im = Image.open(H / f'length-{g}.png').convert('RGB')
    on = [(x, y) for y in range(256) for x in range(256) if im.getpixel((x, y))[0] > 0]
    m = min(on, key=lambda p: im.getpixel(p)[0])
    L = lambda p: 0.8 + im.getpixel(p)[0] / 255 / 5
    print(f'{g:10s} shortest {L(m):.3f} at {m}; below 0.99 at {sum(1 for p in on if L(p) < 0.99)} of {len(on)} pixels'
          + (f'; at (152, 113): {L((152, 113)):.3f}' if g == 'sphere-low' else ''))
print(f'== shadertool runs: {len(RUNS)}, all --strict and exit 0, of which it ran without the validation layer: {sum(RUNS)}')
