"""Lesson 107: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    It needs the maintainer's files: the reference app (reference_apps/lesson107: main.cpp, shader.comp) and a scratch
    course with the reference engine, as run_reference_apps.sh makes one. A learner's course has neither. The given files
    (README.md, expected.spec, draws.bin, whose list of 20 has room for 24 and whose command 5 is empty inside command 6's
    range) come from the course. The scratch course's path is taken out of what is printed, as appsim.py does: the paths
    read from the course folder. A variant whose result may change from run to run is run five times.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson107')
APP = W / 'apps' / 'lesson107'
CLEAR = ('        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);\n'
         '        const VkClearColorValue red{{1.0f, 0.0f, 0.0f, 1.0f}};\n'
         '        const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};\n'
         '        vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &red, 1, &all);\n'
         '        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL);\n')
NO_CLEAR = '        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);\n'
V = [
    ('the reference app, unchanged', [], 1),
    ('the range\'s end compared with <', [('shader.comp', '    return cmd[c].w + cmd[c].y <= listSize;', '    return cmd[c].w + cmd[c].y < listSize;')], 1),
    ('an empty draw\'s range checked', [('shader.comp', '    if (cmd[c].y == 0u) return true;\n    return cmd[c].w', '    return cmd[c].w')], 1),
    ('each command compared with its neighbours only', [('shader.comp', '        if (o != c && cmd[o].y != 0u', '        if ((o == c + 1u || o + 1u == c) && cmd[o].y != 0u')], 1),
    ('the ids compared with the list\'s size', [('shader.comp', '        if (instances[i] >= objectCount) return false;', '        if (instances[i] >= listSize) return false;')], 1),
    ('the verdict never red', [('shader.comp', '    if (p.y == 0u && !(range && overlap && ids)) colour = kRange;', '    if (p.y == 0u && false) colour = kRange;')], 1),
    ('the ids read to the range\'s end, past the list', [('shader.comp', '    const uint end = min(cmd[c].w + cmd[c].y, listSize);', '    const uint end = cmd[c].w + cmd[c].y;')], 1),
    ('an empty command tested for overlap', [('shader.comp', '    if (cmd[c].y == 0u) return true;\n    for (uint o', '    for (uint o')], 1),
    ('the other command not tested for being empty', [('shader.comp', '        if (o != c && cmd[o].y != 0u && cmd[c].w', '        if (o != c && cmd[c].w')], 1),
    ('both: an empty draw\'s overlap tested', [('shader.comp', '    if (cmd[c].y == 0u) return true;\n    for (uint o', '    for (uint o'),
                                               ('shader.comp', '        if (o != c && cmd[o].y != 0u && cmd[c].w', '        if (o != c && cmd[c].w')], 1),
    ('the verdict written only when a rule fails', [('shader.comp', '    imageStore(report, ivec2(p), colour);', '    if (p.y != 0u || colour != kFine) imageStore(report, ivec2(p), colour);')], 1),
    ('no clear', [('main.cpp', CLEAR, NO_CLEAR)], 1),
    ('no clear, and the verdict written only when a rule fails', [('main.cpp', CLEAR, NO_CLEAR),
                                                                  ('shader.comp', '    imageStore(report, ivec2(p), colour);', '    if (p.y != 0u || colour != kFine) imageStore(report, ivec2(p), colour);')], 1),
    ('the image without transfer-destination usage', [('main.cpp', ' | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)', ' | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)')], 1),
    ('no return for the invocations outside the report', [('shader.comp', '    if (p.x >= 8u || p.y >= 4u) return;', '')], 1),
    ('draws.bin without the room after the list, 224 bytes', [('draws.bin', 224, None)], 1),
    ('the ids read to the range\'s end, draws.bin without the room after the list', [('draws.bin', 224, None),
        ('shader.comp', '    const uint end = min(cmd[c].w + cmd[c].y, listSize);', '    const uint end = cmd[c].w + cmd[c].y;')], 5),
    ('a touch counted as overlap: <= in the overlap test', [('shader.comp', 'cmd[c].w < cmd[o].w + cmd[o].y && cmd[o].w < cmd[c].w + cmd[c].y', 'cmd[c].w <= cmd[o].w + cmd[o].y && cmd[o].w <= cmd[c].w + cmd[c].y')], 1),
    ('the size check of draws.bin left out', [('main.cpp', '    if (draws.size() < 144 + size_t(listSize) * 4) Fail("draws.bin is shorter than its header, commands and instance list");\n', '')], 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec', 'draws.bin'):
        shutil.copy(C / 'apps' / 'lesson107' / g, APP / g)
    for f, a, b in pairs:
        if f == 'draws.bin':                                     # the file cut to its first a bytes
            (APP / f).write_bytes((APP / f).read_bytes()[:a])
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '107'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
