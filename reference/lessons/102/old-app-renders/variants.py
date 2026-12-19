"""Lesson 102: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    It needs the maintainer's files: the reference app (reference_apps/lesson102: main.cpp, shader.comp) and a scratch
    course with the reference engine, as run_reference_apps.sh makes one. A learner's course has neither. The given files
    (README.md, expected.spec, previous_frame.png, with its black speck at (47, 23)) come from the course.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run is run five times.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson102')
APP = W / 'apps' / 'lesson102'
V = [
    ('the reference app, unchanged', [], 1),
    ('neighbours across only', [('shader.comp', '            if (y + 1 < kTile) step = max(step, abs(Luma(p + ivec2(0, 1)) - here));   // the neighbour below\n', '')], 1),
    ('neighbours down only', [('shader.comp', '            if (x + 1 < kTile) step = max(step, abs(Luma(p + ivec2(1, 0)) - here));   // the neighbour to the right\n', '')], 1),
    ('neighbours past the tile\'s edge', [('shader.comp', 'if (x + 1 < kTile) step', 'if (p.x + 1 < textureSize(previousFrame, 0).x) step'),
                                          ('shader.comp', 'if (y + 1 < kTile) step', 'if (p.y + 1 < textureSize(previousFrame, 0).y) step')], 1),
    ('the sizes written instead of their logarithms', [('shader.comp', '    uint rate = 0u;                                              // 1 x 1', '    uint rate = (1u << 2) | 1u;'),
                                                        ('shader.comp', '        rate = (2u << 2) | 2u;                                   // 4 x 4: log2 4 is 2, wide and high', '        rate = (4u << 2) | 4u;'),
                                                        ('shader.comp', '        rate = (1u << 2) | 1u;                                   // 2 x 2', '        rate = (2u << 2) | 2u;')], 1),
    ('the frame read through the sampler', [('shader.comp', 'return dot(texelFetch(previousFrame, p, 0).rgb, vec3(0.2126, 0.7152, 0.0722));',
                                             'return dot(textureLod(previousFrame, (vec2(p) + 0.5) / vec2(textureSize(previousFrame, 0)), 0.0).rgb, vec3(0.2126, 0.7152, 0.0722));')], 1),
    ('the last row and column of the tile left out', [('shader.comp', '    for (int y = 0; y < kTile; ++y)\n        for (int x = 0; x < kTile; ++x)',
                                                       '    for (int y = 0; y < kTile - 1; ++y)\n        for (int x = 0; x < kTile - 1; ++x)')], 1),
    ('no abs: the differences taken as they come', [('shader.comp', 'abs(Luma(p + ivec2(1, 0)) - here)', '(Luma(p + ivec2(1, 0)) - here)'),
                                                     ('shader.comp', 'abs(Luma(p + ivec2(0, 1)) - here)', '(Luma(p + ivec2(0, 1)) - here)')], 1),
    ('the luminance as the green channel alone', [('shader.comp', 'vec3(0.2126, 0.7152, 0.0722)', 'vec3(0.0, 1.0, 0.0)')], 1),
    ('a linear sampler', [('main.cpp', 'SetFilter(FRG::Resources::Filter::Nearest)', 'SetFilter(FRG::Resources::Filter::Linear)')], 1),
    ('the rate image R8_UNORM', [('main.cpp', 'SetFormat(VK_FORMAT_R8_UINT)', 'SetFormat(VK_FORMAT_R8_UNORM)')], 1),
    ('the previous frame left in TRANSFER_DST_OPTIMAL', [('main.cpp', '        FRG::Resources::TransitionImage(cb, previous.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);\n', '')], 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec', 'previous_frame.png'):
        shutil.copy(C / 'apps' / 'lesson102' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '102'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
