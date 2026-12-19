"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson57) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 57 (job D, 11 November): does the return past the image's edge put before the barrier show on the course's
    GPU, where some invocations do return? The reference app run for a picture 250 wide (6 invocations of the last
    group in every row past the edge), with the return after the barrier and before it, and the two pictures compared.
    The checks are not used: they are for 256 x 64. python3 early_return.py SCRATCH_COURSE > early_return.out"""
import shutil, subprocess, sys
from pathlib import Path
from PIL import Image
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson57'); APP = W / 'apps' / 'lesson57'
B = '    barrier();                                                   // every entry written before any is read\n'
E = '    if (p.x >= imageSize(outImage).x || p.y >= imageSize(outImage).y)\n        return;\n'
pictures = {}
for mode in ('after', 'before'):
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'): shutil.copy(W / '..' / 'keep57' / g, APP / g)
    m = (REF / 'main.cpp').read_text(); a = 'constexpr uint32_t W = 256, H = 64;'
    assert m.count(a) == 1; (APP / 'main.cpp').write_text(m.replace(a, 'constexpr uint32_t W = 250, H = 64;'))
    s = (REF / 'shader.comp').read_text(); assert s.count(B + E) == 1
    (APP / 'shader.comp').write_text(s if mode == 'after' else s.replace(B + E, E + B))
    r = subprocess.run(['./RunApps.sh', '57'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    log = (APP / 'build' / 'run.log').read_text()
    errors = log.count('Validation Error')
    stages = [l for l in r.stdout.splitlines() if l.startswith('[')]
    print(f'the return {mode} the barrier, 250 x 64: RunApps reached "{stages[-1]}"; validation errors in the log: {errors}')
    pictures[mode] = Image.open(APP / 'build' / 'out.png').convert('RGB')
a, b = pictures['after'], pictures['before']
diff = sum(1 for y in range(a.size[1]) for x in range(a.size[0]) if a.getpixel((x, y)) != b.getpixel((x, y)))
print(f'pixels that differ between the two pictures: {diff} of {a.size[0] * a.size[1]}')
