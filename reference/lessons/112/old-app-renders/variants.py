"""Lesson 112: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    It needs the maintainer's files: the reference app (reference_apps/lesson112: main.cpp, shader.comp) and a scratch
    course with the reference engine, as run_reference_apps.sh makes one. A learner's course has neither. The given files
    (README.md, expected.spec, frame.bin) come from the course. The scratch course's path is taken out of what is
    printed, as appsim.py does: the paths read from the course folder.
    A variant whose result may change from run to run is run five times.
    python3 variants.py SCRATCH_COURSE COURSE > variants.out"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); C = Path(sys.argv[2]); REF = Path(f'{REF_DIR}/reference_apps/lesson112')
APP = W / 'apps' / 'lesson112'
CLEAR = ('            FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);\n'
         '            const VkClearColorValue red{{1.0f, 0.0f, 0.0f, 1.0f}};\n'
         '            const VkImageSubresourceRange all{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};\n'
         '            vkCmdClearColorImage(cb, image.Handle(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &red, 1, &all);\n'
         '            FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL);\n')
NO_CLEAR = '            FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);\n'
HALF = ('shader.comp', 'for (uint i = 0u; i < listSize; ++i)', 'for (uint i = 0u; i < listSize / 2u; ++i)')
NO_REVERSED = ('main.cpp', '    if (!same) Fail("The report depends on the list\'s order");\n', '')
OFF1 = ('shader.comp', 'for (uint i = 0u; i < listSize; ++i)', 'for (uint i = 0u; i + 1u < listSize; ++i)')
FROM1 = ('shader.comp', 'for (uint i = 0u; i < listSize; ++i)', 'for (uint i = 1u; i < listSize; ++i)')
V = [
    ('the reference app, unchanged', [], 1),
    ('the list read from its end', [('shader.comp', '        if (data[objectCount + i] == o) ++count;', '        if (data[objectCount + (listSize - 1u - i)] == o) ++count;')], 1),
    ('the list compared position by position', [('shader.comp', '    uint count = 0u;\n', '    uint want = 0xFFFFFFFFu, at = 0u;\n    for (uint k = 0u; k < objectCount; ++k) { if (k == o && expected == 1u) want = at; at += data[k]; }\n    const bool same = want == 0xFFFFFFFFu ? true : (want < listSize && data[objectCount + want] == o);\n    imageStore(report, ivec2(o, 0), same ? vec4(0.0, 0.8, 0.0, 1.0) : vec4(0.9, 0.0, 0.0, 1.0));\n    return;\n    uint count = 0u;\n')], 1),
    ('whether drawn, not how many times', [('shader.comp', '    vec4 colour = vec4(0.0, 0.8, 0.0, 1.0);', '    count = min(count, 1u);\n    vec4 colour = vec4(0.0, 0.8, 0.0, 1.0);')], 1),
    ('only half the list read', [HALF], 1),
    ('only missing objects checked', [('shader.comp', '    else if (expected == 0u && count == 1u) colour = vec4(0.9, 0.8, 0.0, 1.0);     // drawn though culled\n    else if (count > 1u) colour = vec4(0.8, 0.0, 0.8, 1.0);                        // drawn more than once\n', '')], 1),
    ('no clear', [('main.cpp', CLEAR, NO_CLEAR)], 1),
    ('the image without transfer-destination usage', [('main.cpp', ' | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)', ' | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)')], 1),
    ('a different report reversed not failing the app', [NO_REVERSED], 1),
    ('a different report reversed not failing the app, and only half the list read', [NO_REVERSED, HALF], 1),
    ('the last slot of the list not read', [OFF1], 1),
    ('the last slot of the list not read, and a different report reversed not failing the app', [OFF1, NO_REVERSED], 1),
    ('the first slot of the list not read', [FROM1], 1),
    ('the first slot of the list not read, and a different report reversed not failing the app', [FROM1, NO_REVERSED], 1),
    ('the check of exactly 32 objects left out', [('main.cpp', ' || counts[0] != W)', ')')], 1),
]
ONLY = os.environ.get('ONLY', '')
for name, pairs, runs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec', 'frame.bin'):
        shutil.copy(C / 'apps' / 'lesson112' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        (APP / g).write_text(t)
    for k in range(runs):
        r = subprocess.run(['./RunApps.sh', '112'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
        print(f'== {name}' + (f', run {k + 1} of {runs}' if runs > 1 else ''))
        for line in r.stdout.strip().splitlines():
            if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
