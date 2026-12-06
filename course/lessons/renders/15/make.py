"""Lesson 15's measurements. First name.cpp: a buffer named with vkSetDebugUtilsObjectNameEXT, then used wrongly on purpose
(a fill at offset 2), so that the validation layer writes about it; raw Vulkan, no engine: what the layer itself prints,
folded to 86 columns at a space. Then measure15.cpp (its header says what it measures), compiled as FixIt.bat compiles:
cl /std:c++20 /EHsc /Zi /W3. What the programs write to stderr goes to this script's stderr.
    python make.py > make.out 2> words.out      (in a prompt where cl runs: a Developer Command Prompt for VS)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, shutil, subprocess, sys, tempfile
from pathlib import Path
R = Path(__file__).resolve().parent; SDK = os.environ['VULKAN_SDK']
INC = ['/I', SDK + '\\Include']; LINK = ['/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib']


def fold(line, width=86):
    """fold -s: a line longer than width is broken after the last space within its first width characters."""
    pieces = []
    while len(line) > width:
        at = line.rfind(' ', 0, width)
        cut = at + 1 if at >= 0 else width
        pieces.append(line[:cut]); line = line[cut:]
    return pieces + [line]


W = Path(tempfile.mkdtemp(prefix='make15-'))
for name, flags in (('name', ['/std:c++20', '/EHsc', '/W3']), ('measure15', ['/std:c++20', '/EHsc', '/Zi', '/W3'])):
    r = subprocess.run(['cl', '/nologo'] + flags + INC + [str(R / f'{name}.cpp'), f'/Fe:{name}.exe'] + LINK, cwd=W,
                       capture_output=True, text=True, errors='replace')
    if r.returncode: print(f'{name}.cpp did not build:\n{r.stdout}'); sys.exit(1)
    run = subprocess.run([str(W / f'{name}.exe')], capture_output=True, text=True, errors='replace')
    for line in run.stdout.splitlines():
        print('\n'.join(fold(line)) if name == 'name' else line)
    sys.stderr.write(run.stderr)
shutil.rmtree(W, ignore_errors=True)
