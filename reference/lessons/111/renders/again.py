"""make.py five times over: from each run the lines of cases 3 (equal keys not broken by index) and 4 (culled objects
counted), where two invocations write one slot and the order of their writes is not defined.
    python again.py > again.out      (in a shell where cl runs: a VS Developer prompt)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and tools) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
for run in range(1, 6):
    r = subprocess.run([sys.executable, os.path.join(HERE, 'make.py')], capture_output=True, text=True)
    lines = r.stdout.splitlines()
    print(f'run {run}:')
    for line in lines[10:18]:   # make.out's lines 11 to 18: case 3, then case 4
        print(line)
