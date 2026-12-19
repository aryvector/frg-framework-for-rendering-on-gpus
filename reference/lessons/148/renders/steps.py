"""Lesson 148: the two apps as they stand after each build step (the answer cut back to Step K), each built and run as
RunApps does (the reference framework, the five stages, the spec of Apps/148a or Apps/148b), with every region check's
value, passing or not (regions.py, beside this script), the app's own log lines the page quotes, and for App B the
third panel's grain where the second panel's is checked and how many of each bar's 112 pixels are lit.
    python steps.py <your course folder> > steps.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship)."""
import os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
import numpy as np
from PIL import Image
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
os.environ['PATH'] = os.environ['VULKAN_SDK'] + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc)
sys.stdout.reconfigure(line_buffering=True)

LOGGED = r'(subgroups: [0-9]+ lanes|[0-9]+ lamps; [0-9]+ reservoirs of 16 bytes|[0-9]+ parts of [0-9]+ reservoirs, [0-9]+ bytes' \
         r'|[0-9]+ x [0-9]+ groups of 8 x 8[^\r\n]*?(?= {2,}|$))'
WORK = f'{SCRATCH_DIR}/steps148'
shutil.rmtree(WORK, ignore_errors=True)
for s in ['a8', 'a9', 'a10', 'a11', 'a12', 'a13', 'b14', 'b15', 'b16', 'b17', 'b18', 'b19']:
    app, k = s[0], s[1:]
    d = f'{WORK}/{s}'
    os.makedirs(d)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/{app}', d, k],
                   stdout=subprocess.DEVNULL, check=True)
    shutil.copy(f'{C}/Apps/148{app}/expected.spec', d)
    print(f'==== App {app.upper()} after Step {k}')
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, [], C)
    for line in text.splitlines():
        if re.search('passing|exit code', line):
            print(re.sub(r' +Add --verbose.*', '', line))
    log = f'{d}/Build/run.log'
    if os.path.isfile(log):
        with open(log, encoding='utf-8', errors='replace') as f:
            for m in re.findall(LOGGED, f.read(), flags=re.M):
                print('log: ' + m.strip())
    shot = f'{d}/Output/RunApps/capture.png'
    if os.path.isfile(shot):
        r = subprocess.run([sys.executable, f'{HERE}/regions.py', f'{d}/expected.spec', shot], capture_output=True, text=True)
        sys.stdout.write(r.stdout)
        if app == 'b':
            b = np.asarray(Image.open(shot).convert('RGB')).astype(np.float64).sum(axis=2) / 3.0 / 255.0
            print('third panel, region (692, 20) to (752, 80): spread %.4f' % b[20:80, 692:752].std())
            print('bars, pixels of 112 in rows 170 and 210 that are not the unlit grey: %d, %d'
                  % tuple(int((abs(b[y, 904:1016] - 0.2) > 0.02).sum()) for y in (170, 210)))
shutil.rmtree(WORK, ignore_errors=True)
print('steps exit 0')
