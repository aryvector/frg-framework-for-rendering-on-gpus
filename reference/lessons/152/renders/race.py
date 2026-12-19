"""Lesson 152, run b07 (no barrier() in App B's tile) three more times, each as appvariants.py runs it: a race's values
change from run to run. Prints each run's count of passing checks and its regions' values.
    python race.py <your course folder> > race.out
It runs appvariants.py, which reads the maintainer's files (the answers and frgtools), not in your copy, so it does
not ship (renders/.noship); race.out ships.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
env = dict(os.environ, ONLY='b07-no-barrier-in-tile')
for k in (1, 2, 3):
    print(f'== b07, run {k}', flush=True)
    out = subprocess.run([sys.executable, os.path.join(HERE, 'appvariants.py'), sys.argv[1]], env=env,
                         capture_output=True, text=True, encoding='utf-8', errors='replace').stdout
    for line in out.splitlines():
        if re.search(r'passing|^regions', line):
            print(line, flush=True)
print('race exit 0')
