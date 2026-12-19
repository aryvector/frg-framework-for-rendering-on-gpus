"""Lesson 86: the two finished apps on the same city, at the wall's two heights, beside the CPU's model of it
(model.py). What each app logged: App A, what its pyramid kept; App B, what its queries counted.
    python versus.py <your course folder> > versus.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Ported by hand from the script of the same name (its `fold -s -w 110` is wrap() below)."""
import os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
W = f'{SCRATCH_DIR}/versus86'
sys.stdout.reconfigure(line_buffering=True)
LOCK = f'{SCRATCH_DIR}/app.lock'

def wrap(line, width=110):
    """fold -s -w width: break after the last space that fits; a word longer than the width is cut."""
    out = []
    while len(line) > width:
        cut = line.rfind(' ', 0, width)
        cut = width if cut < 0 else cut + 1
        out.append(line[:cut]); line = line[cut:]
    return out + [line]

def clean(line):
    line = re.sub(r'^[0-9:.]* *INFO *', '', line)
    return re.sub(r' *[A-Za-z]*\.cpp:[0-9]*$', '', line)

def errors(log):
    return sum(1 for l in log.splitlines() if re.search(r' ERROR |SYNC-HAZARD|hazard detected', l))

shutil.rmtree(W, ignore_errors=True)
for x in 'ab':
    d = f'{W}/{x}'
    os.makedirs(d)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/{x}', d],
                   stdout=subprocess.DEVNULL)
    with Lock(LOCK):
        code, _ = refapp(d, ['--build-only'], C)
    if code != 0:
        print(f'86{x} did not build'); sys.exit(1)

def app(x, args):
    d = f'{W}/{x}'
    with Lock(LOCK):
        p = subprocess.run([f'{d}/Build/app.exe', *args, '--output_folder', f'{d}/out'], stdout=subprocess.PIPE,
                           stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace')
    print(f'exit code {p.returncode}; lines of ERROR or hazard in the log: {errors(p.stdout)}')
    return p.stdout

for wall in ('5', '9'):
    print(f'==== the wall {wall} high')
    m = subprocess.run([sys.executable, f'{HERE}/model.py', '--wall', wall], stdout=subprocess.PIPE,
                       stderr=subprocess.DEVNULL, text=True, encoding='utf-8')
    sys.stdout.write(m.stdout)
    print(f'-- App A, finished: --wall {wall}')
    log = app('a', ['--wall', wall])
    for l in log.splitlines():
        if re.search(r'Rampart .* the pyramid kept', l): print(clean(l))
    print(f'-- App B, finished: --frames 2 --wall {wall}')
    log = app('b', ['--frames', '2', '--wall', wall])
    for l in log.splitlines():
        if re.search(r'Lookout .* the queries saw|Lookout .* samples seen', l):
            for part in wrap(clean(l)): print(part)
shutil.rmtree(W, ignore_errors=True)
