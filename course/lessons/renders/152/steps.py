"""Lesson 152: every region check's value in each step's capture: your course folder's lessons/images/152a-step-K.png
and 152b-step-K.png, each app as RunApps captured it with the answer at step K, read by regions.py (beside this
script) against Apps/152a or 152b/expected.spec. The page's "What you see now" quotes these for checks that pass,
which RunApps' own output does not print.
    python steps.py <your course folder> > steps.out
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. It runs nothing on
the GPU."""
import os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
COURSE = sys.argv[1]
for app, steps in (('152a', range(8, 14)), ('152b', range(14, 20))):
    for k in steps:
        shot = os.path.join(COURSE, 'lessons', 'images', f'{app}-step-{k}.png')
        out = subprocess.run([sys.executable, os.path.join(HERE, 'regions.py'),
                              os.path.join(COURSE, 'Apps', app, 'expected.spec'), shot],
                             capture_output=True, text=True, check=True).stdout
        print(f'step {k} ({app}): {out.strip()}')
