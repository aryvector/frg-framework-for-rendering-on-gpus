"""Lesson 42, Step 10: does the validation layer report a set of an update-after-bind-pool layout allocated from a pool
made without VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT, and does the driver allocate it anyway? pool_flag.cpp is
plain Vulkan, no engine, with a messenger that lets every call go on (it returns VK_FALSE).
    python pool_flag.py > pool_flag.out      (in a prompt where cl runs: a Developer Command Prompt for VS)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. Built with cl and TestEngine.bat's
flags."""
import os, shutil, subprocess, sys, tempfile
from pathlib import Path
R = Path(__file__).resolve().parent; SDK = os.environ['VULKAN_SDK']
W = Path(tempfile.mkdtemp(prefix='pool_flag42-'))
FLAGS = ['/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046']
r = subprocess.run(['cl'] + FLAGS + ['/I', SDK + '\\Include', str(R / 'pool_flag.cpp'), '/Fe:p.exe',
                    '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib'], cwd=W, capture_output=True, text=True,
                   errors='replace')
if r.returncode:
    print('pool_flag.cpp did not build:\n' + r.stdout); sys.exit(1)
run = subprocess.run([str(W / 'p.exe')], capture_output=True, text=True, errors='replace', timeout=120)
print((run.stdout + run.stderr).rstrip('\n'))
shutil.rmtree(W, ignore_errors=True)
sys.exit(run.returncode)
