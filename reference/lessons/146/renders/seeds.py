"""Lesson 146's two apps with other random numbers: each finished reference app (../answer, unmarked) built once against
the reference framework (refapp.py), then run as RunApps runs it (the spec's args) with --seed 1 to 20 and with its
default, 146; every region check's value in each run (regions.py), and how many of all the picture checks pass, pixels
and tiles too, as stage 5 reads them (the course's shadertool.bat --check-image).
    python seeds.py <your course folder> > seeds.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Ported by hand from the script of the same name."""
import os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp, shadertool, spec_value
from pathlib import Path
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
WORK = f'{SCRATCH_DIR}/seeds146'
env = {**os.environ, 'PATH': os.environ['VULKAN_SDK'] + '\\Bin;' + os.environ['PATH']}
sys.stdout.reconfigure(line_buffering=True)
shutil.rmtree(WORK, ignore_errors=True)
for app in 'ab':
    d = f'{WORK}/{app}'
    os.makedirs(d)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/{app}', d], capture_output=True)
    shutil.copy(f'{C}/Apps/146{app}/expected.spec', d)
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, _ = refapp(d, ['--build-only'], C)
    if code: print(f'146{app} did not build'); sys.exit(1)
    args = spec_value(Path(d) / 'expected.spec', 'args').split()
    print(f'==== 146{app}')
    for s in ['146'] + [str(i) for i in range(1, 21)]:
        with Lock(f'{SCRATCH_DIR}/app.lock'):
            r = subprocess.run([f'{d}/Build/app.exe', '--output_folder', f'{d}/Output', '--output_image', f'{d}/seed.png']
                               + args + ['--seed', s], cwd=f'{d}/Build', capture_output=True, env=env)
        if r.returncode: print(f'seed {s}: exit {r.returncode}'); continue
        sys.stdout.write('seed %3s  ' % s); sys.stdout.flush()
        subprocess.run([sys.executable, f'{HERE}/regions.py', f'{d}/expected.spec', f'{d}/seed.png'])
        _, text = shadertool(C, ['--check-image', f'{d}/seed.png', '--spec', f'{d}/expected.spec'], f'{d}/Build')
        for m in re.findall(r'[0-9]+ of [0-9]+ passing', text): print('          stage 5: ' + m)
shutil.rmtree(WORK, ignore_errors=True)
print('seeds exit 0')
