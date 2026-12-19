"""Lesson 120's run a09 (the shadow ray without gl_RayFlagsSkipClosestHitShaderEXT) alone, with a limit of LIMIT seconds
in place of RunApps' 300, to tell a run that is only slow from one that does not finish. It prints what refapp printed,
the time the run took, and the last lines of the app's log.
    python a09long.py <your course folder> 1500 > a09long.out
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device, while other runs shared the machine. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship); the
folder it names is stripped from a09long.out."""
import os, subprocess, sys, time, shutil
from refapp import refapp
from frgpaths import REF_DIR, SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

C = sys.argv[1].replace('\\', '/')
LIMIT = int(sys.argv[2])
R = f'{REF_DIR}/lessons/120/renders'
d = f'{SCRATCH_DIR}/style4w-120/a09long'
shutil.rmtree(d, ignore_errors=True)
os.makedirs(d)
subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{REF_DIR}/lessons/120/answer/a', d], check=True,
               capture_output=True)
shutil.copy(C + '/Apps/120a/expected.spec', d)
subprocess.run(['git', 'apply', '-p1', '--whitespace=nowarn', R + '/variants/a09-no-skip-closest-hit.patch'], cwd=d, check=True)
t = time.time()
code, text = refapp(d, [], C, timeout=LIMIT)
print(text)
print('exit', code, 'after', round(time.time() - t), 's (limit', LIMIT, ')')
log = d + '/Build/run.log'
if os.path.isfile(log):
    lines = open(log, encoding='utf-8', errors='replace').read().splitlines()
    print('run.log lines:', len(lines))
    print('\n'.join(lines[-15:]))
