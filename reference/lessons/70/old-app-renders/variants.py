"""Needs the maintainer's files: the reference app (reference/reference_apps/lesson70) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 70: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE > variants.out     (SCRATCH_COURSE: run_reference_apps.sh's copy, already set up)"""
import shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson70')
APP = W / 'apps' / 'lesson70'
V = [
    ('the reference app, unchanged', None, None, None),
    ('the second submission waits for nothing', 'main.cpp', 'FRG::Sync::SubmitBuilder().AddWait(timeline.Handle(), read, 1).AddCommandBuffer(secondHalf.Handle())', 'FRG::Sync::SubmitBuilder().AddCommandBuffer(secondHalf.Handle())'),
    ('the wait at VERTEX_SHADER', 'main.cpp', 'AddWait(timeline.Handle(), read, 1)', 'AddWait(timeline.Handle(), VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, 1)'),
    ('the first signal at VERTEX_SHADER', 'main.cpp', 'AddSignal(timeline.Handle(), written, 1)', 'AddSignal(timeline.Handle(), VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT, 1)'),
    ('the second waits for 2, the value it signals', 'main.cpp', 'AddWait(timeline.Handle(), read, 1)', 'AddWait(timeline.Handle(), read, 2)'),
    # Added 8 November (REVIEW1 finding 2): the signal the host waits for, at the write's stage, so not after the copies.
    ('the second signal at the write stage, not after the copies', 'main.cpp',
     'AddSignal(timeline.Handle(), VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, 2)', 'AddSignal(timeline.Handle(), written, 2)'),
    # Added 11 November (job D): the arguments the app cannot work without, and one alternative that is allowed.
    ('the device without timeline semaphores', 'main.cpp', '.SetTimelineSemaphores(true)', ''),
    ('the second command buffer without the set bound', 'main.cpp',
     '    vkCmdBindDescriptorSets(secondHalf.Handle(), VK_PIPELINE_BIND_POINT_COMPUTE, second.Layout(), 0, 1, &set, 0, nullptr);\n', ''),
    ("B's first barrier in the second command buffer", 'main.cpp',
     ['    Record(firstHalf.Handle(), b.Handle(), First(Usage::StorageWrite));\n',
      '    vkCmdBindDescriptorSets(secondHalf.Handle(),'],
     ['', '    Record(secondHalf.Handle(), b.Handle(), First(Usage::StorageWrite));\n    vkCmdBindDescriptorSets(secondHalf.Handle(),']),
    ('the host waits with WaitIdle, not for 2', 'main.cpp',
     'if (!timeline.WaitFor(2)) Fail("Waiting for the second submission failed");',
     'if (!device.WaitIdle()) Fail("Waiting for the submissions failed");'),
]
import os
ONLY = os.environ.get('ONLY', '')   # 'a|b': only these
for name, f, a, b in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    shutil.copytree(W / '..' / 'keep70', APP) if (W / '..' / 'keep70').exists() else None
    APP.mkdir(exist_ok=True)
    for g in ('README.md', 'expected.spec'):
        shutil.copy(W / '..' / 'keep70' / g, APP / g) if (W / '..' / 'keep70' / g).exists() else None
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        if f == g:
            for a1, b1 in (zip(a, b) if isinstance(a, list) else [(a, b)]):
                assert t.count(a1) == 1, name
                t = t.replace(a1, b1)
        (APP / g).write_text(t)
    r = subprocess.run(['./RunApps.sh', '70'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    out = r.stdout.strip().splitlines()
    print(f'== {name}')
    for line in out:
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
