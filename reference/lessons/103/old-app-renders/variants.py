"""Lesson 103: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    It needs the maintainer's files: the reference app (reference_apps/lesson103: main.cpp, shader.comp) and a scratch
    course with the reference engine, as run_reference_apps.sh makes one. A learner's course has neither. The given files
    (README.md, expected.spec, triangles.bin, whose needle is wound the other way round from the other two) come from the
    course. The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run is run five times.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson103')
APP = W / 'apps' / 'lesson103'
CLEAR = ('        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);\n'
         '        const VkClearColorValue red{{1.0f, 0.0f, 0.0f, 1.0f}};\n'
         '        const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};\n'
         '        vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &red, 1, &all);\n'
         '        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL);\n')
NO_CLEAR = '        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);\n'
V = [
    ('the reference app, unchanged', [], 1),
    ('the centre tested, not the square', [('shader.comp', '        const vec2 q = vec2(inward.x > 0.0 ? hi.x : lo.x, inward.y > 0.0 ? hi.y : lo.y);',
                                            '        const vec2 q = (lo + hi) * 0.5;')], 1),
    ('the triangle\'s edges only', [('shader.comp', '    if (max(max(a.x, b.x), c.x) <= lo.x || min(min(a.x, b.x), c.x) >= hi.x) return false;\n    if (max(max(a.y, b.y), c.y) <= lo.y || min(min(a.y, b.y), c.y) >= hi.y) return false;\n', '')], 1),
    ('the centre within half a pixel of each edge', [('shader.comp', '        const vec2 q = vec2(inward.x > 0.0 ? hi.x : lo.x, inward.y > 0.0 ? hi.y : lo.y);\n        if (dot(q - e0, inward) <= 0.0) return false;',
                                                      '        const vec2 q = (lo + hi) * 0.5;\n        if (dot(q - e0, inward) / length(inward) < -0.5) return false;')], 1),
    ('the corner nearest the outside', [('shader.comp', '        const vec2 q = vec2(inward.x > 0.0 ? hi.x : lo.x, inward.y > 0.0 ? hi.y : lo.y);',
                                         '        const vec2 q = vec2(inward.x > 0.0 ? lo.x : hi.x, inward.y > 0.0 ? lo.y : hi.y);')], 1),
    ('a touch counted: < in the edge test', [('shader.comp', 'if (dot(q - e0, inward) <= 0.0) return false;', 'if (dot(q - e0, inward) < 0.0) return false;')], 1),
    ('a touch counted: < and > in the box and the edge test', [('shader.comp', 'if (dot(q - e0, inward) <= 0.0) return false;', 'if (dot(q - e0, inward) < 0.0) return false;'),
                                                               ('shader.comp', '<= lo.x || min(min(a.x, b.x), c.x) >= hi.x', '< lo.x || min(min(a.x, b.x), c.x) > hi.x'),
                                                               ('shader.comp', '<= lo.y || min(min(a.y, b.y), c.y) >= hi.y', '< lo.y || min(min(a.y, b.y), c.y) > hi.y')], 1),
    ('a touch counted: < and > in the box test only', [('shader.comp', '<= lo.x || min(min(a.x, b.x), c.x) >= hi.x', '< lo.x || min(min(a.x, b.x), c.x) > hi.x'),
                                                        ('shader.comp', '<= lo.y || min(min(a.y, b.y), c.y) >= hi.y', '< lo.y || min(min(a.y, b.y), c.y) > hi.y')], 1),
    ('the winding sign left out', [('shader.comp', 'const vec2 inward = s * vec2(', 'const vec2 inward = vec2(')], 1),
    ('the winding sign left out, the needle wound as the other two', [('shader.comp', 'const vec2 inward = s * vec2(', 'const vec2 inward = vec2('),
                                                                      ('main.cpp', '    if (!tf) Fail("Could not read triangles.bin");\n', '    if (!tf) Fail("Could not read triangles.bin");\n    std::swap(vertices[2], vertices[4]);\n    std::swap(vertices[3], vertices[5]);\n')], 1),
    ('only the covered pixels written', [('shader.comp', '    imageStore(coverage, pixel, covered ? vec4(1.0) : vec4(0.0, 0.0, 0.0, 1.0));', '    if (covered) imageStore(coverage, pixel, vec4(1.0));')], 1),
    ('no clear', [('main.cpp', CLEAR, NO_CLEAR)], 1),
    ('no clear, and only the covered pixels written', [('main.cpp', CLEAR, NO_CLEAR),
                                                        ('shader.comp', '    imageStore(coverage, pixel, covered ? vec4(1.0) : vec4(0.0, 0.0, 0.0, 1.0));', '    if (covered) imageStore(coverage, pixel, vec4(1.0));')], 1),
    ('the image without transfer-destination usage', [('main.cpp', ' | VK_IMAGE_USAGE_TRANSFER_DST_BIT).Build(device, allocator), "Creating the image");', ').Build(device, allocator), "Creating the image");')], 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec', 'triangles.bin'):
        shutil.copy(C / 'apps' / 'lesson103' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '103'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
