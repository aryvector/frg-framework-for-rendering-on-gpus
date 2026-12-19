"""Lesson 111: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    It needs the maintainer's files: the reference app (reference_apps/lesson111: main.cpp, shader.comp) and a scratch
    course with the reference engine, as run_reference_apps.sh makes one. A learner's course has neither. The given files
    (README.md, expected.spec, objects.bin) come from the course. The scratch course's path is taken out of what is
    printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run (two invocations writing one slot) is run five times.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson111')
APP = W / 'apps' / 'lesson111'
CLEAR = ('        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);\n'
         '        const VkClearColorValue red{{1.0f, 0.0f, 0.0f, 1.0f}};\n'
         '        const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};\n'
         '        vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &red, 1, &all);\n'
         '        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL);\n')
NO_CLEAR = '        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);\n'
BITS4 = ('shader.comp', 'uint Key(uint o) { return (objects[o].y << 8) | objects[o].z; }', 'uint Key(uint o) { return (objects[o].y << 4) | objects[o].z; }')
TIES = ('shader.comp', '        if (other < key || (other == key && k < o)) ++rank;', '        if (other < key) ++rank;')
CULLED = ('shader.comp', '        if (objects[k].x == 0u) continue;                        // culled objects are not counted\n', '')
MESH_FIRST = ('shader.comp', 'uint Key(uint o) { return (objects[o].y << 8) | objects[o].z; }', 'uint Key(uint o) { return (objects[o].z << 8) | objects[o].y; }')
NO_BLACK = ('shader.comp', '''    if (o >= visibleCount)                                       // a slot no visible object takes: black, both rows
    {
        imageStore(order, ivec2(o, 0), vec4(0.0, 0.0, 0.0, 1.0));
        imageStore(order, ivec2(o, 1), vec4(0.0, 0.0, 0.0, 1.0));
    }
''', '')
NO_CHECK = ('main.cpp', '''    if (pastCount != 0 || wrongTimes != 0 || commands.size() != keys.size() || binds != materials.size())
    {''', '''    if (false)
    {''')
EVERY = ('main.cpp', '        if (commands.empty() || commands.back().material != o.material', '        if (true || commands.back().material != o.material')
BYMAT = ('main.cpp', ' || commands.back().mesh != o.mesh ||', ' ||')
V = [
    ('the reference app, unchanged', [], 1),
    ('the mesh in 4 bits', [BITS4], 1),
    ('equal keys not broken by index', [TIES], 5),
    ('culled objects counted', [CULLED], 5),
    ('the key built mesh first', [MESH_FIRST], 1),
    ('the slots past the visible objects not written black', [NO_BLACK], 1),
    ('no clear', [('main.cpp', CLEAR, NO_CLEAR)], 1),
    ('no clear, and the slots past the visible objects not written black', [('main.cpp', CLEAR, NO_CLEAR), NO_BLACK], 1),
    ('the image without transfer-destination usage', [('main.cpp', ' | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)', ' | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)')], 1),
    ('the app\'s check left out', [NO_CHECK], 1),
    ('the app\'s check left out, and the mesh in 4 bits', [NO_CHECK, BITS4], 1),
    ('the app\'s check left out, and equal keys not broken by index', [NO_CHECK, TIES], 5),
    ('the app\'s check left out, and culled objects counted', [NO_CHECK, CULLED], 5),
    ('the app\'s check left out, and the key built mesh first', [NO_CHECK, MESH_FIRST], 1),
    ('a new command at every slot', [EVERY], 1),
    ('a new command at every slot, and the app\'s check left out', [NO_CHECK, EVERY], 1),
    ('a new command at each change of material only', [BYMAT], 1),
    ('a new command at each change of material only, and the app\'s check left out', [NO_CHECK, BYMAT], 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec', 'objects.bin'):
        shutil.copy(C / 'apps' / 'lesson111' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '111'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
