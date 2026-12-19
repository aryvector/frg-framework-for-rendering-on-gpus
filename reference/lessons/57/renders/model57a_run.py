"""App A's README checked against the finished app: model57a.py works the picture out on the CPU from the README's rules
alone (numpy), and compares it with the app's capture, pixel by pixel, at the defaults and at two other settings.
    python model57a_run.py <your course folder> > model57a_run.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
model57a.py is the model it runs."""
import os, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
SDK = os.environ['VULKAN_SDK']
sys.stdout.reconfigure(line_buffering=True)
d = f'{SCRATCH_DIR}/model57a'
shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', HERE + '/../answer/a', d], stdout=subprocess.DEVNULL,
               check=True)
shutil.copy(C + '/Apps/57a/expected.spec', d)
with Lock(f'{SCRATCH_DIR}/app.lock'):
    code, _ = refapp(d, ['--build-only'], C)
if code: sys.exit('57a did not build')
env = {**os.environ, 'PATH': SDK + '\\Bin;' + os.environ['PATH']}
for seed, stars, glow in [('57', '12', '4'), ('3', '30', '4'), ('57', '12', '0')]:
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        r = subprocess.run([d + '/Build/app.exe', '--seed', seed, '--stars', stars, '--glow', glow, '--output_folder',
                            d + '/out', '--output_image', d + '/out/capture.png'], capture_output=True, env=env)
    if r.returncode:
        print(f'the app failed: --seed {seed} --stars {stars} --glow {glow}'); continue
    print(f'--seed {seed} --stars {stars} --glow {glow}:')
    m = subprocess.run([sys.executable, HERE + '/model57a.py', d + '/out/capture.png', seed, stars, glow],
                       capture_output=True, text=True)
    sys.stdout.write(''.join('  ' + l + '\n' for l in (m.stdout + m.stderr).splitlines()))
shutil.rmtree(d, ignore_errors=True)
