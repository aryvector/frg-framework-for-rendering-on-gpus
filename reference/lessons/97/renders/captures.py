"""Lesson 97: seven of appvariants.py's changed apps run again with their captures kept, and each capture compared with
the reference app's picture by piccmp.py, pixel for pixel and channel by channel. A maintainer's script, like appvariants.py: it reads the answer, the
reference framework and reference-a.png, reference-b.png (not in your copy), so it does not ship (renders/.noship).
    python captures.py <your course folder> > captures.out 2>&1
Run on Windows 11 with MSVC 19.51, the Vulkan SDK 1.4.357 (validation layer 1.4.357) and Mesa's lavapipe,
`llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import re, subprocess, sys
from pathlib import Path
import numpy as np
from PIL import Image
from frgpaths import SCRATCH_DIR, TOOLS_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = Path(__file__).resolve().parent
WORK = Path(f'{SCRATCH_DIR}/appvariants97')   # where appvariants.py keeps each run's app, capture and all
NAMES = ['a20-full-size-targets', 'a22-no-depth-barrier', 'a23-no-hand-over', 'a24-linear-sampler', 'b21-no-det',
         'b23-no-gram-schmidt', 'b26-no-hand-over']


def picture(path): return np.array(Image.open(path).convert('RGB')).astype(int)
def halves(p):   # the two columns' upper halves, pixel against pixel
    return int((np.abs(p[:256, :256] - p[:256, 256:]).max(axis=2) > 1).sum())
def track(p):    # pixels of the bars' track colour, 26 26 36
    return int((p == np.array([26, 26, 36])).all(axis=2).sum())


def main():
    course = sys.argv[1]
    r = subprocess.run([sys.executable, str(HERE / 'appvariants.py'), course, *NAMES], stdout=subprocess.PIPE,
                       stderr=subprocess.STDOUT, text=True, encoding='utf-8', errors='replace')
    keep = re.compile(r'^====|^Mistake|^\[[0-9]/5\]|passing|^exit:|exit code')
    sys.stdout.write(''.join(l + '\n' for l in r.stdout.splitlines() if keep.search(l)))
    print('==== the captures')
    sys.stdout.flush()
    ref = {'a': picture(HERE / 'reference-a.png'), 'b': picture(HERE / 'reference-b.png')}
    print(f'reference-a.png: pixels of the track\'s colour, 26 26 36: {track(ref["a"])};'
          f' pixels where the two upper halves are more than 1 level apart: {halves(ref["a"])}')
    for name in NAMES:
        p = picture(WORK / name / 'Output/RunApps/capture.png')
        cmp = subprocess.run([sys.executable, f'{TOOLS_DIR}/piccmp.py', str(WORK / name / 'Output/RunApps/capture.png'),
                              str(HERE / f'reference-{name[0]}.png')], stdout=subprocess.PIPE, text=True).stdout
        print(f'{name} against reference-{name[0]}.png, piccmp.py: {cmp.splitlines()[0].rsplit(": ", 1)[1]}')
        if name.startswith('a20'):
            print(f'{name}: pixels of the track\'s colour, 26 26 36: {track(p)};'
                  f' pixels where the two upper halves are more than 1 level apart: {halves(p)}')
            for x, y in ((130, 50), (190, 488), (332, 488), (449, 183)):
                print(f'{name}: pixel ({x}, {y}): {" ".join(str(v) for v in p[y, x])}')
    v = subprocess.run(['vulkaninfo', '--summary'], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True,
                       encoding='utf-8', errors='replace').stdout
    for l in v.splitlines():
        if re.search(r'VK_LAYER_KHRONOS_validation|apiVersion|deviceName', l):
            print(re.sub(r'  +', ' ', l.strip()))


if __name__ == '__main__':
    main()
