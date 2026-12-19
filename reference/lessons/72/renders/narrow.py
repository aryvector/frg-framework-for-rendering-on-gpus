"""Lesson 72, Step 5: one plain test, one run of 1000 values on a new PrefixSum, no synchronization validation
(narrow-MyTests.cpp, the other three tests as shipped, empty), judged by JudgeTests.bat 72 on a copy of the course whose
engine is the reference, every engine lesson recorded as passed (what course.sh did on Linux).
    python narrow.py <the course folder> > narrow.out      (Git Bash with the maintainer's env.sh: cl and the SDK)
It reads the maintainer's reference engine and imports frgtools: not in your copy, so it does not ship
(renders/.noship); narrow.out ships.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import shutil, subprocess, sys, tempfile
from pathlib import Path

from wintools import bat_env
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

C = Path(sys.argv[1]).resolve()
H = Path(REF_DIR)
W = Path(tempfile.mkdtemp(prefix='narrow72-'))
shutil.copytree(C, W / 'course', ignore=shutil.ignore_patterns('build', '.frg', 'lessons'))
shutil.copytree(H / 'engine_reference' / 'include', W / 'course' / 'frg' / 'include', dirs_exist_ok=True)
for f in (W / 'course' / 'frg' / 'src').rglob('*.cpp'): f.unlink()   # the reference stands in for frg/src/<Module>/*.cpp
shutil.copy(H / 'engine_reference' / 'refimpl.cpp', W / 'course' / 'frg' / 'src' / 'Reference.cpp')
prog = W / 'progress' / 'results'; prog.mkdir(parents=True)
for k in range(1, 201): (prog / f'engine-{k:02d}.json').write_text(f'{{"kind":"engine","lesson":{k},"status":"pass"}}')
shutil.copy(Path(__file__).parent / 'narrow-MyTests.cpp', W / 'course' / 'testing' / '72-stress-and-hazards' / 'MyTests.cpp')
r = subprocess.run(['cmd', '/c', str(W / 'course' / 'JudgeTests.bat'), '72'], cwd=W / 'course', stdout=subprocess.PIPE,
                   stderr=subprocess.STDOUT, text=True, errors='replace',
                   env=bat_env({'FRG_PROGRESS_DIR': str(W / 'progress'), 'FRG_NO_RECORD': '1'}))
sys.stdout.write(r.stdout)
print(f'(JudgeTests.bat exit code {r.returncode})')
shutil.rmtree(W, ignore_errors=True)
