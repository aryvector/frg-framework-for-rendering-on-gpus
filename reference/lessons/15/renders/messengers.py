"""Lesson 15, Steps 11, 17 and 18: messengers.cpp (beside this; its header says what it does), in three runs. After each
run, its exit code: 0, or for a crash the Windows exception code (0xC0000005 is an access violation: memory the program
may not touch).
    python messengers.py > messengers.out      (in a prompt where cl runs: a Developer Command Prompt for VS)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. Built with cl and TestEngine.bat's
flags."""
import ctypes, os, shutil, subprocess, sys, tempfile
from pathlib import Path
R = Path(__file__).resolve().parent; SDK = os.environ['VULKAN_SDK']
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']
if sys.platform == 'win32': ctypes.windll.kernel32.SetErrorMode(0x0001 | 0x0002)   # no "has stopped working" window for the crash; inherited by each run

W = Path(tempfile.mkdtemp(prefix='messengers-'))
r = subprocess.run(['cl'] + FLAGS + ['/I', SDK + '\\Include', str(R / 'messengers.cpp'), '/Fe:messengers.exe',
                    '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib'], cwd=W, capture_output=True, text=True,
                   errors='replace')
if r.returncode: print(f'messengers.cpp did not build:\n{r.stdout}'); sys.exit(1)
for mode in ('1', '2', '0'):
    run = subprocess.run([str(W / 'messengers.exe'), mode], capture_output=True, text=True, errors='replace')
    print(run.stdout + run.stderr, end='')
    code = run.returncode & 0xFFFFFFFF
    print(f'exit 0x{code:08X}' if code >= 0x80000000 else f'exit {code}', flush=True)
shutil.rmtree(W, ignore_errors=True)
