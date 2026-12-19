"""The validation layer's whole first message in two of Lesson 70's variant runs, a08 and b33: appvariants.out keeps
only the first line of each message. Builds and runs the two variants with appvariants.py, then prints, from each
run's log, the first message with the lines that continue it.
    python layerwords.py <your course folder> > layerwords.out 2>&1
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It runs
appvariants.py, which reads the maintainer's files (the answers, frgtools), not in your copy, so it does not ship
(renders/.noship). Ported by hand from layerwords.sh."""
import os, re, shutil, subprocess, sys
from frgpaths import SCRATCH_DIR   # the repo's folders (maintainer/tools/frgpaths.py)

HERE = os.path.dirname(os.path.abspath(__file__))
C = os.path.abspath(sys.argv[1])   # the course folder
WORK = f'{SCRATCH_DIR}/appvariants70'   # appvariants.py's working folder
NAMES = ['a08-no-timeline-feature', 'b33-canvas-never-cleared']
sys.stdout.reconfigure(line_buffering=True)

layer = subprocess.run(['vulkaninfo', '--summary'], capture_output=True, text=True, errors='replace').stdout
for line in layer.splitlines():
    if 'VK_LAYER_KHRONOS_validation' in line: print('the layer found: ' + re.sub(' +', ' ', line))
subprocess.run([sys.executable, os.path.join(HERE, 'appvariants.py'), C], env=dict(os.environ, ONLY=' '.join(NAMES)),
               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
for name in NAMES:
    print(f'==== {name}')
    seen = False
    with open(f'{WORK}/{name}/Build/run.log', encoding='utf-8', errors='replace') as f:
        for line in f.read().splitlines():
            if re.search(r'ERROR +Validation', line):
                if seen: break
                seen = True
            elif not (seen and line.startswith(' ')):
                if seen: break
                continue
            print(re.sub(r' +$', '', re.sub(r'^[0-9:.]* *', '', line)))
shutil.rmtree(WORK, ignore_errors=True)   # this lesson's own working folder
