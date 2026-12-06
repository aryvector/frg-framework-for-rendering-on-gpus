"""The page's pictures of the spot scene: the answer and "no + 0.5 on the rings" drawn by shadertool in the spot cube
map, brightened eight times (the scene's brightest pixel is 25 of 255).
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`.
Not in your copy: it draws the answer, and imports the maintainer's tools.
    python3 pictures.py COURSE > pictures.out
Run after variants.py, which writes variants/answer.frag and variants/no_0_5_on_the_rings.frag."""
import subprocess, sys
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent; W = H.parent / 'variants'
cube = ','.join(str(C / 'shader-specs' / f'spot7deg_{f}.png') for f in ('px', 'nx', 'py', 'ny', 'pz', 'nz'))
for frag, name in (('answer.frag', '40-spot.png'), ('no_0_5_on_the_rings.frag', '40-spot-no-half.png')):
    raw = H / ('raw-' + name)
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(W / frag), '--geometry', 'sphere',
                        '--cubemap', cube, '--headless', '--strict', '--size', '256', '256', '--out', str(raw)],
                       capture_output=True, text=True, encoding='utf-8', errors='replace',
                       env=bat_env({'FRG_NO_RECORD': '1'}))
    out = r.stdout + r.stderr
    assert r.returncode == 0, out
    im = Image.open(raw).convert('RGB')
    print(name, 'brightest channel', max(im.getextrema()[c][1] for c in range(3)), '; --strict, exit 0; with the '
          'validation layer:', 'no' if 'validation layers not installed' in out else 'yes')
    im.point(lambda v: min(255, v * 8)).save(C / 'lessons' / 'images' / name)
