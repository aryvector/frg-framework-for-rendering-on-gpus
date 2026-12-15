"""Lesson 84's measurements, in plain Vulkan (measure84.cpp, built with cl and run once)
    python make.py > make.out 2> words.out      (in a prompt where cl runs: a VS Developer prompt)
The same with the callback returning VK_TRUE, as the tests' does, in cmd:
    set STOP=1
    python make.py > stop.out 2> NUL
CASE=n runs only case n; FULL=1 writes every message of the layer whole to the errors (case15.out holds both, for
case 15: `set CASE=15`, `set FULL=1`, then `python make.py`, once with STOP and once without). Clear each with `set NAME=`.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device. Ported by hand
from the script of the same name."""
import os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the program built here
sys.stdout.reconfigure(newline='\n'); sys.stderr.reconfigure(newline='\n')   # \n, not \r\n
B = tempfile.mkdtemp(prefix='make84-')
r = subprocess.run(['cl', '/nologo', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046', '/std:c++20', '/O2',
                    '/I', SDK + '\\Include', os.path.join(HERE, 'measure84.cpp'), '/Fe:' + os.path.join(B, 'm84.exe'),
                    '/Fo:' + B + '\\', '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'],
                   capture_output=True, text=True, errors='replace')
if r.returncode != 0:
    sys.stderr.write(r.stdout + r.stderr)
    sys.exit(1)
p = subprocess.run([os.path.join(B, 'm84.exe')], capture_output=True, text=True, encoding='utf-8', errors='replace')
keep = lambda text: ''.join(l + '\n' for l in text.splitlines() if 'Loader Message' not in l)
sys.stdout.write(keep(p.stdout))
sys.stdout.flush()
sys.stderr.write(keep(p.stderr))
shutil.rmtree(B, ignore_errors=True)
sys.exit(p.returncode)
