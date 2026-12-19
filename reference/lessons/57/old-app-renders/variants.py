"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson57) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 57: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference
    engine. The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course
    folder. Re-run whole on 11 November (job D): the top half's stripes start black, and three checks were added.
    python3 variants.py SCRATCH_COURSE > variants.out     (SCRATCH_COURSE's parent holds keep57/: README.md, expected.spec)"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson57')
APP = W / 'apps' / 'lesson57'
LEFT = '    if (lx == 0)\n        tile[0] = Source(p.x - 1, p.y);                          // the left halo: the column before the group\n'
RIGHT = '    if (lx == 63)\n        tile[65] = Source(p.x + 1, p.y);                         // the right halo: the column after it\n'
BARRIER = '    barrier();                                                   // every entry written before any is read\n'
EDGE = '    if (p.x >= imageSize(outImage).x || p.y >= imageSize(outImage).y)\n        return;\n'
V = [
    ('the reference app, unchanged', []),
    ('no barrier', [('shader.comp', BARRIER, '')]),
    ('no left halo', [('shader.comp', LEFT, '')]),
    ('no right halo', [('shader.comp', RIGHT, '')]),
    ('its own entry at tile[lx]', [('shader.comp', 'tile[lx + 1] = Source(p.x, p.y);', 'tile[lx] = Source(p.x, p.y);')]),
    ('no neighbours: its own entry only', [('shader.comp', '(tile[lx] + tile[lx + 1] + tile[lx + 2]) / 3.0', 'tile[lx + 1]')]),
    ('groups for 8 x 8, not reflected', [('main.cpp', 'const FRG::Pipelines::DispatchSize groups = FRG::Pipelines::DispatchFor({W, H, 1}, local);',
                                          'const FRG::Pipelines::DispatchSize groups = FRG::Pipelines::DispatchFor({W, H, 1}, {8, 8, 1});')]),
    # Added 11 November (job D).
    ('the same stripes in every row, white then black', [('shader.comp', ' + (y < imageSize(outImage).y / 2 ? 1 : 0)', '')]),
    ('no test for outside the picture', [('shader.comp', '    if (x < 0 || x >= imageSize(outImage).x)\n        return 0.0;\n', '')]),
    ('only x < 0 counts as outside', [('shader.comp', 'if (x < 0 || x >= imageSize(outImage).x)', 'if (x < 0)')]),
    ('only x >= the width counts as outside', [('shader.comp', 'if (x < 0 || x >= imageSize(outImage).x)', 'if (x >= imageSize(outImage).x)')]),
    ('the return before the barrier', [('shader.comp', BARRIER + EDGE, EDGE + BARRIER)]),
    ('the group size written in as 64 x 1, not reflected', [('main.cpp',
        'const FRG::Pipelines::DispatchSize local{reflected.localSizeX, reflected.localSizeY, reflected.localSizeZ};',
        'const FRG::Pipelines::DispatchSize local{64, 1, 1};')]),
    ('the shader compiled as a vertex shader', [('main.cpp', 'FRG::Shaders::ShaderStage::Compute', 'FRG::Shaders::ShaderStage::Vertex')]),
    ('the image 256 x 256', [('main.cpp', 'constexpr uint32_t W = 256, H = 64;', 'constexpr uint32_t W = 256, H = 256;')]),
    # Added 11 November (fix round): each halo is read only by the invocation that writes it.
    ('the halos written after the barrier', [('shader.comp', LEFT + RIGHT + BARRIER, BARRIER + LEFT + RIGHT)]),
]
ONLY = os.environ.get('ONLY', '')   # 'a|b': only these
for name, pairs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'):
        shutil.copy(W / '..' / 'keep57' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    r = subprocess.run(['./RunApps.sh', '57'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    out = r.stdout.strip().splitlines()
    print(f'== {name}')
    for line in out:
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
