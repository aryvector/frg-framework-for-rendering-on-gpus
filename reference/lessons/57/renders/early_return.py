"""Lesson 57, Step 3: App A at 500 x 512, where the last group of every row of groups has 4 columns of picture and 12
columns past its edge, 192 invocations, run twice: as it is (those 192 return after the barrier) and with the return
moved before the barrier (after the tile is filled, so the tile is the same). Each run as RunApps runs it, with
--width 500; then the two pictures compared pixel by pixel.
    python early_return.py <your course folder> > early_return.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It reads the
maintainer's files (the bundle, the answers or frgtools), not in your copy, so it does not ship (renders/.noship).
"""
import os, re, shutil, subprocess, sys
from PIL import Image
from wintools import Lock
from refapp import refapp
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
SDK = os.environ['VULKAN_SDK'].replace('\\', '/')
sys.stdout.reconfigure(line_buffering=True)

layer = open(os.environ.get('VK_LAYER_PATH', SDK + '/Bin') + '/VkLayer_khronos_validation.json').read()
print('validation layer: ' + re.search(r'"api_version": "[0-9.]*"', layer).group(0))
WORK = f'{SCRATCH_DIR}/earlyreturn57'
shutil.rmtree(WORK, ignore_errors=True)
RETURN = ('    if (p.x >= size.x || p.y >= size.y)\n'
          '        return;                                 // after the barrier: every invocation of the group reached it\n')


def move_return(path):
    """The return moved to just before the barrier, with the line that makes p moved up with it."""
    s = open(path).read()
    assert s.count(RETURN) == 1 and s.count('    barrier();') == 1
    s = s.replace(RETURN, '')
    before = RETURN.replace('after the barrier: every invocation of the group reached it',
                            'BEFORE the barrier: in the last group of each row of groups, the 12 columns past the edge, '
                            '192 invocations, never reach it')
    s = s.replace('    barrier();', '    const ivec2 p = ivec2(gl_GlobalInvocationID.xy);\n' + before + '    barrier();', 1)
    s = s.replace('    const ivec2 p = ivec2(gl_GlobalInvocationID.xy);\n    const ivec2 here', '    const ivec2 here', 1)
    open(path, 'w', newline='\n').write(s)


def around_barrier(path):
    """grep -n -B1 -A2 'barrier();'"""
    lines = open(path).read().splitlines()
    for i, l in enumerate(lines):
        if 'barrier();' in l:
            for j in range(max(0, i - 1), min(len(lines), i + 3)):
                print(f'  {j + 1}{":" if j == i else "-"}{lines[j]}')


for how in ['after', 'before']:
    d = f'{WORK}/{how}'
    os.makedirs(d)
    subprocess.run([sys.executable, f'{TOOLS_DIR}/unmark.py', HERE + '/../answer/a', d],
                   stdout=subprocess.DEVNULL, check=True)
    shutil.copy(C + '/Apps/57a/expected.spec', d)
    if how == 'before':
        move_return(d + '/Source/Shaders/glow.comp')
    print(f'== the return {how} the barrier, 500 x 512 (glow.comp around the barrier:)')
    around_barrier(d + '/Source/Shaders/glow.comp')
    with Lock(f'{SCRATCH_DIR}/app.lock'):
        code, text = refapp(d, ['--width', '500'], C)
    for l in text.splitlines():
        if re.search(r'^\[|exit code|Validation|SYNC|image is', l):
            print('  ' + l)
    log = open(d + '/Build/run.log', encoding='utf-8', errors='replace').read()
    for m in re.findall(r'Instance created.*validation o[nf]*', log):
        print('  ' + m)
    # Counted as RunApps.bat counts them, and as the framework logs a layer message (ERROR, category Validation).
    n = sum(1 for l in log.splitlines() if re.search(r'ERROR +Validation|Validation Error|SYNC-HAZARD|hazard detected', l))
    print(f'  validation messages and hazards in the log: {n}')

a, b = (Image.open(f'{WORK}/{h}/Output/RunApps/capture.png').convert('RGB') for h in ['after', 'before'])
print(f'the two pictures: {a.size[0]} x {a.size[1]} and {b.size[0]} x {b.size[1]}')
pa, pb = a.load(), b.load()
n = sum(1 for y in range(a.size[1]) for x in range(a.size[0]) if pa[x, y] != pb[x, y])
print(f'pixels that differ: {n} of {a.size[0] * a.size[1]}')
shutil.rmtree(WORK, ignore_errors=True)
