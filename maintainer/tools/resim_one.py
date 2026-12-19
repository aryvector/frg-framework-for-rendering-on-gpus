#!/usr/bin/env python3
"""resim_one.py N: Windows port of resim_one.sh. Re-simulates one engine lesson with TestEngine.bat (MSVC, lavapipe):
into work/scratch/resim/N, then reference/lessons/N/sim, logging one line to resim.log. Never for an app lesson.
Run it through heavy.py: python3 heavy.py python3 resim_one.py 07"""
import os, re, shutil, subprocess, sys, time
from pathlib import Path
from frgpaths import COURSE_DIR, REF_DIR, SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)
os.environ['PYTHONDONTWRITEBYTECODE'] = '1'   # simulate.py and its children: no __pycache__ in lessonkit (6 December)

n = sys.argv[1]
out, log = Path(f'{SCRATCH_DIR}/resim/{n}'), Path(f'{SCRATCH_DIR}/resim.log')
lesson = Path(f'{REF_DIR}/lessons/{n}')
# A shader lesson has no answer folder (its kept sim is an older run's): simulating it would replace that sim with nothing.
if not (lesson / 'answer').is_dir(): raise SystemExit(f'{n}: no answer folder, so not an engine lesson; nothing done')
out.parent.mkdir(parents=True, exist_ok=True)
start = time.time()
shutil.rmtree(out, ignore_errors=True)
# A TEMP of its own (4 December): Test21Pipeline.cpp writes fixed names into %TEMP%, so two resims at once broke each
# other, and the account's own temp path (C:\Users\<account>\...) reached sim/*.txt (21-WRITER.md, coordinator 1-2).
temp = Path(f'{SCRATCH_DIR}/resim/{n}-temp')
shutil.rmtree(temp, ignore_errors=True); temp.mkdir(parents=True)
env = {**os.environ, 'TEMP': str(temp), 'TMP': str(temp)}
with open(f'{out}.log', 'w') as f:
    code = subprocess.run([sys.executable, 'simulate.py', 'run', COURSE_DIR, str(int(n, 10)),
                           str(lesson / 'answer'), str(out)], cwd=f'{REF_DIR}/lessonkit', stdout=f, stderr=subprocess.STDOUT,
                          env=env).returncode
secs = round(time.time() - start)
text = Path(f'{out}.log').read_text(errors='replace')
if code or not (out / 'summary.json').exists():
    errs = ' '.join([l for l in text.splitlines() if re.search('error|Error', l)][:2])
    with open(log, 'a') as f: f.write(f'{n} FAILED (exit {code}, {secs}s): {errs}\n')
    sys.exit(1)
shutil.rmtree(lesson / 'sim', ignore_errors=True)
shutil.copytree(out, lesson / 'sim')
final = [l for l in text.splitlines() if 'final' in l]
with open(log, 'a') as f: f.write(f'{n} ok ({secs}s): {final[-1] if final else ""} | rerun windows\n')
Path(f'{out}.done').touch()
print(f'{n} ok ({secs}s): {final[-1] if final else ""}')
