"""Lesson 150: every region and pixel check's value, passing or not, in each step's capture: your course folder's
lessons/images/150a-step-K.png and 150b-step-K.png, each app as RunApps captured it with the answer at step K, read
by regions.py (beside this script) against Apps/150a or 150b/expected.spec
    python stepregions.py <your course folder> > stepregions.out
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import glob, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
COURSE = sys.argv[1]
shots = []
for f in glob.glob(os.path.join(COURSE, 'lessons', 'images', '150[ab]-step-*.png')):
    m = re.fullmatch(r'(150[ab])-step-(\d+)\.png', os.path.basename(f))
    if m: shots.append((m.group(1), int(m.group(2)), f))
for app, step, f in sorted(shots):
    out = subprocess.run([sys.executable, os.path.join(HERE, 'regions.py'), os.path.join(COURSE, 'Apps', app, 'expected.spec'), f],
                         capture_output=True, text=True).stdout
    print(f'{app}-step-{step}: {out.strip()}')
