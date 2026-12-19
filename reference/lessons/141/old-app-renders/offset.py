"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson141) and a scratch course with the
    reference engine on which RunApps has built that app. A learner's course has neither; this script is here so that
    what the page cites can be read.
    Lesson 141: does the offset of the floor's rays change the picture here? The reference app's frame, then the same app
    with its floor rays started at the hit point itself, compared pixel by pixel.
    python3 offset.py SCRATCH_COURSE > offset.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from PIL import Image
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]).resolve(); REF = Path(f'{REF_DIR}/reference_apps/lesson141'); APP = W / 'apps' / 'lesson141'
for f in ('main.cpp', 'shader.comp'): shutil.copy(REF / f, APP / f)
r = subprocess.run(['./RunApps.sh', '141'], cwd=W, capture_output=True, text=True, env={**os.environ, 'FRG_NO_RECORD': '1'})
print('the reference app through RunApps:', 'all five stages passed' if 'All five stages passed' in r.stdout else 'FAILED')
env = {**os.environ, 'VK_LAYER_ENABLES': 'VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT'}
def frame(shader, name):
    (APP / 'shader.comp').write_text(shader)
    out = APP / 'build' / name
    r = subprocess.run([str(APP / 'build' / 'app'), '--out', str(out)], cwd=W, env=env, capture_output=True, text=True)
    print(f'  {name}: exit code {r.returncode}, validation errors: {(r.stdout + r.stderr).count("Validation Error")}')
    return Image.open(out).convert('RGB')
base = (REF / 'shader.comp').read_text()
a = 'const vec3 p = OffsetRayOrigin(eye + vec3(0, -1, 0) * rayQueryGetIntersectionTEXT(q, true), vec3(0, 1, 0));'
assert base.count(a) == 1
x = frame(base, 'offset.png'); y = frame(base.replace(a, 'const vec3 p = eye + vec3(0, -1, 0) * rayQueryGetIntersectionTEXT(q, true);'), 'not_offset.png')
px, py = x.load(), y.load()
print('pixels that differ, of', x.size[0] * x.size[1], ':', sum(px[i, j] != py[i, j] for j in range(x.size[1]) for i in range(x.size[0])))
(APP / 'shader.comp').write_text(base)
