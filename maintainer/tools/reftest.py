#!/usr/bin/env python3
"""reftest.py N [upto]: Windows port of reftest.sh. The course's TestEngine.bat for lesson N, built by MSVC (VS 2026), with
the reference implementation as the learner's code, on lavapipe for Windows (maintainer/env.sh). Run from Git Bash after
`source maintainer/env.sh`. Output as TestEngine.bat prints it; exit code TestEngine.bat's."""
import os, shutil, subprocess, sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from wintools import Lock, bat_env
from frgpaths import COURSE_DIR, REF_DIR, SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

C, B, T = Path(COURSE_DIR), Path(REF_DIR), Path(SCRATCH_DIR)
W, KEEP = T / 'reftest', T / 'reftest_build'

with Lock(T / 'reftest.lock'):
    shutil.rmtree(W / 'frg', ignore_errors=True)
    shutil.copytree(C / 'frg', W / 'frg', ignore=lambda d, names: ['build'] if Path(d) == C / 'frg' else [])
    shutil.copytree(B / 'engine_reference' / 'include', W / 'frg' / 'include', dirs_exist_ok=True)
    shutil.rmtree(W / 'tools' / 'course', ignore_errors=True)
    shutil.copytree(C / 'tools' / 'course', W / 'tools' / 'course')
    for d in ('lessons', 'progress'): (W / d).mkdir(parents=True, exist_ok=True)
    for f in (W / 'frg' / 'src').rglob('*.cpp'): f.unlink()
    shutil.copy(B / 'engine_reference' / 'refimpl.cpp', W / 'frg' / 'src' / 'Reference.cpp')
    if KEEP.exists(): shutil.copytree(KEEP, W / 'frg' / 'build', dirs_exist_ok=True)
    env = bat_env({"FRG_NO_RECORD": "1"})
    frg = (W / 'frg').resolve()
    r = subprocess.run(['cmd', '/c', str(frg / 'TestEngine.bat')] + sys.argv[1:], cwd=frg, env=env)
    shutil.rmtree(KEEP, ignore_errors=True)
    if (W / 'frg' / 'build').exists(): shutil.copytree(W / 'frg' / 'build', KEEP)
sys.exit(r.returncode)
