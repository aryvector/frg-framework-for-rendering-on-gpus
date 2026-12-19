"""Lesson 63: which invocations of App A's tile share a subgroup on the course's GPU. Run a05 of appvariants.py (each
block coloured by its own subgroup's counts, not the tile's), at subgroups of 8 and of 4, and print tile (12, 29)'s
8 x 8 blocks as green counts (the green channel x 64 / 255, rounded), one row of blocks a line. The tile's points
inside the green circle are 8, 8, 8, 8, 7, 4, 2, 0 a row (model63a.py; the figure "tile").
    python rows.py <your course folder> > rows.out
Subgroups of 4: llvmpipe with 128-bit vectors (LP_NATIVE_VECTOR_WIDTH=128); this lavapipe keeps no shader cache.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
Ported by hand from the script of the same name."""
import os, re, shutil, subprocess, sys
from wintools import Lock
from refapp import refapp
from PIL import Image
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
WORK = f'{SCRATCH_DIR}/rows63'
shutil.rmtree(WORK, ignore_errors=True)
sys.stdout.reconfigure(line_buffering=True)

for size in (8, 4):
    d = f'{WORK}/sg{size}'
    os.makedirs(d)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', f'{HERE}/../answer/a', d], capture_output=True,
                   check=True)
    shutil.copy(f'{C}/Apps/63a/expected.spec', d)
    subprocess.run(['git', 'apply', '-p1', '--whitespace=nowarn', f'{HERE}/variants/a05-own-subgroup-only.patch'], cwd=d,
                   check=True)
    if size == 4: os.environ['LP_NATIVE_VECTOR_WIDTH'] = '128'
    try:
        with Lock(f'{SCRATCH_DIR}/app.lock'):
            code, text = refapp(d, [], C)
    finally:
        os.environ.pop('LP_NATIVE_VECTOR_WIDTH', None)
    with open(f'{d}/refapp.out', 'w', encoding='utf-8') as f: f.write(text)
    with open(f'{d}/Build/run.log', encoding='utf-8', errors='replace') as f:
        said = [re.sub(r'^[0-9:.]* *INFO *Mosaic *', '', l).split('  Mosaic.cpp')[0].rstrip()
                for l in f.read().splitlines() if 'subgroups of' in l]
    how = 'LP_NATIVE_VECTOR_WIDTH=128' if size == 4 else 'default vectors'
    print(f"a05 at llvmpipe's {how}: {' '.join(said)}")
    im = Image.open(f'{d}/Output/RunApps/capture.png').convert('RGB')
    for gy in range(8):
        row = [round(im.getpixel((16 * 12 + 2 * gx + 1, 16 * 29 + 2 * gy + 1))[1] * 64 / 255) for gx in range(8)]
        print('  tile (12, 29), blocks of row', gy, ':', ' '.join(f'{v}' for v in row))
shutil.rmtree(WORK, ignore_errors=True)
