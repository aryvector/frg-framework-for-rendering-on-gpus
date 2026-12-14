"""Lesson 79's measurements, in plain Vulkan: builds measure79.cpp with cl and runs it.
    python make.py > make.out 2> words.out      (in a shell where cl runs: a VS Developer prompt)
make.out is what the page shows; words.out holds each message of the validation layer, whole, once.
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader and validation
layer 1.4.357) and an AMD Radeon RX 9070 XT (AMD's driver 26.10.1) as the only Vulkan device: the course's lavapipe has
no external memory."""
import os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SDK = os.environ['VULKAN_SDK']
B = tempfile.mkdtemp(prefix='make79-')
r = subprocess.run(['cl', '/nologo', '/std:c++20', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',
                    '/I', os.path.join(SDK, 'Include'), os.path.join(HERE, 'measure79.cpp'), '/Fe:' + os.path.join(B, 'm79.exe'),
                    '/Fo:' + B + os.sep, '/link', '/LIBPATH:' + os.path.join(SDK, 'Lib'), 'vulkan-1.lib'],
                   capture_output=True, text=True, errors='replace')
if r.returncode:
    sys.stderr.write(r.stdout + r.stderr)
    sys.exit(1)
p = subprocess.run([os.path.join(B, 'm79.exe')], capture_output=True, text=True, errors='replace')
sys.stdout.write(p.stdout)
sys.stderr.write(p.stderr)
if p.returncode: sys.stdout.write(f'exit code {p.returncode}\n')
shutil.rmtree(B, ignore_errors=True)
