"""Lesson 26, Step 25's Deeper box: a function named MemoryBarrier, in a file that includes <windows.h>, compiled with cl,
then the name the compiler gave it, from dumpbin /symbols (its undecorated form, in brackets). Then it links that file
with a second file that does not include <windows.h> and calls the function, and prints the linker's error.
    python memorybarrier.py > memorybarrier.out      (in a prompt where cl runs: a Developer Command Prompt for VS)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools) and the Windows SDK's <windows.h> (10.0.26100.0)."""
import os, re, shutil, subprocess, tempfile
from pathlib import Path
D = Path(tempfile.mkdtemp(prefix='mb26-'))
SRC = '#include <windows.h>\nnamespace FRG::Sync { void MemoryBarrier(int) {} }\n'
(D / 'mb.cpp').write_text(SRC)
print('== the file'); print(SRC, end='')
print(f"== the compiler: cl, /std:c++20 /EHsc /W4; the Windows SDK {os.environ.get('UCRTVersion', '(version not set)')}")
r = subprocess.run(['cl', '/nologo', '/std:c++20', '/EHsc', '/W4', '/c', 'mb.cpp'], cwd=D, capture_output=True, text=True)
said = [l for l in r.stdout.splitlines() if l.strip() and l.strip() != 'mb.cpp']   # cl names the file it compiles
print('== what it said: ' + ('; '.join(said) if said else 'nothing') + f' (exit code {r.returncode})')
print('== the names in FRG::Sync, from dumpbin /symbols')
sym = subprocess.run(['dumpbin', '/nologo', '/symbols', 'mb.obj'], cwd=D, capture_output=True, text=True).stdout
for line in sym.splitlines():
    m = re.search(r'\| \S+ \((.*)\)\s*$', line)   # "| decorated (undecorated)"
    if m and 'FRG::Sync::' in m.group(1): print(m.group(1))
USE = 'namespace FRG::Sync { void MemoryBarrier(int); }\nint main() { FRG::Sync::MemoryBarrier(1); }\n'
(D / 'use.cpp').write_text(USE)
print('== a second file, without <windows.h>, that calls it'); print(USE, end='')
r = subprocess.run(['cl', '/nologo', '/std:c++20', '/EHsc', '/W4', 'use.cpp', 'mb.obj'], cwd=D, capture_output=True, text=True)
print(f'== the two linked together: exit code {r.returncode}')
for line in r.stdout.splitlines():
    if 'error' in line: print(re.sub(r'^.*\\', '', line.strip()))   # the linker's words, without the scratch folder
shutil.rmtree(D, ignore_errors=True)
