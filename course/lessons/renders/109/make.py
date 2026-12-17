"""Lesson 109's measurements, in plain Vulkan: measure109.cpp, built with cl and run once.
    python make.py > make.out 2> words.out      (in a shell where cl runs: a VS Developer prompt)
make.out: what each case printed. words.out: the specification's words for each rule a message named.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SDK = os.environ['VULKAN_SDK']
env = {**os.environ, 'PATH': SDK + '\\Bin;' + os.environ['PATH']}   # shaderc_shared.dll for the program
B = tempfile.mkdtemp(prefix='make109-')
b = subprocess.run(['cl', '/nologo', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046', '/std:c++20', '/O2',
                    '/I', SDK + '\\Include', os.path.join(HERE, 'measure109.cpp'), '/Fe:' + os.path.join(B, 'm109.exe'),
                    '/Fo:' + B + '\\', '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'],
                   capture_output=True, text=True, errors='replace')
if b.returncode:
    sys.stderr.write(b.stdout + b.stderr)
    sys.exit(1)
r = subprocess.run([os.path.join(B, 'm109.exe')], capture_output=True, text=True, errors='replace', env=env)
sys.stdout.write(''.join(l + '\n' for l in r.stdout.splitlines() if 'Loader Message' not in l))
sys.stderr.write(''.join(l + '\n' for l in r.stderr.splitlines() if 'Loader Message' not in l))
shutil.rmtree(B, ignore_errors=True)
sys.exit(r.returncode)
