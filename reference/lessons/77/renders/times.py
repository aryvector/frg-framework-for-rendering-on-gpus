"""Lesson 77: the two finished apps' own measurements, each app run three times with the reference framework, as
RunApps runs it, to show how much the times move on this machine. Run with nothing else running on the machine.
    python times.py <course folder> > times.out
It reads the maintainer's files (the answer, frgtools' refapp.py and unmark.py), not in your copy, so it does not ship
(renders/.noship). Run on Windows 11 with MSVC 19.51, the Vulkan SDK 1.4.357 (validation layer 1.4.357) and Mesa's
lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')
WORK = f'{SCRATCH_DIR}/times77'
shutil.rmtree(WORK, ignore_errors=True)
sys.stdout.reconfigure(line_buffering=True)
print(f'{os.cpu_count()} logical processors')
for x in 'ab':
    d = f'{WORK}/{x}'
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/{x}', d], capture_output=True)
    shutil.copy(f'{C}/Apps/77{x}/expected.spec', d)
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, ['--build-only'], C)
    if code:
        sys.exit(f'77{x} did not build\n{text}')
    for run in (1, 2, 3):
        print(f'== 77{x}, run {run}')
        with Lock(f'{SCRATCH_DIR}/app.lock'):
            r = subprocess.run([f'{d}/Build/app.exe', '--output_folder', f'{d}/Output/run{run}'],
                               capture_output=True, text=True, errors='replace')
        print(f'exit: {r.returncode}')
        for line in (r.stdout + r.stderr).splitlines():
            if 'median of the runs' in line:
                line = re.sub(r'^[0-9:.]* +INFO +[A-Za-z]+ +', '', line)
                print(re.sub(r' +[A-Za-z]+\.cpp:[0-9]+$', '', line))
shutil.rmtree(WORK, ignore_errors=True)
