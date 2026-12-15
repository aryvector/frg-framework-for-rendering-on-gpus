"""Lesson 82, Step 5: make.py run three times, one after another, with nothing else of the course running; for each
run, its case 7 and its CPU timings (cases 13 and 14), as make.out prints them.
    python timing.py > timing.out      (in a shell where cl runs: a VS Developer prompt)
Run on Windows 11 with MSVC 19.51, the Vulkan SDK 1.4.357 and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`."""
import os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
for run in (1, 2, 3):
    r = subprocess.run([sys.executable, os.path.join(HERE, 'make.py')], cwd=HERE, capture_output=True, text=True,
                       encoding='utf-8', errors='replace')
    lines = r.stdout.splitlines()
    print(f'==== run {run}: make.py exit code {r.returncode}')
    k = next(i for i, l in enumerate(lines) if l.startswith('7. '))
    print('\n'.join(lines[k:k + 3]))
    k = next(i for i, l in enumerate(lines) if l.startswith("the CPU's cost:"))
    print('\n'.join(l for l in lines[k:] if not l.startswith('make.py exit')), flush=True)
