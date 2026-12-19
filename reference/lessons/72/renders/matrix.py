"""Lesson 72: which of the reference tests (answer/MyTests.cpp) fails on each planted bug, every test run on every
version, not only the first that catches it, in the world "this" (the validation layer present). Each test runs in a
process of its own (--frg-isolate), as the judge runs them. The tests are built by JudgeTests.bat 72 on a copy of the
course whose engine is the reference, every engine lesson recorded as passed (what course.sh did on Linux).
    python matrix.py <the course folder> > matrix.out      (Git Bash with the maintainer's env.sh: cl and the SDK)
    set KEEP=<folder> first to keep each version's whole test output there (<folder>/01.out ...), to read why a test failed.
It reads the maintainer's reference engine and the lesson's answer, and imports frgtools: not in your copy, so it does
not ship (renders/.noship); matrix.out ships.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer 1.4.357) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, re, shutil, subprocess, sys, tempfile
from pathlib import Path

from wintools import bat_env
from frgpaths import REF_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

C = Path(sys.argv[1]).resolve()
H = Path(REF_DIR)
W = Path(tempfile.mkdtemp(prefix='matrix72-'))
shutil.copytree(C, W / 'course', ignore=shutil.ignore_patterns('build', '.frg', 'lessons'))
shutil.copytree(H / 'engine_reference' / 'include', W / 'course' / 'frg' / 'include', dirs_exist_ok=True)
for f in (W / 'course' / 'frg' / 'src').rglob('*.cpp'): f.unlink()   # the reference stands in for frg/src/<Module>/*.cpp
shutil.copy(H / 'engine_reference' / 'refimpl.cpp', W / 'course' / 'frg' / 'src' / 'Reference.cpp')
prog = W / 'progress' / 'results'; prog.mkdir(parents=True)
for k in range(1, 201): (prog / f'engine-{k:02d}.json').write_text(f'{{"kind":"engine","lesson":{k},"status":"pass"}}')
T = W / 'course' / 'testing' / '72-stress-and-hazards'
shutil.copy(H / 'lessons' / '72' / 'answer' / 'MyTests.cpp', T / 'MyTests.cpp')
r = subprocess.run(['cmd', '/c', str(W / 'course' / 'JudgeTests.bat'), '72'], cwd=W / 'course', capture_output=True, text=True,
                   errors='replace', env=bat_env({'FRG_PROGRESS_DIR': str(W / 'progress'), 'FRG_NO_RECORD': '1'}))
if r.returncode:   # the judge says PASS (exit 0) with the reference tests; anything else and the builds are not to be trusted
    print('the judge did not pass:'); print(r.stdout + r.stderr); sys.exit(1)
KEEP = os.environ.get('KEEP')
env = {k: v for k, v in bat_env({'FRG_NO_RECORD': '1'}).items() if k not in ('VK_ADD_LAYER_PATH', 'VK_INSTANCE_LAYERS', 'FRG_PRETEND')}
STATUS = re.compile(r'^  (ok|FAILED|CRASHED|skipped|waiting) ')
for v in ['good'] + sorted(p.stem for p in (T / 'planted').glob('[0-9]*.cpp')):
    print('the correct PrefixSum:' if v == 'good' else f'{v}:')
    out = subprocess.run([str(T / 'build' / 'bin' / f'{v}.exe'), '-r=plain', '--frg-isolate', '-ts=L72'], cwd=W / 'course' / 'frg',
                         env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors='replace')   # 2>&1, in order
    text = ''.join(l + '\n' for l in out.stdout.splitlines() if 'Loader Message' not in l)
    lines = text.splitlines()
    for l in lines:
        m = re.match(r'^  (FAILED|CRASHED|skipped) *(.*)$', l)
        if m: print(f'    {m.group(1).lower()}: {re.sub(r"   \(.*\)$", "", m.group(2))}')
    print(f'    {sum(l.startswith("  ok ") for l in lines)} of {sum(bool(STATUS.match(l)) for l in lines)} passed')
    if KEEP:
        Path(KEEP).mkdir(parents=True, exist_ok=True)
        Path(KEEP, f'{v}.out').write_text(text, encoding='utf-8', newline='\n')
shutil.rmtree(W, ignore_errors=True)
