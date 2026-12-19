"""Needs the maintainer's files: the reference app (reference/reference_apps/lesson75) and a scratch course with the
    reference engine, as variants.py does. A learner's course has neither; this script is here so that what the page
    cites can be read.
Lesson 75: the shader with its push constant declared as the reference type itself (no uint64_t, no cast). First stage
3, as RunApps checks it with the assignment's expected.spec; then the whole app through RunApps with a copy of the spec
that leaves out stage 3's one check, to see whether the picture is right.
    python3 pushref75.py SCRATCH_COURSE > pushref.txt"""
import shutil, subprocess, sys
from pathlib import Path
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
W = Path(sys.argv[1]); REF = Path(f'{REF_DIR}/reference_apps/lesson75'); APP = W / 'apps' / 'lesson75'
t = (REF / 'shader.comp').read_text()
a = "    uint64_t objects;    // the table's address, a number until it is cast\n"
b = "    Objects objects = Objects(push.objects);                    // a number, made a reference (not const: glslang refuses it)\n"
assert t.count(a) == 1 and t.count(b) == 1
t = t.replace(a, "    Objects objects;     // the reference type itself\n").replace(b, "    Objects objects = push.objects;\n")
spec = (W / '..' / 'keep75' / 'expected.spec').read_text()
blocks = spec.split('\n\n')
kept = [x for x in blocks if not x.startswith('requires OpConvertUToPtr')]
assert len(kept) == len(blocks) - 1
env = {'FRG_NO_RECORD': '1', 'PATH': '/usr/bin:/bin'}
for label, s in [("stage 3, with the assignment's expected.spec", spec), ("the whole app, with stage 3's check left out of a copy of the spec", '\n\n'.join(kept))]:
    if APP.exists(): shutil.rmtree(APP)
    APP.mkdir()
    shutil.copy(W / '..' / 'keep75' / 'README.md', APP / 'README.md'); (APP / 'expected.spec').write_text(s)
    shutil.copy(REF / 'main.cpp', APP / 'main.cpp'); (APP / 'shader.comp').write_text(t)
    r = subprocess.run(['./RunApps.sh', '75'], cwd=W, capture_output=True, text=True, env=env)
    print(f'== {label}')
    for line in r.stdout.strip().splitlines():
        if line.strip(): print('  ' + line.rstrip().replace(str(W) + '/', ''))
    if (APP / 'build' / 'run.log').exists():
        print(f'  validation messages in the run log: {(APP / "build" / "run.log").read_text().count("Validation Error")}')
    else:
        print('  the app did not run (stage 3 stops before it)')
