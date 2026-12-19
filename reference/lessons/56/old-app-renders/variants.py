"""Needs the maintainer's files: the reference app (MAINTAINERS/reference_apps/lesson56) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 56: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE > variants.out     (SCRATCH_COURSE: run_reference_apps.sh's copy, already set up)"""
import shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson56')
APP = W / 'apps' / 'lesson56'
V = [
    ('the reference app, unchanged', None, None, None),
    ('no bounds check', 'shader.comp', '    if (p.x >= size.x || p.y >= size.y)\n        return;                                                  // past the image: no pixel for this invocation\n', ''),
    ('green from the global id', 'shader.comp', 'float(gl_LocalInvocationID.x) / 8.0', 'float(gl_GlobalInvocationID.x) / 8.0'),
    ('blue over a hard-coded 32', 'shader.comp', 'float(gl_WorkGroupID.x) / float(gl_NumWorkGroups.x)', 'float(gl_WorkGroupID.x) / 32.0'),
    ('red over the dispatch width', 'shader.comp', 'float(gl_GlobalInvocationID.x) / float(size.x)', 'float(gl_GlobalInvocationID.x) / float(gl_NumWorkGroups.x * 8u)'),
    ('blue from the local id', 'shader.comp', 'float(gl_WorkGroupID.x) / float(gl_NumWorkGroups.x)', 'float(gl_LocalInvocationID.x) / float(gl_NumWorkGroups.x)'),
    ('the groups rounded down', 'main.cpp', 'FRG::Pipelines::DispatchFor({W, H, 1}, {8, 8, 1});', 'FRG::Pipelines::DispatchSize{W / 8, H / 8, 1};'),
    ('only y rounded down', 'main.cpp', 'FRG::Pipelines::DispatchFor({W, H, 1}, {8, 8, 1});', 'FRG::Pipelines::DispatchSize{(W + 7) / 8, H / 8, 1};'),
    ('no imageStore', 'shader.comp', '    imageStore(outImage, p, vec4(red, green, blue, 1.0));\n', ''),
    ('no transition out of GENERAL', 'main.cpp', '        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);\n', ''),
    ('no transition to GENERAL', 'main.cpp', '        FRG::Resources::TransitionImage(cb, image.Handle(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);\n', ''),
    # Added 8 November (REVIEW1 of Lesson 56, item 5): the read-back with neither its host barrier nor its Invalidate.
    ('no host barrier and no Invalidate', 'main.cpp',
     '        FRG::Resources::RecordHostReadBarrier(cb, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);\n    })) Fail("Running the dispatch failed");\n    if (!readback.Invalidate()) Fail("Reading the image back failed");\n',
     '    })) Fail("Running the dispatch failed");\n'),
]
import os
ONLY = os.environ.get('ONLY', '')   # 'a|b': only these
for name, f, a, b in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    shutil.copytree(W / '..' / 'keep56', APP) if (W / '..' / 'keep56').exists() else None
    APP.mkdir(exist_ok=True)
    for g in ('README.md', 'expected.spec'):
        shutil.copy(W / '..' / 'keep56' / g, APP / g) if (W / '..' / 'keep56' / g).exists() else None
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        if f == g:
            assert t.count(a) == 1, name
            t = t.replace(a, b)
        (APP / g).write_text(t)
    r = subprocess.run(['./RunApps.sh', '56'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    out = r.stdout.strip().splitlines()
    print(f'== {name}')
    for line in out:
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
