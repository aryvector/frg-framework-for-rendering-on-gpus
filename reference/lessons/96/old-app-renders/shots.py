"""Lesson 96: the reference app's resolve changed one way at a time, built once by RunApps on a scratch course and run directly
for each change; for each, the pixels more than 16 off the unchanged frame in a channel, and the colour at each pixel
expected.spec checks (the last three added on 11 November: the narrow tile, the blue cell, an id edge). Stage 3 stops texture(tex, uv) before RunApps looks at the picture: this is how its picture was seen.
    python3 shots.py SCRATCH_COURSE > shots.out"""
import shutil, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
S = Path(sys.argv[1]); APP = S / 'apps' / 'lesson96'; REF = Path(f'{REF_DIR}/reference_apps/lesson96')
G = '  o = textureGrad(tex, here, ddx, ddy);'
V = [('unchanged', G), ('texture(tex, here)', '  o = texture(tex, here);'), ('textureLod(tex, here, 0.0)', '  o = textureLod(tex, here, 0.0);'),
     ('the vertical rate left out', '  o = textureGrad(tex, here, ddx, vec2(0.0));'), ('the horizontal rate left out', '  o = textureGrad(tex, here, vec2(0.0), ddy);'),
     ('dFdx and dFdy of the coordinate', '  o = textureGrad(tex, here, dFdx(here), dFdy(here));')]
T = Path(tempfile.mkdtemp())
pictures = []
for name, line in V:
    assert (REF / 'shader.frag').read_text().count(G) == 1
    (APP / 'shader.frag').write_text((REF / 'shader.frag').read_text().replace(G, line))
    r = subprocess.run([str(APP / 'build' / 'app'), '--out', str(T / 'f.png')], capture_output=True, text=True)
    assert r.returncode == 0, name
    pictures.append((name, Image.open(T / 'f.png').convert('RGB')))
shutil.copy(REF / 'shader.frag', APP / 'shader.frag')
points = [(17, 143), (51, 115), (174, 129), (130, 143), (137, 90), (4, 4), (127, 158), (138, 143), (127, 92)]
base = pictures[0][1]
for name, im in pictures:
    off = sum(1 for y in range(192) for x in range(256)
              if max(abs(a - b) for a, b in zip(base.getpixel((x, y)), im.getpixel((x, y)))) > 16)
    print(f'{name}: {off} pixels more than 16 off the unchanged frame')
    print('  ' + '; '.join(f'({x}, {y}) {im.getpixel((x, y))[0]} {im.getpixel((x, y))[1]} {im.getpixel((x, y))[2]}' for x, y in points[:3]))
    print('  ' + '; '.join(f'({x}, {y}) {im.getpixel((x, y))[0]} {im.getpixel((x, y))[1]} {im.getpixel((x, y))[2]}' for x, y in points[3:6]))
    print('  ' + '; '.join(f'({x}, {y}) {im.getpixel((x, y))[0]} {im.getpixel((x, y))[1]} {im.getpixel((x, y))[2]}' for x, y in points[6:]))
