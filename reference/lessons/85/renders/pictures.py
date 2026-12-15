"""Lesson 85: the pictures the page describes and no RunApps run keeps.
  1. Each app as it stands after Steps 10, 11, 16 and 17 (stage 3 stops RunApps there, so the app is run by hand, with
     the options of its expected.spec): the capture is kept as <course>/lessons/images/85x-hand-step-K.png.
  2. Variants whose picture the page compares with the finished app's: how many pixels of the capture differ, and
     the rectangle that holds them.
    python pictures.py <your course folder> > pictures.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device; needs Pillow. It
reads the maintainer's files (the answers, refapp.py and unmark.py), not in your copy, so it does not ship
(renders/.noship)."""
import os, re, shutil, subprocess, sys
from pathlib import Path
from PIL import Image
sys.path.insert(0, 'C:/home/you/frgtools')   # the maintainer's tools: wintools, refapp, unmark
from wintools import Lock
from refapp import refapp, spec_value

HERE = os.path.dirname(os.path.abspath(__file__)).replace('\\', '/')
C = os.path.abspath(sys.argv[1]).replace('\\', '/')   # the course folder
ANSWER = HERE + '/../answer'
WORK = 'C:/tmp/work-0/pictures85'
IMAGES = C + '/lessons/images'
SDK = os.environ['VULKAN_SDK']
os.makedirs(WORK, exist_ok=True); os.makedirs(IMAGES, exist_ok=True)
sys.stdout.reconfigure(line_buffering=True)


def vulkaninfo_line(pattern):
    r = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, errors='replace')
    m = re.search(pattern, r.stdout, re.M)
    return re.sub(r'\s+', ' ', m.group(0)).strip() if m else '?'


def differ(a, b):
    """The pixels that differ between two captures (any channel), and the rectangle that holds them."""
    pa, pb = Image.open(a).convert('RGB'), Image.open(b).convert('RGB')
    assert pa.size == pb.size, (pa.size, pb.size)
    w, h = pa.size; da, db = pa.load(), pb.load()
    xs, ys = [], []
    for y in range(h):
        for x in range(w):
            if da[x, y] != db[x, y]: xs.append(x); ys.append(y)
    box = f', all within x {min(xs)} to {max(xs)}, y {min(ys)} to {max(ys)}' if xs else ''
    print(f'    pixels that differ: {len(xs)} of {w * h}{box}')


def fresh(d, app, step=None):
    shutil.rmtree(d, ignore_errors=True); os.makedirs(d)
    subprocess.run([sys.executable, 'C:/home/you/frgtools/unmark.py', f'{ANSWER}/{app}', d] + ([str(step)] if step else []),
                   capture_output=True, check=True)
    shutil.copy(f'{C}/Apps/85{app}/expected.spec', d)


def hand(app, step):
    """The app as after that step, run as stage 4 runs it, but by hand: stage 3 would stop RunApps."""
    d = f'{WORK}/{app}-step-{step}'
    fresh(d, app, step)
    print(f'==== 85{app} as after Step {step}, run by hand')
    with Lock('C:/tmp/work-0/app.lock'):
        code, text = refapp(d, ['--build-only'], C)
    if code: print('    did not build'); return
    args = spec_value(Path(f'{d}/expected.spec'), 'args').split()
    out = f'{d}/out'
    os.makedirs(out, exist_ok=True)
    env = {**os.environ, 'PATH': SDK + '\\Bin;' + os.environ['PATH']}
    with Lock('C:/tmp/work-0/app.lock'):
        r = subprocess.run([f'{d}/Build/app.exe', '--output_folder', out, '--output_image', f'{out}/capture.png'] + args,
                           cwd=f'{d}/Build', capture_output=True, text=True, errors='replace', env=env)
    log = r.stdout + r.stderr
    bad = len([l for l in log.splitlines() if re.search(r' ERROR |SYNC-HAZARD|hazard detected', l)])
    print(f'    options: {" ".join(args)}; exit code {r.returncode}; lines of ERROR or hazard in the log: {bad}')
    if not os.path.isfile(f'{out}/capture.png'): print('    no capture'); return
    shutil.copy(f'{out}/capture.png', f'{WORK}/85{app}-hand-step-{step}.png')
    shutil.copy(f'{out}/capture.png', f'{IMAGES}/85{app}-hand-step-{step}.png')
    print(f'    kept: lessons/images/85{app}-hand-step-{step}.png')


def variant(name, app, patch=None, edit=None):
    """The finished app, or changed by a patch of variants/ or by one edit (file, old, new), run as RunApps runs it."""
    d = f'{WORK}/{name}'
    fresh(d, app)
    print(f'==== {name}')
    if edit:
        path, old, new = edit
        text = open(f'{d}/{path}', encoding='utf-8').read()
        assert old in text, old
        open(f'{d}/{path}', 'w', encoding='utf-8', newline='\n').write(text.replace(old, new, 1))
        print(f'    <         {old.strip()}\n    >         {new.strip()}')
    elif patch:
        with open(patch, encoding='utf-8') as f: print('    ' + f.readline().rstrip())
        r = subprocess.run(['git', 'apply', '-p1', '--whitespace=nowarn', patch], cwd=d, capture_output=True, text=True)
        if r.returncode: print('    the patch does not apply'); return
    with Lock('C:/tmp/work-0/app.lock'):
        code, text = refapp(d, [], C)
    for l in text.splitlines():
        if re.search(r'passing|FAILED|exit code', l): print('    ' + l.strip())
    log = open(f'{d}/Build/run.log', encoding='utf-8', errors='replace').read() if os.path.isfile(f'{d}/Build/run.log') else ''
    kept = [l for l in log.splitlines() if 'the culling kept' in l]
    if kept:
        k = re.sub(r'^[0-9:.]* *INFO *', '', kept[-1]); k = re.sub(r' *[A-Za-z]*\.cpp:[0-9]*$', '', k)
        print('    ' + k)
    cap = f'{d}/Output/RunApps/capture.png'
    if not os.path.isfile(cap): print('    no capture'); return
    shutil.copy(cap, f'{WORK}/{name}.png')
    if patch or edit: differ(f'{WORK}/reference-{app}.png', f'{WORK}/{name}.png')


print('the layer: ' + vulkaninfo_line(r'VK_LAYER_KHRONOS_validation.*$'))
print('the GPU: ' + vulkaninfo_line(r'(?<=deviceName).*$').lstrip('= '))
hand('a', 10)
hand('a', 11)
print("==== Step 10's picture against Step 11's")
differ(f'{WORK}/85a-hand-step-10.png', f'{WORK}/85a-hand-step-11.png')
hand('b', 16)
hand('b', 17)
variant('reference-a', 'a')
# Step 10's rule for back faces: the scene's pipeline with no face culled (the tally's pipeline is left as it is).
variant('a-no-face-culled', 'a', edit=('Source/Belt.cpp', '.SetCullMode(Pipelines::CullMode::Back)',
                                        '.SetCullMode(Pipelines::CullMode::None)'))
variant('reference-b', 'b')
for name in ('b08-foot-as-centre', 'b09-map-depth-kept', 'b11-planes-of-standard-depth'):
    variant(name, 'b', patch=f'{HERE}/variants/{name}.patch')
