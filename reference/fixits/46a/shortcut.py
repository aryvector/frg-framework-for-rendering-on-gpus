"""Fixit 46a's page, checked on Windows 11 (Vulkan SDK 1.4.357, lavapipe `llvmpipe (LLVM 21.1.7, 256 bits)`): the
fixed fade.frag, and the same with pow(light, vec3(1.0 / 2.2)) in place of Encode, each drawn 256 by 64 and run
through fixit.spec by the course's shadertool.bat; how far apart the two pictures are; and Hint 2's numbers, in numpy.
Not in your copy: it imports the maintainer's tools.
    python3 shortcut.py COURSE > shortcut.out"""
import re, subprocess, sys, tempfile
from pathlib import Path
import numpy as np
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
ENV = bat_env({'FRG_NO_RECORD': '1'})
C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent
W = Path(tempfile.mkdtemp(prefix='f46a-'))
SPEC = next(C.glob('originals/fixit/46a-*/fixit.spec'))
FIXED = (H / 'fixed' / 'fade.frag').read_text()
ENC = '    out_color = vec4(Encode(light), 1.0);'
assert FIXED.count(ENC) == 1
SHORT = FIXED.replace(ENC, '    out_color = vec4(pow(light, vec3(1.0 / 2.2)), 1.0);')
def st(*args):
    r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), *map(str, args)], cwd=W, capture_output=True, text=True,
                       encoding='utf-8', errors='replace', env=ENV)
    return r, r.stdout + r.stderr
pics = {}
for name, src in [('fixed', FIXED), ('the 2.2 shortcut', SHORT)]:
    f = W / (name.replace(' ', '_').replace('.', '_') + '.frag'); f.write_text(src)
    r, out = st('--file', f, '--headless', '--strict', '--size', 256, 64, '--out', f.with_suffix('.png'))
    assert r.returncode == 0, out
    pics[name] = np.asarray(Image.open(f.with_suffix('.png')).convert('RGB')).astype(int)
    r, out = st('--file', f, '--check', SPEC)
    count = next(l.strip() for l in out.splitlines() if 'passing' in l)
    errs = re.search(r'(\d+) validation error\(s\) were reported', out)
    print(f'{name:18s} fixit.spec: {count}  validation errors: {int(errs.group(1)) if errs else 0}'
          f'{"  (without the layer)" if "validation layers not installed" in out else ""}')
d = np.abs(pics['fixed'] - pics['the 2.2 shortcut'])
print(f'the shortcut against the fixed fade, all {d.shape[0] * d.shape[1]} pixels: at most {int(d.max())} of 255 apart')
def dec(e): e = np.asarray(e, float); return np.where(e <= 0.04045, e / 12.92, np.power((e + 0.055) / 1.055, 2.4))
mid = 0.5 * dec(0.55) + 0.5 * dec(0.45)
print(f"hint 2: the middle's green is light {float(mid):.3f}; written as a number it is stored {round(float(mid) * 255)}, "
      f'which is light {float(dec(round(float(mid) * 255) / 255)):.3f}')
print(f'hint 2: the green 0.55 is light {float(dec(0.55)):.3f}; the broken picture stores at pixel (2, 32) a green of '
      f'{round(float((1 - 2.5 / 256) * dec(0.55) + 2.5 / 256 * dec(0.45)) * 255)}')
print(f"the fade's darkest channel: the number 0.2, light {float(dec(0.2)):.3f}")
info = st('--info')[1].splitlines()
print('the GPU: ' + next(l.split(':', 1)[1].strip() for l in info if l.startswith('device ')))
(W / '.frg_check.png').unlink(missing_ok=True)
