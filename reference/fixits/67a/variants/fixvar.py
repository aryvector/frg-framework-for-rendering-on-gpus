"""Fixit 67a's two hand-written alternatives (page.md's answer and hint 2), each run through FixIt.bat as the learner
runs it: a copy of the course with the reference engine as "your" engine (every lesson recorded as passed), the
variant's Deferred.hpp laid over originals/fixit/67a-*/, then FixIt.bat 67a. Maintainer only (the variants are near-answers).
    python fixvar.py <course root> > ../variants.txt      (through heavy.py)
Run on Windows 11 with MSVC 19.51, the Vulkan SDK 1.4.357 (validation layer 1.4.357) and lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`. The Windows port of fixvar.sh and run357.sh (8 December 2026)."""
import re, shutil, subprocess, sys, tempfile
from pathlib import Path

from wintools import bat_env
from frgpaths import SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

C, HERE = Path(sys.argv[1]).resolve(), Path(__file__).resolve().parent
H = HERE.parent.parent.parent                                   # the bundle
W = Path(tempfile.mkdtemp(prefix='fixvar-', dir=SCRATCH_DIR))
course = W / 'course'
shutil.copytree(C, course, ignore=lambda d, names: ['lessons'] if Path(d) == C else [])
shutil.copytree(H / 'engine_reference' / 'include', course / 'frg' / 'include', dirs_exist_ok=True)
for f in (course / 'frg' / 'src').rglob('*.cpp'): f.unlink()
shutil.copy(H / 'engine_reference' / 'refimpl.cpp', course / 'frg' / 'src' / 'Reference.cpp')
progress = W / 'progress' / 'results'; progress.mkdir(parents=True)
for n in range(1, 201):
    (progress / f'engine-{n:02d}.json').write_text(f'{{"kind":"engine","lesson":{n},"status":"pass"}}')
env = bat_env({'FRG_PROGRESS_DIR': str(W / 'progress'), 'FRG_NO_RECORD': '1'})
d = next((course / 'originals' / 'fixit').glob('67a-*'))   # the course's copy; FixIt.bat copies it to fixit/
print('Fixit 67a: the hand-written alternatives page.md speaks of, each the shipped Deferred.hpp with only the first')
print("dependency's destination changed, run through FixIt.bat 67a with the reference engine as the learner's.")
for name in ('hand', 'stage'):
    text = (HERE / name / 'Deferred.hpp').read_text(encoding='utf-8')
    first = re.search(r'\{0u, 1u,.*?true\},', text, re.S)
    print(f"\n== variant '{name}': the first dependency")
    print('    ' + (first.group(0) if first else '(not found)'))
    shutil.copy(HERE / name / 'Deferred.hpp', d / 'Deferred.hpp')
    shutil.rmtree(course / 'fixit', ignore_errors=True)   # so FixIt.bat makes a fresh copy of it, silently
    r = subprocess.run(['cmd', '/c', str(course / 'FixIt.bat'), '67a'], cwd=course, capture_output=True, text=True,
                       errors='replace', env=env)
    out = (r.stdout + r.stderr).replace('\r\n', '\n')
    out = re.sub(r'^\d\d:\d\d:\d\d\.\d+\s+', '', out, flags=re.M)   # the times of day
    print('-- FixIt output:')
    print(''.join('  ' + l + '\n' for l in out.splitlines()), end='')
    print(f'  exit {r.returncode}')
shutil.rmtree(W, ignore_errors=True)
