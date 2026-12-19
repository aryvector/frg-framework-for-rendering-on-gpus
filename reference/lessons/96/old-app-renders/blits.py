"""Needs the maintainer's files: the reference app (reference/reference_apps/lesson96) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 96: the reference app against the same app with its blits filtered VK_FILTER_NEAREST, each run through
    RunApps; the pixels more than 8 apart in a channel; and the level each of those asks for, worked out as rates.py
    works out the rates, on the sixteen tiles and on the narrow one.
    python3 blits.py SCRATCH_COURSE COURSE > blits.out"""
import math, shutil, subprocess, sys
from pathlib import Path
from PIL import Image
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
SCRATCH = Path(sys.argv[1]); COURSE = Path(sys.argv[2]); APP = SCRATCH / 'apps' / 'lesson96'; REF = Path(f'{REF_DIR}/reference_apps/lesson96')
src = (Path(__file__).with_name('rates.py')).read_text()
exec(src.split('floor = larger = 0')[0])                                   # floor_at and uv, as rates.py has them
exec('def thin_uv' + src.split('def thin_uv')[1].split('levels, vertical')[0])   # and the narrow tile's thin_uv


def on_thin(p):
    return -0.015 <= p[0] < 0.015 and 0.45 <= p[1] < 0.85


def level(X, Y):
    """The level the pixel asks for, log2 of the larger rate in texels, or None off the tiles."""
    p = floor_at(X + 0.5, Y + 0.5)
    if p is None:
        return None
    if on_thin(p):
        f = lambda q: thin_uv(*q)
    elif -1.2 <= p[0] < 1.2 and 0.9 <= p[1] < 3.7:
        tile = (int((p[0] + 1.2) // 0.6), int((p[1] - 0.9) // 0.7))
        f = lambda q: uv(*q, tile)
    else:
        return None
    here = f(p)
    right, down = f(floor_at(X + 1.5, Y + 0.5)), f(floor_at(X + 0.5, Y + 1.5))
    rx = math.hypot(right[0] - here[0], right[1] - here[1]) * 64.0
    ry = math.hypot(down[0] - here[0], down[1] - here[1]) * 64.0
    return math.log2(max(rx, ry))


pics = {}
LIN = 'VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_LINEAR);'
for name, b in [('the reference app', None), ('the blits VK_FILTER_NEAREST', LIN.replace('LINEAR', 'NEAREST'))]:
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec', 'tiles.bin', 'checker.png'): shutil.copy(COURSE / 'apps' / 'lesson96' / g, APP / g)
    for g in ('main.cpp', 'vis.vert', 'vis.frag', 'fullscreen.vert', 'shader.frag'):
        t = (REF / g).read_text()
        if b and g == 'main.cpp':
            assert t.count(LIN) == 1
            t = t.replace(LIN, b)
        (APP / g).write_text(t)
    r = subprocess.run(['./RunApps.sh', '96'], cwd=SCRATCH, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    print(f'{name}: ' + '; '.join(l.strip() for l in r.stdout.splitlines() if 'passing' in l or 'All five' in l or 'pixel (' in l))
    pics[name] = Image.open(APP / 'build' / 'out.png').convert('RGB')
a, n = pics['the reference app'], pics['the blits VK_FILTER_NEAREST']
apart = [(x, y) for y in range(192) for x in range(256)
         if max(abs(i - j) for i, j in zip(a.getpixel((x, y)), n.getpixel((x, y)))) > 8]
most = max(max(abs(i - j) for i, j in zip(a.getpixel(p), n.getpixel(p))) for p in apart)
thin = [level(*p) for p in apart if on_thin(floor_at(p[0] + 0.5, p[1] + 0.5))]
rest = [level(*p) for p in apart if not on_thin(floor_at(p[0] + 0.5, p[1] + 0.5))]
print(f'pixels more than 8 apart in a channel: {len(apart)}, at most {most} apart')
print(f'on the sixteen tiles: {len(rest)}, asking for levels {min(rest):.2f} to {max(rest):.2f}; '
      f'at level 3 or finer: {sum(1 for l in rest if l <= 3.0)}')
print(f'on the narrow tile: {len(thin)}, asking for levels {min(thin):.2f} to {max(thin):.2f}')
print(f'the level the check at (137, 90) asks for: {level(137, 90):.2f}; the check at (127, 158): {level(127, 158):.2f}')
print(f'(127, 158): the reference {a.getpixel((127, 158))}, the nearest blits {n.getpixel((127, 158))}')
