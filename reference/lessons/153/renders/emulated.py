"""Lesson 153, Steps 8 and 17: both finished reference apps run with their option --emulated, as RunApps runs them
otherwise (refapp.py: the reference framework, the five stages, the spec of Apps/153a or Apps/153b).
    python emulated.py <your course folder> > emulated.out
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Under each run: refapp's own lines without empty lines, `exit:` and refapp's exit code, then the app's own log lines
that say which path it took and why."""
import os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
WORK = f'{SCRATCH_DIR}/emulated153'
os.environ['PATH'] = os.environ['VULKAN_SDK'] + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs for the apps built here
sys.stdout.reconfigure(line_buffering=True)

shutil.rmtree(WORK, ignore_errors=True)
for app in 'ab':
    d = f'{WORK}/{app}'
    os.makedirs(d)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/{app}', d], check=True,
                   capture_output=True)
    shutil.copy(f'{C}/Apps/153{app}/expected.spec', d)
    print(f'==== 153{app} --emulated')
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, ['--emulated'], C)
    for folder in {d, os.path.realpath(d)}:   # the run's folder, under either of its names, is left out of every path
        for form in {folder.replace('\\', '/'), folder.replace('/', '\\')}:
            text = re.sub(re.escape(form) + r'[\\/]', '', text, flags=re.I)
    sys.stdout.write(''.join(l + '\n' for l in text.splitlines() if l))
    print(f'exit: {code}')
    with open(f'{d}/Build/run.log', encoding='utf-8', errors='replace') as f:
        for l in f.read().splitlines():
            if re.search(r'(Grade|Upscaler) +path: ', l):
                print(re.sub(r'  *[A-Za-z]*\.cpp:[0-9]*$', '', re.sub(r'^[0-9:.]* *', '', l))[:200])
shutil.rmtree(WORK, ignore_errors=True)
