"""Fixit 33a's numbers: where the decal's bump lands, and the red there for the fixed, the broken and an unmirrored
shader.
Run on Windows 11 with the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, through the
course's shadertool.bat.  python3 measure.py COURSE > measure.out"""
import subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
C = Path(sys.argv[1]).resolve(); HERE = Path(__file__).resolve().parent
W = Path(tempfile.mkdtemp(prefix='f33a-'))
ENV = bat_env({'FRG_NO_RECORD': '1'})
def st(*args):
    return subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), *map(str, args)], cwd=W, capture_output=True,
                          text=True, encoding='utf-8', errors='replace', env=ENV)
def render(frag, name):
    out = W / f'{name}.png'
    r = st('--file', frag, '--headless', '--strict', '--size', 256, 256, '--geometry', 'plane',
           '--texture', HERE / 'decal.png', '--out', out)
    assert r.returncode == 0, r.stdout + r.stderr
    return Image.open(out).convert('RGB')
uvf = W / 'uv.frag'
uvf.write_text('#version 450\nlayout(location = 0) in vec2 v_uv;\nlayout(location = 0) out vec4 out_color;\nvoid main() { out_color = vec4(v_uv, 0.0, 1.0); }\n')
im = render(uvf, 'uv')
def find(u, v):
    best, at = 9.0, None
    for y in range(256):
        for x in range(256):
            r, g, b = im.getpixel((x, y))
            if b: continue
            d = abs(r / 255 - u) + abs(g / 255 - v)
            if d < best: best, at = d, (x, y)
    return at
P = [('left dome, its right', 0.42, 0.5), ('left dome, far side', 0.30, 0.38),
     ('right dome, its right', 0.82, 0.5), ('right dome, its left', 0.58, 0.5),
     ('right dome, far side', 0.70, 0.38), ('right dome, near side', 0.70, 0.62)]
where = {n: find(u, v) for n, u, v in P}
K = (('fixed', '../fixed/decal.frag'), ('broken', 'decal.broken.frag'), ('unmirrored', 'decal.unmirrored.frag'),
     ('hand flip', 'decal.handflip.frag'), ('tn flip', 'decal.tnflip.frag'))
shots = {k: render(HERE / f, k.replace(' ', '')) for k, f in K}
print('point                  plane uv      pixel       fixed rgb          red: ' + '  '.join(k for k, _ in K[1:]))
for n, u, v in P:
    x, y = where[n]
    print(f'{n:22s} ({u:.2f}, {v:.2f})  ({x:3d}, {y:3d})  {str(shots["fixed"].getpixel((x, y))):18s}' +
          ''.join(f'{shots[k].getpixel((x, y))[0]:{len(k) + 2}d}' for k, _ in K[1:]))

# A flip made by hand on the right half only, against the fixed shader: on this plate, and on Lesson 33's sphere.
def shot(frag, name, geometry):
    out = W / f'{name}.png'
    r = st('--file', frag, '--headless', '--strict', '--size', 256, 256, '--geometry', geometry,
           '--texture', HERE / 'decal.png', '--out', out)
    assert r.returncode == 0, r.stdout + r.stderr
    return Image.open(out).convert('RGB')
print('half flip (dP/du, dP/dv negated where v_uv.x > 0.5) against fixed: pixels off by over 6, and by at most')
for geometry in ('plane', 'sphere'):
    a, b = shot(HERE / '../fixed/decal.frag', 'f-' + geometry, geometry), shot(HERE / 'decal.halfflip.frag', 'h-' + geometry, geometry)
    d = [max(abs(p - q) for p, q in zip(a.getpixel((x, y)), b.getpixel((x, y)))) for y in range(256) for x in range(256)]
    print(f'  {geometry:6s} {sum(1 for v in d if v > 6):5d} pixels, by at most {max(d)}')
