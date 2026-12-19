"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson56) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 56, the rules of Part 3 (job D, 11 November): what RunApps says of the reference app changed one way at a time,
    for the rules that variants.py did not measure. Same method as variants.py: a scratch course with the reference engine,
    the scratch course's path taken out of what is printed.
    python3 variants3.py SCRATCH_COURSE > variants3.out     (SCRATCH_COURSE's parent holds keep56/: README.md, expected.spec)"""
import os, shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson56')
APP = W / 'apps' / 'lesson56'
V = [
    ('the reference app, unchanged', []),
    ('no SetPresentRequired(false)', [('main.cpp', 'FRG::Devices::DeviceBuilder().SetPresentRequired(false).Build(instance)', 'FRG::Devices::DeviceBuilder().Build(instance)')]),
    ('the option named output, not out', [('main.cpp', '.AddOption("out",', '.AddOption("output",'), ('main.cpp', 'Get<std::filesystem::path>("out")', 'Get<std::filesystem::path>("output")')]),
    ('validation off', [('main.cpp', '.SetValidation(true)', '.SetValidation(false)')]),
    ('validation off, and no transition to GENERAL', [('main.cpp', '.SetValidation(true)', '.SetValidation(false)'),
        ('main.cpp', '        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);\n', '')]),
    ('the image without TRANSFER_SRC', [('main.cpp', 'VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT', 'VK_IMAGE_USAGE_STORAGE_BIT')]),
    ('the group 16 x 16 in the shader, the app still 8 x 8', [('shader.comp', 'layout(local_size_x = 8, local_size_y = 8) in;', 'layout(local_size_x = 16, local_size_y = 16) in;')]),
    ('the shader file named main.comp', [('rename', 'shader.comp', 'main.comp')]),
    # Added 12 November (REVIEW_D): the pipeline's layout without the set's layout.
    ('the pipeline without the set layout', [('main.cpp', '.AddDescriptorSetLayout(layout)', '')]),
]
ONLY = os.environ.get('ONLY', '')   # 'a|b': only these
for name, pairs in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    for g in ('README.md', 'expected.spec'):
        shutil.copy(W / '..' / 'keep56' / g, APP / g)
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        for f, a, b in pairs:
            if f == g:
                assert t.count(a) == 1, (name, a)
                t = t.replace(a, b)
        target = g
        for f, a, b in pairs:
            if f == 'rename' and a == g: target = b
        (APP / target).write_text(t)
    r = subprocess.run(['./RunApps.sh', '56'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    print(f'== {name}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
