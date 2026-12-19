#!/usr/bin/env python3
"""verify_fixits.py <course root> [id ...]: Windows port of verify_fixits.sh (3 December 2026). Maintainer only: the
fixed files are answers. Proves every fixit does what its page says.
For each fixit: a copy of the course with the reference engine as "your" engine (every lesson recorded as passed),
then FixIt.bat as shipped must NOT pass, and with this bundle's fixits/<id>/fixed/ laid over it, it must pass.
The broken run's output is kept as fixits/<id>/broken.txt (the fixed one as fixed.txt): the page shows that only.
The copy leaves out lessons/ (533 MB of pages, which FixIt.bat never reads). Run it through heavy.py."""
import shutil, subprocess, sys, tempfile
from pathlib import Path

from wintools import bat_env
from frgpaths import SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

C, H = Path(sys.argv[1]).resolve(), Path(__file__).resolve().parent
W = Path(tempfile.mkdtemp(prefix='fixits-', dir=SCRATCH_DIR))
course = W / 'course'
shutil.copytree(C, course, ignore=lambda d, names: ['lessons', 'fixit'] if Path(d) == C else [])   # fixit/: copies FixIt.bat makes
shutil.copytree(H / 'engine_reference' / 'include', course / 'frg' / 'include', dirs_exist_ok=True)
for f in (course / 'frg' / 'src').rglob('*.cpp'): f.unlink()
shutil.copy(H / 'engine_reference' / 'refimpl.cpp', course / 'frg' / 'src' / 'Reference.cpp')
progress = W / 'progress' / 'results'; progress.mkdir(parents=True)
for n in range(1, 201):
    (progress / f'engine-{n:02d}.json').write_text(f'{{"kind":"engine","lesson":{n},"status":"pass"}}')
env = bat_env({'FRG_PROGRESS_DIR': str(W / 'progress'), 'FRG_NO_RECORD': '1'})

def fixit(i):
    r = subprocess.run(['cmd', '/c', str(course / 'FixIt.bat'), i], cwd=course, capture_output=True, text=True,
                       errors='replace', env=env)
    return r.returncode, (r.stdout + r.stderr).replace('\r\n', '\n')

ids = sys.argv[2:] or sorted(p.name.split('-')[0] for p in (C / 'originals' / 'fixit').iterdir() if p.is_dir())
good = bad = 0
for i in ids:
    a, broken = fixit(i)
    d = next((course / 'fixit').glob(f'{i}-*'))
    shutil.copytree(H / 'fixits' / i / 'fixed', d, dirs_exist_ok=True)
    b, fixed = fixit(i)
    (H / 'fixits' / i).mkdir(parents=True, exist_ok=True)
    (H / 'fixits' / i / 'broken.txt').write_text(broken); (H / 'fixits' / i / 'fixed.txt').write_text(fixed)
    if a == 1 and b == 0: good += 1; print(f'  ok      {i}   broken: not passing; fixed: PASS', flush=True)
    else: bad += 1; print(f'  FAILED  {i}   broken exit {a} (want 1), fixed exit {b} (want 0)', flush=True)
print(f'  fixits verified: {good}, faults: {bad}')
shutil.rmtree(W, ignore_errors=True)
sys.exit(1 if bad else 0)
