"""Needs the maintainer's files: the reference app (reference/reference_apps/lesson71) and a scratch course with the
    reference engine. A learner's course has neither; this script is here so that what the page cites can be read.
    Lesson 71: what RunApps says of the reference app changed one way at a time, on a scratch course with the reference engine.
    The scratch course's path is taken out of what is printed, as appsim.py does: the paths read from the course folder.
    python3 variants.py SCRATCH_COURSE > variants.out     (SCRATCH_COURSE: run_reference_apps.sh's copy, already set up)"""
import shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson71')
APP = W / 'apps' / 'lesson71'
V = [
    ('the reference app, unchanged', None, None, None),
    ("the subject's barrier left out", 'shader.comp', '        barrier();                                               // the subject\'s barrier: every value published\n', ''),
    ("the detector's barrier at the end of a trial left out", 'shader.comp', '        barrier();                                               // the detector\'s own: every read done before the next publish\n', ''),
    ('the count with a plain increment', 'shader.comp', '            atomicAdd(violations, 1u);', '            violations = violations + 1u;'),
    ('the values not stamped with the trial', 'shader.comp', ['        cell[lane] = lane + trial;', 'if (cell[other] != other + trial)'], ['        cell[lane] = lane;', 'if (cell[other] != other)']),
    ('the count not reset', 'shader.comp', '    if (lane == 0u)\n        violations = 0u;\n', ''),
    # Added 8 November (REVIEW1 finding 1): a detector that never detects, against the subject right and with its race.
    ('the detector reads its own cell', 'shader.comp', 'const uint other = (lane + 1u) % 64u;', 'const uint other = lane;'),
    ("the detector reads its own cell, the subject's barrier left out", 'shader.comp',
     ['const uint other = (lane + 1u) % 64u;', '        barrier();                                               // the subject\'s barrier: every value published\n'],
     ['const uint other = lane;', '']),
    # Added 11 November (job D): the reset's barrier where not every lane reaches it; a subject that is always wrong (a
    # check of the counting that does not need a race to show); one group for all eight columns; no barrier after the loop.
    ("the reset's barrier inside the if", 'shader.comp',
     '    if (lane == 0u)\n        violations = 0u;\n    barrier();',
     '    if (lane == 0u)\n    {\n        violations = 0u;\n        barrier();\n    }'),
    ('a subject that publishes a wrong value', 'shader.comp', '        cell[lane] = lane + trial;', '        cell[lane] = lane + trial + 1u;'),
    ('one group for the whole picture', 'main.cpp', 'FRG::Pipelines::DispatchFor({W * local.x, 1, 1}, local);', 'FRG::Pipelines::DispatchFor({W, 1, 1}, local);'),
    ('no barrier after the loop', 'shader.comp', '    barrier();                                                   // every count added before lane 0 reads it\n', ''),
    # Added 11 November (fix round, review finding 1): the detector that reads its own cell, against the subject that
    # publishes a wrong value: does the run that needs no race tell it from a working one?
    ('the detector reads its own cell, against a subject that publishes a wrong value', 'shader.comp',
     ['const uint other = (lane + 1u) % 64u;', '        cell[lane] = lane + trial;'],
     ['const uint other = lane;', '        cell[lane] = lane + trial + 1u;']),
]
import os
ONLY = os.environ.get('ONLY', '')   # 'a|b': only these
for name, f, a, b in V:
    if ONLY and name not in ONLY.split('|'): continue
    if APP.exists(): shutil.rmtree(APP)
    shutil.copytree(W / '..' / 'keep71', APP) if (W / '..' / 'keep71').exists() else None
    APP.mkdir(exist_ok=True)
    for g in ('README.md', 'expected.spec'):
        shutil.copy(W / '..' / 'keep71' / g, APP / g) if (W / '..' / 'keep71' / g).exists() else None
    for g in ('main.cpp', 'shader.comp'):
        t = (REF / g).read_text()
        if f == g:
            for a1, b1 in (zip(a, b) if isinstance(a, list) else [(a, b)]):
                assert t.count(a1) == 1, name
                t = t.replace(a1, b1)
        (APP / g).write_text(t)
    r = subprocess.run(['./RunApps.sh', '71'], cwd=W, capture_output=True, text=True, env={'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'})
    out = r.stdout.strip().splitlines()
    print(f'== {name}')
    for line in out:
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
