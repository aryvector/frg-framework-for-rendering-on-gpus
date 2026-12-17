"""Lesson 104's measurements, in plain Vulkan (measure104.cpp): what the course's GPU offers of
VK_EXT_conservative_rasterization; what validation layer 1.4.357 says of a pipeline with the conservative state chained
on a device made without the extension, after a control mistake it must report; and, on the CPU, what each mode covers
of Lesson 103's three triangles (triangles.bin beside this script, a copy of Lesson 103's), the growth two ways, and
Step 8's model in float, in double and exact. make.out is what the page shows; words.out holds the specification's
words the layer quoted for each VUID.
    python make.py > make.out 2> words.out      (in a shell where cl runs: a VS Developer prompt)
Run on Windows 11 with MSVC 19.51 (Visual Studio 2026 Build Tools), the Vulkan SDK 1.4.357 (its loader, validation layer
1.4.357 and shaderc) and Mesa's lavapipe, `llvmpipe (LLVM 21.1.7, 256 bits)`, the only Vulkan device."""
import os, shutil, subprocess, sys, tempfile

D = os.path.dirname(os.path.abspath(__file__))
SDK = os.environ['VULKAN_SDK']
os.environ['PATH'] = SDK + '\\Bin;' + os.environ['PATH']   # the SDK's DLLs (shaderc) for the program built here
B = tempfile.mkdtemp(prefix='make104-')
exe = os.path.join(B, 'm104.exe')
r = subprocess.run(['cl', '/nologo', '/EHsc', '/W3', '/bigobj', '/D_CRT_SECURE_NO_WARNINGS', '/wd5046',   # TestEngine.bat's
                    '/std:c++20', '/O2', '/I', SDK + '\\Include', os.path.join(D, 'measure104.cpp'), '/Fe:' + exe,
                    '/Fo:' + B + '\\', '/link', '/LIBPATH:' + SDK + '\\Lib', 'vulkan-1.lib', 'shaderc_shared.lib'],
                   capture_output=True, text=True, errors='replace')
if r.returncode:
    sys.stderr.write(r.stdout + r.stderr)
    sys.exit(1)
p = subprocess.run([exe, os.path.join(D, 'triangles.bin')], capture_output=True, text=True, encoding='utf-8',
                   errors='replace')
sys.stdout.write(''.join(l + '\n' for l in p.stdout.splitlines() if 'Loader Message' not in l))
sys.stderr.write(''.join(l + '\n' for l in p.stderr.splitlines() if 'Loader Message' not in l))
shutil.rmtree(B, ignore_errors=True)
if p.returncode:
    sys.stderr.write(f'make.py: measure104 failed (exit {p.returncode})\n')
    sys.exit(p.returncode)
