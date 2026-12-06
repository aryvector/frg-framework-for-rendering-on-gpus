"""Lesson 02's Your turn: each variant is one mistake made in the solution, fade.frag, run against the fade's checks
(shader-specs/lesson02-fade.spec). The page names each one and what the checks say about it.
python3 variants.py COURSE > variants.out

The machine: Windows 11, Mesa 25.2.8's lavapipe, llvmpipe (LLVM 21.1.7, 256 bits). shadertool.bat runs as the learner
runs it, through cmd, with Git's Unix tools off PATH (wintools.bat_env).

Each run happens in a fresh folder of its own, so the .frg_check.png that --check writes cannot be overwritten by
another run in the course folder at the same time; FRG_NO_RECORD keeps the runs out of the course's progress files."""
import os, re, subprocess, sys, tempfile, warnings
warnings.simplefilter('ignore', DeprecationWarning)   # Pillow's getdata, still right in 12.3
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')
from wintools import bat_env
C = Path(sys.argv[1]).resolve(); H = Path(__file__).resolve().parent
SPEC = C / 'shader-specs' / 'lesson02-fade.spec'
REF = (H / 'fade.frag').read_text()
V = [
    ('the bytes as they are', '    vec3 orange = vec3(255.0, 128.0, 0.0) / 255.0;', '    vec3 orange = vec3(255.0, 128.0, 0.0);'),
    ('Step 3s 800', 'gl_FragCoord.x / 256.0;', 'gl_FragCoord.x / 800.0;'),
    ('green worked out in integers', '    vec3 orange = vec3(255.0, 128.0, 0.0) / 255.0;', '    vec3 orange = vec3(1.0, 128 / 255, 0.0);'),
    ('down, not across', 'gl_FragCoord.x / 256.0;', 'gl_FragCoord.y / 256.0;'),
    ('not scaled at all', '    out_color = vec4(orange * t, 1.0);', '    out_color = vec4(orange, 1.0);'),
    ('alpha faded too', '    out_color = vec4(orange * t, 1.0);', '    out_color = vec4(orange, 1.0) * t;'),
    ('an if that keeps t at most 1', '    vec3 orange =', '    if (t > 1.0) t = 1.0;\n    vec3 orange ='),
    ('too small a width: 128', 'gl_FragCoord.x / 256.0;', 'gl_FragCoord.x / 128.0;'),
    ('divided by 255, not 256', 'gl_FragCoord.x / 256.0;', 'gl_FragCoord.x / 255.0;'),
    ('not a mistake: the bytes as ints', '    vec3 orange = vec3(255.0, 128.0, 0.0) / 255.0;', '    vec3 orange = vec3(255, 128, 0) / 255;'),
]
PIX = [(0, 128), (128, 128), (255, 128), (64, 32), (64, 224)]
ENV = bat_env({'FRG_NO_RECORD': '1'})
REFPIC = [None]   # the solution's picture, the first one run
def run(src, tag):
    f = H / 'variants' / (re.sub(r'[^a-z0-9]+', '_', tag.lower()).strip('_') + '.frag')
    f.write_text(src)
    with tempfile.TemporaryDirectory() as d:
        png = Path(d) / 'out.png'
        subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--headless', '--size', '256', '256', '--out', str(png)],
                       cwd=d, capture_output=True, text=True, env=ENV)
        im = Image.open(png).convert('RGBA'); px = im.load()
        data = list(im.getdata())
        if REFPIC[0] is None: REFPIC[0] = data
        yellow = sum(1 for q in data if q[:3] == (255, 255, 0))
        diff = [max(abs(a - b) for a, b in zip(q[:3], r[:3])) for q, r in zip(data, REFPIC[0])]
        whole = f'rgb differing from the solution: {sum(1 for x in diff if x)} pixels, by at most {max(diff)}; yellow pixels {yellow}'
        r = subprocess.run(['cmd', '/c', str(C / 'shadertool.bat'), '--file', str(f), '--check', str(SPEC)],
                           cwd=d, capture_output=True, text=True, env=ENV)
    out = r.stdout.splitlines()
    count = next((l.strip().split('passing.')[0] + 'passing.' for l in out if 'passing' in l), '?')
    failed = [l.strip()[6:].strip() for l in out if l.strip().startswith('FAIL')]
    err = ' '.join(l.strip() for l in r.stderr.splitlines() if 'ERROR' in l or 'error' in l)[:300]
    return count, failed, {p: px[p] for p in PIX}, err, whole
def show(name, res):
    c, f, p, e, w = res
    print(f'{name:34s} {c}  failing: {f}')
    print(f'{"":34s} pixels (r, g, b, a): {p}')
    print(f'{"":34s} {w}')
    if e: print(f'{"":34s} stderr: {e}')
show('the solution', run(REF, 'solution'))
for name, a, b in V:
    assert REF.count(a) == 1, name
    show(name, run(REF.replace(a, b), name))
