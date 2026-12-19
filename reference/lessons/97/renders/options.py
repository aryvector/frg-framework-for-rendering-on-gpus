"""Lesson 97's two finished apps run with the options Steps 10, 14 and 18 name: App A as it is (its log's line of the
targets) and with --samples 3, 1 and 128; App B with --dimples 1 and --directions 0, each refused in Setup.
    python options.py <your course folder> > options.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (validation layer 1.4.357)
and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the maintainer's files (the
answers, the reference framework through refapp.py), not in your copy, so it does not ship (renders/.noship)."""
import os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
os.environ['PATH'] = os.environ['VULKAN_SDK'] + '\\Bin;' + os.environ['PATH']
W = f'{SCRATCH_DIR}/options97'
KEEP = re.compile(r'the targets:|must be|Failed|ERROR')
RUNS = {'a': [[], ['--samples', '3'], ['--samples', '1'], ['--samples', '128']],
        'b': [['--dimples', '1'], ['--directions', '0']]}

shutil.rmtree(W, ignore_errors=True)
for x, runs in RUNS.items():
    d = f'{W}/{x}'
    os.makedirs(d)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/{x}', d],
                   stdout=subprocess.DEVNULL)
    shutil.copy(f'{C}/Apps/97{x}/expected.spec', d)
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, ['--build-only'], C)
    if code:
        print(f'97{x} did not build')
        continue
    for args in runs:
        print(f'==== 97{x} {" ".join(args) or "(no option)"}')
        with Lock(f'{SCRATCH_DIR}/app.lock'):
            r = subprocess.run([f'{d}/Build/app.exe', *args, '--output_folder', f'{d}/out'], stdout=subprocess.PIPE,
                               stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace')
        print(f'exit code {r.returncode}')
        for line in r.stdout.splitlines():
            if KEEP.search(line):   # no time stamp, no log source line (they differ per run); a message keeps the app line it names
                line = re.sub(r'^[0-9:.]* *[A-Z]+ *', '', line.rstrip())
                print(re.sub(r' *\(?[A-Za-z]+\.(cpp|hpp):[0-9]+\)?$', '', line))
    shutil.rmtree(f'{d}/Build', ignore_errors=True)
