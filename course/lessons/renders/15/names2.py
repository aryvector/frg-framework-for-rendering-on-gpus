"""Lesson 15, Steps 7, 16 and 17: what the validation layer writes when a message names an object, two copies it must
report, and what vkQueueSubmit2 returns under a messenger that returns VK_FALSE and one that returns VK_TRUE.
names2.cpp (beside this) prints the layer's version and the device first. Its output is folded to 110 columns at a
space, so that the page's line numbers (1-10, 12, 32, 40, 41-46) name the lines they quote.
    python names2.py > names2.out      (in a prompt where cl runs: a Developer Command Prompt for VS)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. Built with cl and TestEngine.bat's
flags."""
import os, shutil, subprocess, sys, tempfile
from pathlib import Path
R = Path(__file__).resolve().parent; SDK = os.environ['VULKAN_SDK']
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']


def fold(line, width=110):
    """fold -s: a line longer than width is broken after the last space within its first width characters."""
    pieces = []
    while len(line) > width:
        at = line.rfind(' ', 0, width)
        cut = at + 1 if at >= 0 else width
        pieces.append(line[:cut]); line = line[cut:]
    return pieces + [line]


W = Path(tempfile.mkdtemp(prefix='names2-'))
r = subprocess.run(['cl'] + FLAGS + ['/I', SDK + '\\Include', str(R / 'names2.cpp'), '/Fe:names2.exe',
                    '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib'], cwd=W, capture_output=True, text=True,
                   errors='replace')
if r.returncode: print(f'names2.cpp did not build:\n{r.stdout}'); sys.exit(1)
run = subprocess.run([str(W / 'names2.exe')], capture_output=True, text=True, errors='replace')
for line in run.stdout.splitlines():
    print('\n'.join(fold(line)))
shutil.rmtree(W, ignore_errors=True)
